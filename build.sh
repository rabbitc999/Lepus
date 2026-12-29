#!/bin/sh
# lepus/build.sh —— 一键构建与打包。
#
# 用法（在本目录跑）：
#   sh build.sh              构建原生扩展和静态 LLVM 编译器 → 按环境打包插件与书稿
#   sh build.sh --jobs 4     指定并行度（默认取系统逻辑核心数的一半，向下取整，至少为 1）
#   sh build.sh --help
#
# 三个阶段：
#   1. 准备静态 LLVM SDK，以 LEPUS_STATIC_LLVM=1 构建原生扩展和静态 LLVM 主程序。
#   2. 环境检测：npm 决定是否打 VSCode 插件，latexmk / pdflatex 决定是否编书稿；
#      缺哪个就打印提示跳过，**不中断构建**。
#   3. 统一整理到 dist/，命名规范 lepus-<组件>-<平台>-<架构>.<扩展名>：
#        dist/lepus-<平台>-<架构>[.exe]          CLI 可执行文件
#        dist/lepus-vscode-<平台>-<架构>.vsix    VSCode 插件（标准 VSIX）
#        dist/lepus-book.pdf                     书稿（需 LaTeX）
#        dist/lepus-bundle-<平台>-<架构>.zip     上面已有的组件汇总成包
#
# 环境要求：g++ / make / python 必需；npm、LaTeX 可选。
# 解析器代码已随源码纳入版本管理，构建不下载也不调用 HareParse 与 gen.sh。

set -u
# 统一 Python 子进程的 UTF-8 编码，保证 Windows 下中文提示与脚本输出不乱码。
export PYTHONUTF8=1
export PYTHONIOENCODING=utf-8

root=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd) || exit 2
cd "$root" || exit 2

jobs=''
while [ "$#" -gt 0 ]; do
    arg=$1
    shift
    case "$arg" in
    --no-gen) ;; # 兼容旧构建命令：已无需生成解析器
    --jobs)
        [ "$#" -gt 0 ] || { echo "--jobs 需要正整数" >&2; exit 2; }
        jobs=$1
        shift
        ;;
    --jobs=*) jobs=${arg#--jobs=} ;;
    -h | --help)
        awk 'NR > 1 && /^#/ { sub(/^# ?/, ""); print; next } NR > 1 { exit }' "$0"
        exit 0
        ;;
    *)
        echo "未知参数：$arg（用 --help 看用法）" >&2
        exit 2
        ;;
    esac
done

case "$jobs" in
'' | *[!0-9]*) jobs='' ;;
esac

have() { command -v "$1" >/dev/null 2>&1; }

# 平台与架构：产物名里只出现这一套拼写（win64 / linux / macos + amd64 / arm64）。
case "$(uname -s 2>/dev/null)" in
MINGW* | MSYS* | CYGWIN* | Windows_NT) os=win64 ;;
Darwin) os=macos ;;
Linux) os=linux ;;
*) os=$(uname -s 2>/dev/null | tr 'A-Z' 'a-z') ;;
esac
case "$(uname -m 2>/dev/null)" in
x86_64 | amd64 | AMD64) arch=amd64 ;;
aarch64 | arm64 | ARM64) arch=arm64 ;;
i?86) arch=x86 ;;
*) arch=$(uname -m 2>/dev/null) ;;
esac
[ -n "${os:-}" ] || os=unknown
[ -n "${arch:-}" ] || arch=unknown
exe=''
[ "$os" = win64 ] && exe='.exe'

dist="$root/dist"
mkdir -p "$dist"

# make：优先 GNU make，Windows（MSYS）环境退回 mingw32-make。
if have make; then
    make_cmd=make
elif have mingw32-make; then
    make_cmd=mingw32-make
elif have gmake; then
    make_cmd=gmake
else
    echo "未找到 make：装 GNU make 后重试" >&2
    exit 2
fi
if [ -z "$jobs" ]; then
    jobs=$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo "${NUMBER_OF_PROCESSORS:-4}")
    case "$jobs" in
    '' | *[!0-9]*) jobs=4 ;;
    esac
    jobs=$((jobs / 2))
    [ "$jobs" -ge 1 ] || jobs=1
fi

# python：书稿生成脚本与压缩包都用它。Windows 商店的 python3 可能只是个占位存根，
# 所以除了「在 PATH 上」还要**真的执行一次**才算可用。
py=''
for candidate in python3 python py; do
    if have "$candidate" && "$candidate" -c 'pass' >/dev/null 2>&1; then
        py=$candidate
        break
    fi
done

echo "== 1/3 构建主程序（-j$jobs）=="
echo "准备静态 LLVM SDK..."
"${py:-python3}" library/llvm/setup_static.py --jobs "$jobs" || {
    echo "静态 LLVM SDK 准备失败，构建中止" >&2
    exit 1
}
# 内嵌资产仍由源码生成：i18n、标准库源码清单、手册数据与压缩字节表。
# 解析器代码已入库，这里不调用 HareParse 与 gen.sh。
"${py:-python3}" tools/embed_i18n.py || { echo "i18n 资产生成失败，构建中止" >&2; exit 1; }
"${py:-python3}" tools/stackvm_sources.py --build-assets || { echo "资产清单生成失败，构建中止" >&2; exit 1; }
"${py:-python3}" tools/embed_manual.py || { echo "手册资产生成失败，构建中止" >&2; exit 1; }
mkdir -p build/lepus-frontend
"${py:-python3}" tools/embed_stdlib.py --stamp build/lepus-frontend/stdlib_assets.stamp || {
    echo "内嵌标准库生成失败，构建中止" >&2
    exit 1
}
# 静态 LLVM 变体只支持已准备好的 Windows x64 SDK；该变量同时让
# tools/compiler_path.py 和 VSCode 打包流程选择同一份静态编译器产物。
export LEPUS_STATIC_LLVM=1
# 先生成原生归档，再由下一次 make 读取内嵌资产依赖。
echo "构建原生扩展（-j$jobs）..."
"$make_cmd" LEPUS_STATIC_LLVM=1 native-extensions \
    LEPUS_NATIVE_EXTENSIONS_FLAGS="--jobs $jobs ${LEPUS_NATIVE_EXTENSIONS_FLAGS:-}" || {
    echo "原生扩展构建失败，构建中止" >&2
    exit 1
}
"$make_cmd" LEPUS_STATIC_LLVM=1 -j"$jobs" || { echo "构建失败" >&2; exit 1; }
# 产物名带版本与 LLVM 链接方式，统一由 tools/compiler_path.py 给出，
# 不要另猜一个固定文件名：Windows 的正式产物是 lepus-<版本>-llvm-static-windows-x64.exe。
built=''
if [ -n "${py:-}" ]; then
    built=$("$py" tools/compiler_path.py 2>/dev/null) || built=''
fi
[ -n "$built" ] || built="$root/lepus$exe"
[ -f "$built" ] || { echo "构建结束但没有找到 Lepus 可执行文件（$built）" >&2; exit 1; }

echo "== 2/3 环境检测 =="
have npm && echo "npm：有（打包 VSCode 插件）" || echo "npm：无（跳过 VSCode 插件）"
if have latexmk || have pdflatex; then
    echo "LaTeX：有（编译书稿）"
else
    echo "LaTeX：无（跳过书稿）"
fi

echo "== 3/3 打包 =="
# VSCode 插件：内嵌编译器 → 清单自检 → vsce package（跳过测试）。
if have npm; then
    if (cd "$root/vscode" && npm run package -- --skip-tests --llvm-variant static --compiler "$root/$(basename "$built")" --out "$dist"); then
        vsix=$(ls -1 "$dist"/lepus-editor-*-llvm-static.vsix 2>/dev/null | head -n 1)
        if [ -n "$vsix" ] && [ -f "$vsix" ]; then
            echo "已产出：$vsix"
        else
            echo "插件打包没有产出 .vsix，已跳过" >&2
        fi
    else
        echo "插件打包失败（环境或网络问题），已跳过，不影响主程序产物" >&2
    fi
else
    echo "跳过 VSCode 插件：未找到 npm"
fi

# 书稿：先由 Markdown 生成章节 .tex，再排版；封面单独跑一次，正文两遍使目录页码稳定。
if have latexmk || have pdflatex; then
    book_ok=0
    if [ -n "$py" ] && [ -f "$root/doc/book/latex/tools/md2tex.py" ]; then
        "$py" "$root/doc/book/latex/tools/md2tex.py" || echo "章节生成失败，继续用现有 .tex 排版" >&2
    fi
    if have latexmk && have xelatex; then
        (cd "$root/doc/book/latex" &&
            xelatex -interaction=nonstopmode -halt-on-error -output-directory=figure figure/cover.tex >/dev/null 2>&1 &&
            latexmk -xelatex -interaction=nonstopmode -halt-on-error book.tex >book.build.log 2>&1) && book_ok=1
        [ "$book_ok" -eq 1 ] || tail -20 "$root/doc/book/latex/book.build.log" 2>/dev/null
    elif have xelatex; then
        (cd "$root/doc/book/latex" &&
            xelatex -interaction=nonstopmode -halt-on-error -output-directory=figure figure/cover.tex >/dev/null 2>&1 &&
            xelatex -interaction=nonstopmode -halt-on-error book.tex >/dev/null 2>&1 &&
            xelatex -interaction=nonstopmode -halt-on-error book.tex >/dev/null 2>&1) && book_ok=1
    else
        echo "跳过书稿：书稿用 xelatex 排版（中文字体），当前只有 pdflatex" >&2
    fi
    if [ "$book_ok" -eq 1 ] && [ -f "$root/doc/book/latex/book.pdf" ]; then
        cp "$root/doc/book/latex/book.pdf" "$dist/lepus-book.pdf"
        echo "已产出：dist/lepus-book.pdf"
    elif [ "$book_ok" -eq 1 ]; then
        echo "书稿排版结束但没有 book.pdf" >&2
    fi
else
    echo "跳过书稿：未找到 latexmk / pdflatex"
fi

# 静态发行包：命令行包与 VS Code 包分开，另附发行说明和校验清单。
if [ -n "$py" ]; then
    version=$(tr -d '\r\n' < "$root/VERSION")
    release_notes="$dist/Lepus-$version-release-notes.md"
    cp "$root/CHANGELOG.md" "$release_notes"
    cli_zip="$dist/lepus-$version-llvm-static-windows-x64.zip"
    vscode_zip="$dist/lepus-$version-llvm-static-windows-x64-vscode.zip"
    if [ -n "${vsix:-}" ] && [ -f "$vsix" ]; then
        "$py" - "$dist" "$cli_zip" "$vscode_zip" "$release_notes" "$built" "$vsix" "$root" <<'PY'
import hashlib, pathlib, sys, zipfile
dist, cli_zip, vscode_zip, notes, binary, vsix, root = map(pathlib.Path, sys.argv[1:])
def add(archive, source, name):
    archive.write(source, name)
with zipfile.ZipFile(cli_zip, 'w', zipfile.ZIP_DEFLATED) as archive:
    add(archive, binary, binary.name)
    add(archive, pathlib.Path(notes), pathlib.Path(notes).name)
    add(archive, pathlib.Path(root) / 'doc/book/latex/book.pdf', 'Lepus-book.pdf')
    add(archive, pathlib.Path(root) / 'LICENSE', 'LICENSE')
    add(archive, pathlib.Path(root) / 'NOTICE', 'NOTICE')
    add(archive, pathlib.Path(root) / 'VERSION', 'VERSION')
    for sample in sorted((pathlib.Path(root) / 'example/samples').glob('*.lep')):
        add(archive, sample, 'examples/' + sample.name)
    for license_file in sorted((pathlib.Path(root) / 'licenses').glob('*/LICENSE')):
        add(archive, license_file, 'licenses/' + license_file.parent.name + '/LICENSE')
with zipfile.ZipFile(vscode_zip, 'w', zipfile.ZIP_DEFLATED) as archive:
    add(archive, vsix, vsix.name)
    add(archive, pathlib.Path(notes), pathlib.Path(notes).name)
    add(archive, pathlib.Path(root) / 'LICENSE', 'LICENSE')
    add(archive, pathlib.Path(root) / 'NOTICE', 'NOTICE')
book = dist / 'lepus-book.pdf'
checks = [cli_zip, vscode_zip, pathlib.Path(notes), book]
(dist / 'SHA256SUMS.txt').write_text(''.join(hashlib.sha256(path.read_bytes()).hexdigest() + '  ' + path.name + '\n' for path in checks), encoding='utf-8')
PY
        echo "已产出：$cli_zip"
        echo "已产出：$vscode_zip"
        echo "已产出：$release_notes"
        echo "已产出：$dist/SHA256SUMS.txt"
    else
        echo "未找到静态 VSIX，发行包生成中止" >&2
        exit 1
    fi
else
    echo "跳过发行包：未找到 python" >&2
fi

echo
echo "== 产物清单 =="
ls -lh "$dist"
