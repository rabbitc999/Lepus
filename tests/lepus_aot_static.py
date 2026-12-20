"""验证静态 LLVM 编译器在没有工具链、LLVM DLL 和 clang PATH 时生成原生产物。"""
import argparse
import ctypes
import os
from pathlib import Path
import re
import shutil
import subprocess
from project_temp import tempfile
SOURCE = '''fn sum(int64 n) -> int64 {
    List<int64> values;
    int64 index = 0;
    while (index < n) { values.push(index); index += 1; }
    int64 total = 0;
    for (int64 value in values) { total += value; }
    return total;
}
fn main() { println("static LLVM {}", sum(10)); }
'''


def main():
    """复制单个编译器到私有目录并实际验证内置代码生成、链接和 C 导出。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--lepus', type=Path, required=True)
    args = parser.parse_args()
    if os.name != 'nt':
        parser.error('本回归验收 Windows x64 静态 LLVM 分发')
    abi_cxx = shutil.which('g++') or shutil.which('c++')
    assert abi_cxx, '需要系统 C++ 编译器验证复杂 ABI 封送'
    imports = subprocess.check_output(['objdump', '-p', str(args.lepus.resolve())], text=True)
    dependencies = re.findall(r'DLL Name:\s*(\S+)', imports)
    assert not any(re.search(r'LLVM|clang|libstdc\+\+|libgcc|winpthread|libc\+\+', name, re.I) for name in dependencies), dependencies
    with tempfile.TemporaryDirectory(prefix='lepus-llvm-standalone-') as directory:
        root = Path(directory)
        compiler = root / 'Lepus.exe'
        shutil.copy2(args.lepus, compiler)
        source = root / 'standalone.lep'
        source.write_text(SOURCE, encoding='utf-8')
        env = dict(os.environ, LEPUS_LANG='zh', LEPUS_NO_STDIN_INPUT='1',
                   LEPUS_ABI_CXX=abi_cxx,
                   LEPUS_LLVM_CLANG=str(root / 'clang-does-not-exist.exe'))
        compact_source = root / 'compact.lep'
        compact_source.write_text('fn main() { println("Hello World"); }\n', encoding='utf-8')
        for mode in ('off', 'full', 'thin'):
            compact = root / ('compact-' + mode + '.exe')
            result = subprocess.run([str(compiler), 'build', str(compact_source),
                                     '--out', str(compact.with_suffix('')), '--lto-mode', mode],
                                    cwd=root, env=env, capture_output=True, text=True, encoding='utf-8', timeout=180)
            assert result.returncode == 0, result
            assert compact.stat().st_size < 64 * 1024, (mode, compact.stat().st_size)
            result = subprocess.run([str(compact), '--help', 'argument'], cwd=root, env=env,
                                    capture_output=True, text=True, encoding='utf-8', timeout=30)
            assert (result.returncode, result.stdout, result.stderr) == (0, 'Hello World\n', ''), result
        prefix = root / 'program'
        result = subprocess.run([str(compiler), 'build', str(source), '--out', str(prefix)], cwd=root,
                                env=env, capture_output=True, text=True, encoding='utf-8', timeout=180)
        assert result.returncode == 0, result
        result = subprocess.run([str(prefix.with_suffix('.exe'))], cwd=root, env=env,
                                capture_output=True, text=True, encoding='utf-8', timeout=30)
        assert (result.returncode, result.stdout) == (0, 'static LLVM 45\n'), result
        source.write_text('@Export("f_sum")\n' + SOURCE.split('fn main()', 1)[0], encoding='utf-8')
        library = root / 'shared'
        result = subprocess.run([str(compiler), 'build', str(source), '--shared', '--out', str(library)],
                                cwd=root, env=env, capture_output=True, text=True, encoding='utf-8', timeout=180)
        assert result.returncode == 0, result
        native = ctypes.CDLL(str(library.with_suffix('.dll')))
        native.f_sum.argtypes = [ctypes.c_int64]
        native.f_sum.restype = ctypes.c_int64
        native.lepus_init()
        assert native.f_sum(100) == 4950
        native.lepus_finish()
        ctypes.windll.kernel32.FreeLibrary(ctypes.c_void_p(native._handle))
    print('静态 LLVM：单文件隔离编译、无 LLVM DLL、无 clang PATH、可执行文件与 C ABI 共享库全部通过')


if __name__ == '__main__':
    main()
