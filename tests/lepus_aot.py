"""验证 BUILD 后端：语义树 → LLVM IR → 原生产物，输出与 checked BUILD 的 run 路径逐行一致。

覆盖五件事：

1. `lepus build` 编出的 exe 与 `lepus run` 的 stdout 一致；
2. 显式 `--checked` 保留越界及指针检查，并核对 unchecked 导出路径；
3. `--emit-llvm` 只出 LLVM 模块，不调编译器；
4. **BUILD 调外部 C**：`abi` 块声明的函数在产物里变成 extern 调用并链接动态库；
5. **外部 C 调 BUILD**：`--shared --export` 出动态库与头文件，C 驱动能调进去。
"""
from compiler_path import compiler_path, compiler_build_info
import argparse
import os
from pathlib import Path
import subprocess
import shutil
from project_temp import tempfile
import re
from lepus_aot_values import verify as verify_values

ROOT = Path(__file__).resolve().parents[1]

NATIVE_C = r"""
#if defined(_WIN32)
#define LEPUS_ABI_EXPORT __declspec(dllexport)
#else
#define LEPUS_ABI_EXPORT
#endif
LEPUS_ABI_EXPORT int aot_add(int left, int right) { return left + right; }
LEPUS_ABI_EXPORT double aot_scale(double value) { return value * 1.5; }
LEPUS_ABI_EXPORT unsigned int aot_high(void) { return 0xffffffffu; }
"""

ABI_SOURCE = """@Native("C", "{library}", "aot_add")
fn aot_add(int32 left, int32 right) -> int32 ;
@Native("C", "{library}", "aot_add")
fn aot_sum(int32 left, int32 right) -> int32 ;
@Native("C", "{library}", "aot_scale")
fn aot_scale(float64 value) -> float64 ;
@Native("C", "{library}", "aot_high")
fn aot_high() -> uint32 ;

fn main() {{
    int64 got = (int64)aot_add((int32)20, (int32)22);
    println("aot -> c: {{}}", got);
    println("abi values: {{}} {{}}", aot_scale(2.5), (uint64)aot_high());
    println("alias: {{}}", aot_sum((int32)19, (int32)23));
}}
"""

EXPORT_SOURCE = """fn makeInitial() -> int64 {
    return 7;
}

int64 initial = makeInitial();

fn hidden(int64 value) -> int64 {
    return value + initial;
}

export fn add(int64 left, int64 right) -> int64 {
    return hidden(left) + right - 7;
}
"""

DRIVER_C = r"""
#include <stdio.h>
#include "exported.h"
int main(void)
{
    lepus_init();
    printf("c -> aot: %lld\n", (long long)f_add(20, 22));
    lepus_finish();
    return 0;
}
"""


def main():
    """跑 BUILD 后端回归。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--lepus', type=Path, default=compiler_path())
    options = parser.parse_args()
    compiler = options.lepus.resolve()
    env = dict(os.environ, LEPUS_LANG='zh', LEPUS_NO_STDIN_INPUT='1')
    cc = str(ROOT / 'build/dependencies/llvm/toolchain/bin/clang.exe') if os.name == 'nt' else shutil.which('clang')
    cc = os.environ.get('LEPUS_LLVM_CLANG') or cc
    static_llvm = compiler_build_info(compiler)['llvm']=='static'
    backend = [] if static_llvm else ['--llvm',cc]
    with tempfile.TemporaryDirectory(prefix='lepus-aot-') as directory:
        work = Path(directory)

        def invoke(command, cwd=None, **kwargs):
            """执行编译或测试程序，捕获可比较的输出。"""
            command = list(command)
            if len(command) > 1 and str(command[1]) == 'run' and '--out' not in command:
                command += ['--out', work / ('run-' + Path(command[2]).stem)]
            return subprocess.run(list(map(str, command)), cwd=cwd or ROOT, env=env, capture_output=True,
                                  text=True, encoding='utf-8', errors='replace', timeout=300, **kwargs)

        # 1) 导出产物与 checked BUILD 的 run 路径一致。
        expected = (ROOT / 'example/expected/aot_basic.txt').read_text(encoding='utf-8')
        sample = ROOT / 'example/samples/aot_basic.lep'
        result = invoke([compiler, 'run', sample])
        assert (result.returncode, result.stdout, result.stderr) == (0, expected, ''), result
        print('[通过] aot_basic checked BUILD 运行', flush=True)
        if cc is None:
            print('[跳过] 没有 C 编译器，BUILD 产物相关检查不跑', flush=True)
            return
        exe = work / 'aot_basic'
        result = invoke([compiler, 'build', sample, '--out', exe, *backend])
        assert result.returncode == 0, (result.stdout, result.stderr)
        product = exe.with_suffix('.exe' if os.name == 'nt' else '')
        assert product.exists(), 'BUILD 没产出可执行文件'
        result = invoke([product])
        assert (result.returncode, result.stdout) == (0, expected), result
        print('[通过] aot_basic BUILD 产物与 run 输出逐行一致', flush=True)

        # 2) aot 默认 unchecked，显式 checked 路径保留运行时检查。
        opened = (exe.with_suffix('.ll')).read_text(encoding='utf-8')
        assert re.search(r'define internal i64 @f_(?:v)?\d+_program__fib\(', opened)
        assert all(not exe.with_suffix(suffix).exists() for suffix in ['.quad', '.data.bin', '.layout'])
        assert not exe.with_suffix('.c').exists() and not exe.with_suffix('.cpp').exists()
        assert not re.search(r'%s_.*__temp_.*= alloca', opened), '计算临时量不能占声明局部的帧槽'
        # 同一语义树生成的 LLVM IR 配合 Linux 运行时必须能生成真正的 ELF 目标文件。
        module_data = re.search(r'^declare i64 @lepus_host_call\(', opened, re.M)
        assert module_data, 'LLVM 模块缺少初始化数据定义'
        linux_module = work / 'linux.ll'
        linux_runtime = (ROOT / 'source/aot/runtime_linux.ll').read_text(encoding='utf-8')
        linux_runtime = re.sub(r'^@lepus_(?:data_size|heap_size|data_image) = external .*\n', '', linux_runtime, flags=re.M)
        linux_module.write_text(linux_runtime + opened[module_data.start():], encoding='utf-8')
        linux_object = work / 'linux.o'
        result = invoke([cc, '--target=x86_64-unknown-linux-gnu', '-O2', '-c', linux_module, '-o', linux_object])
        assert result.returncode == 0 and linux_object.read_bytes()[:4] == b'\x7fELF', result
        print('[通过] Linux x64 LLVM 模块生成 ELF 目标文件', flush=True)
        assert 'checks: off' in opened
        unchecked_prefix = work / 'aot_checked'
        result = invoke([compiler, 'build', sample, '--out', unchecked_prefix, *backend, '--checked'])
        assert result.returncode == 0, (result.stdout, result.stderr)
        unchecked = unchecked_prefix.with_suffix('.ll').read_text(encoding='utf-8')
        assert 'checks: on' in unchecked
        # 运行时里本来就定义着 `lepus_bounds`，所以比的是**调用点**的条数
        assert opened.count('@lepus_check(') < unchecked.count('@lepus_check('), '--checked 应该多出检查调用'
        print('[通过] BUILD 默认 unchecked，显式 --checked 增加检查', flush=True)

        # 3) `--emit-llvm` 只出 LLVM 模块
        emit_only = work / 'aot_emit'
        result = invoke([compiler, 'build', sample, '--out', emit_only, *backend, '--emit-llvm'])
        assert result.returncode == 0, (result.stdout, result.stderr)
        assert (emit_only.with_suffix('.ll')).exists()
        assert not (emit_only.with_suffix('.exe' if os.name == 'nt' else '')).exists(), '--emit-llvm 不该出可执行文件'
        print('[通过] --emit-llvm 只出 LLVM 模块', flush=True)
        mode_only = work / 'mode_emit'
        result = invoke([compiler, '--mode', 'build', sample, '--out', mode_only, '--emit-llvm'])
        assert result.returncode == 0, (result.stdout, result.stderr)
        assert mode_only.with_suffix('.ll').read_bytes() == emit_only.with_suffix('.ll').read_bytes()
        # 模块导出完全由编译器完成，不依赖本机 LLVM 工具可执行。
        result = invoke([compiler, 'build', sample, '--out', work / 'without_tool', '--emit-llvm',
                         '--llvm', work / 'missing-clang'])
        assert result.returncode == (2 if static_llvm else 0), result
        result = invoke([compiler, 'build', sample, '--llvm'])
        assert result.returncode == 2 and ('不支持 --llvm' if static_llvm else '缺少取值') in result.stderr, result
        print('[通过] --mode build 与缺少参数诊断', flush=True)
        result = invoke([compiler, 'build', sample, '--emit-llvm', '--shared', '--export', 'missing_function',
                         '--out', work / 'missing_export'])
        assert result.returncode != 0 and '找不到要导出的函数' in result.stderr, result


        # 4) BUILD 调外部 C：abi 块 → extern 调用 + 链接动态库
        native = work / 'native.c'
        native.write_text(NATIVE_C, encoding='utf-8')
        library = work / ('native.dll' if os.name == 'nt' else 'native.so')
        build = subprocess.run([cc, '-shared', '-O2', '-o', str(library), str(native)],
                               capture_output=True, text=True)
        assert build.returncode == 0, build.stderr
        abi = work / 'abi_use.lep'
        abi.write_text(ABI_SOURCE.format(library=str(library).replace('\\', '/')), encoding='utf-8')
        # Windows 加载器按「模块目录 → 系统目录 → 当前目录 → PATH」找导入的 DLL；这一步在
        # 源码所在目录里跑，才和用户 `lepus run` 时 DLL 与源码同级的实际顺序一致。
        result = invoke([compiler, 'run', abi], cwd=work)
        expected_abi = result.stdout
        assert result.returncode == 0 and expected_abi == 'aot -> c: 42\nabi values: 3.75000000 4294967295\nalias: 42\n', result
        abi_exe = work / 'abi_use'
        result = invoke([compiler, 'build', abi, '--out', abi_exe, *backend])
        assert result.returncode == 0, (result.stdout, result.stderr)
        abi_llvm = abi_exe.with_suffix('.ll').read_text(encoding='utf-8')
        encoded_symbol = ''.join(f'\\{byte:02X}' for byte in b'aot_add')
        assert '@lepus_host_abi_symbol(' in abi_llvm and encoded_symbol in abi_llvm, '动态 ABI 缺少按库解析的符号入口'
        assert 'declare i32 @"aot_add"(' not in abi_llvm, '动态库调用不能退回无路径的裸导入'
        result = invoke([abi_exe.with_suffix('.exe' if os.name == 'nt' else '')])
        assert result.returncode == 0 and result.stdout == expected_abi, result
        print('[通过] BUILD 产物调用外部 C 函数', flush=True)

        # 5) 外部 C 调 BUILD：--shared --export 出动态库与带形参的头文件
        exported = work / 'exported.lep'
        exported.write_text(EXPORT_SOURCE, encoding='utf-8')
        shared = work / 'exported'
        result = invoke([compiler, 'build', exported, '--out', shared, *backend, '--shared'])
        assert result.returncode == 0, (result.stdout, result.stderr)
        header = (shared.with_suffix('.h')).read_text(encoding='utf-8')
        assert 'int64_t f_add(int64_t' in header, header
        assert 'void lepus_init(void);' in header
        assert 'f_hidden(' not in header, header
        missing_main = invoke([compiler, 'build', exported, '--emit-llvm', '--out', work / 'needs-main'])
        assert missing_main.returncode != 0 and 'main' in missing_main.stderr, missing_main
        ordinary = work / 'explicit.lep'
        ordinary.write_text('fn plain(int64 x) -> int64 { return x + 1; }\nfn main() {}\n', encoding='utf-8')
        explicit = invoke([compiler, 'build', ordinary, '--shared', '--emit-llvm', '--export', 'plain', '--out', work / 'explicit'])
        assert explicit.returncode == 0, explicit
        assert 'int64_t f_plain(' in (work / 'explicit.h').read_text(encoding='utf-8')
        driver = work / 'driver.c'
        driver.write_text(DRIVER_C, encoding='utf-8')
        driver_exe = work / ('driver.exe' if os.name == 'nt' else 'driver')
        suffix = '.dll' if os.name == 'nt' else '.so'
        build = subprocess.run([cc, '-O2', '-std=c99', '-I', str(work), '-o', str(driver_exe),
                                str(driver), str(shared.with_suffix(suffix))],
                               capture_output=True, text=True)
        assert build.returncode == 0, build.stderr
        result = subprocess.run([str(driver_exe)], capture_output=True, text=True, timeout=120)
        assert result.stdout.strip() == 'c -> aot: 42', result
        print('[通过] 外部 C 调用 BUILD 导出的函数', flush=True)

        named = work / 'named.lep'
        named.write_text('''@Export("named_add")
fn addNumbers(int64 left, int64 right) -> int64 { return left + right; }
@Export("named_scale")
fn scaleNumber(float64 value) -> float64 { return value * 1.5; }
''', encoding='utf-8')
        named_prefix = work / 'named'
        built = invoke([compiler, 'build', named, '--shared', '--out', named_prefix])
        assert built.returncode == 0, built
        named_driver = work / 'named_driver.c'
        named_driver.write_text('''#include "named.h"
/**
 * @brief 从 C 调用具名整数和浮点导出，并核对模块生命周期。
 * @return 值和清理均正确时返回零。
 */
int main(void) {
    lepus_init();
    int correct = named_add(20, 22) == 42 && named_scale(2.0) == 3.0;
    lepus_finish();
    return correct ? 0 : 1;
}
''', encoding='utf-8')
        named_exe = work / ('named_driver.exe' if os.name == 'nt' else 'named_driver')
        built = invoke([cc, '-O2', '-std=c99', named_driver, named_prefix.with_suffix(suffix), '-o', named_exe])
        assert built.returncode == 0, built
        result = invoke([named_exe])
        assert result.returncode == 0, result
        print('[通过] 具名 #export 的整数和浮点 ABI 适配独立编译与执行', flush=True)

        numeric = work / 'numeric.lep'
        numeric.write_text('''fn half32(float32 value) -> float32 {
    return value / (float32)2;
}

fn main() {
    uint64 high = (uint64)-1;
    println("unsigned: {} {}", high / (uint64)3, high % (uint64)3);
    int8 small = (int8)258;
    uint8 byte = (uint8)-1;
    println("narrow: {} {}", (int64)small, (int64)byte);
    float32 values[2];
    values[0] = (float32)7.25;
    values[1] = half32(values[0]);
    println("float32: {} {}", values[0], values[1]);
    int16 items[2];
    items[0] = (int16)-1234;
    items[1] = (int16)30000;
    println("int16: {} {}", items[0], items[1]);
}
''', encoding='utf-8')
        expected_numeric = invoke([compiler, 'run', numeric])
        assert expected_numeric.returncode == 0, expected_numeric
        spaced = work / 'LLVM space path'
        spaced.mkdir()
        numeric_prefix = spaced / 'numeric'
        result = invoke([compiler, 'build', numeric, '--out', numeric_prefix])
        assert result.returncode == 0, result
        result = invoke([numeric_prefix.with_suffix('.exe' if os.name == 'nt' else '')])
        assert (result.returncode, result.stdout) == (0, expected_numeric.stdout), (result, expected_numeric)
        print('[通过] LLVM 无符号除法、窄整数、float32 内存与空格路径', flush=True)

        bounds = work / 'bounds.lep'
        bounds.write_text('''fn offset(int64 value) -> int64 { return value; }
fn main() {
    int64 values[2];
    int64 index = offset(3);
    println("{}", values[index]);
}
''', encoding='utf-8')
        bounds_prefix = work / 'bounds'
        result = invoke([compiler, 'build', bounds, '--checked', '--out', bounds_prefix])
        assert result.returncode == 0, result
        result = invoke([bounds_prefix.with_suffix('.exe' if os.name == 'nt' else '')])
        assert result.returncode != 0 and '越界' in result.stderr, result
        print('[通过] LLVM 检查模式越界按实际访问时机失败', flush=True)
        verify_values(invoke, compiler, cc, work)


if __name__ == '__main__':
    main()
