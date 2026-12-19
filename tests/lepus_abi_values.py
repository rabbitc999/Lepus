"""Compile a real C ABI library and verify exported LEPUS value/pointer conversions."""
from compiler_path import compiler_path
from project_temp import tempfile
from pathlib import Path
import json
import argparse
import os
import re
import subprocess
ROOT = Path(__file__).resolve().parents[1]
WORK = ROOT / 'build' / 'lepus-abi-values'
EXE = '.exe' if os.name == 'nt' else ''

def run(args, succeeds=True, env=None):
    result = subprocess.run(list(map(str, args)), cwd=ROOT, text=True, encoding='utf-8', capture_output=True, env=env, timeout=180)
    assert (result.returncode == 0) == succeeds, result.stdout + result.stderr
    return result


def execute(compiler, source, output, succeeds=True, env=None, aot=False):
    """按同一预期验证源码执行或原生产物执行，编译失败也须保留原始诊断。"""
    if not aot:
        return run([compiler, 'run', source, '--out', output], succeeds=succeeds, env=env)
    environment = {**(os.environ if env is None else env)}
    environment['PATH'] = str(WORK) + os.pathsep + environment.get('PATH', '')
    environment['LEPUS_LLVM_CLANG'] = (str(ROOT / 'build/dependencies/llvm/toolchain/bin/clang.exe') if os.name == 'nt' else os.environ.get('LEPUS_LLVM_CLANG', 'clang'))
    command = [compiler, 'build', source, '--out', output]
    result = subprocess.run(list(map(str, command)), cwd=ROOT, text=True, encoding='utf-8', capture_output=True, env=environment, timeout=180)
    if result.returncode != 0:
        assert not succeeds, result.stdout + result.stderr
        return result
    return run([str(output) + EXE], succeeds=succeeds, env=environment)

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--lepus', type=Path, default=compiler_path())
    parser.add_argument('--aot', action='store_true', help='对相同结构体、引用与缓冲区案例验证 LLVM 原生产物')
    options = parser.parse_args()
    compiler = options.lepus.resolve()
    WORK.mkdir(parents=True, exist_ok=True)
    library = WORK / ('native.dll' if os.name == 'nt' else 'native.so')
    native = WORK / 'native.c'
    fixture = ROOT / 'doc' / 'examples' / 'abi_buffers'
    native.write_text((fixture / 'native.c').read_text(encoding='utf-8'), encoding='utf-8')
    run(['gcc', '-shared', *(['-fPIC'] if os.name != 'nt' else []), native, '-o', library])
    mc = WORK / 'values.lep'
    mc.write_text((fixture / 'demo.lep').read_text(encoding='utf-8').replace('"./native.dll"', json.dumps(library.as_posix())), encoding='utf-8')
    from project_temp import tempfile
    temp_root = Path(tempfile.gettempdir())
    before = set(temp_root.glob('lepus-abi-*'))
    immediate = execute(compiler, mc, WORK / 'immediate', aot=options.aot)
    assert immediate.stdout == 'abi-values-ok\n' and immediate.stderr == '', immediate.stdout + immediate.stderr
    assert set(temp_root.glob('lepus-abi-*')) == before, 'ABI bridge temporary directory leaked'
    missing_compiler = {**os.environ, 'LEPUS_ABI_CXX': str(WORK / 'missing-compiler'), 'LEPUS_ABI_NO_CACHE': '1'}
    failed = execute(compiler, mc, WORK / 'missing', succeeds=False, env=missing_compiler, aot=options.aot)
    assert 'LEPUS_ABI_CXX' in failed.stderr, failed.stderr
    assert set(temp_root.glob('lepus-abi-*')) == before, 'failed bridge temporary directory leaked'
    scalar = WORK / 'scalar.lep'
    scalar.write_text('@Native("C", ' + json.dumps(library.as_posix()) + ', "identity") fn identity(int32 value) -> int32 ;\nfn main() { std::core::println("{}", identity((int32)7)); return; }\n', encoding='utf-8')
    small = execute(compiler, scalar, WORK / 'scalar', env=missing_compiler, aot=options.aot)
    assert small.stdout == '7\n' and small.stderr == '', small.stdout + small.stderr
    for length, message in ((3, 'returned null'), (-1, 'buffer length'), (100000000, 'buffer length')):
        bad = WORK / 'bad-length.lep'
        bad.write_text('@Native("C", ' + json.dumps(library.as_posix()) + f', "numbers") int32[] numbers(int32 count) [count];\nvoid main() {{ int32 values[] = numbers((int32){length}); return; }}\n', encoding='utf-8')
        failed = execute(compiler, bad, WORK / 'bad-length', succeeds=False, aot=options.aot)
        assert message in failed.stderr, failed.stderr
        assert set(temp_root.glob('lepus-abi-*')) == before, 'error bridge temporary directory leaked'
    bad = WORK / 'null-reference.lep'
    bad.write_text('struct Packet { int32 value; }; @Native("C", ' + json.dumps(library.as_posix()) + ', "nothing") fn nothing() -> Packet &mut ;\nfn main() { Packet &mut value = nothing(); return; }\n', encoding='utf-8')
    failed = execute(compiler, bad, WORK / 'null-reference', succeeds=False, aot=options.aot)
    assert 'ABI returned null for nonnull reference' in failed.stderr, failed.stderr
    for declaration in ('struct Bad { String text; }; @Native("C", LIBRARY, "f") fn f(Bad p) ;', 'struct Bad unknown { int32 value; }; @Native("C", LIBRARY, "f") fn f(Bad p) ;', '@Native("C", LIBRARY, "f") fn f(int32 count) -> int32[] ;', '@Native("C", LIBRARY, "f") fn f(int32 &mut &mut p) ;'):
        bad = WORK / 'bad.lep'
        bad.write_text(declaration.replace('LIBRARY', json.dumps(library.as_posix())) + '\nfn main() { return; }\n', encoding='utf-8')
        result = run([compiler, 'build', bad, '--emit-llvm', '--out', WORK / 'bad'], succeeds=False)
        assert 'abi' in result.stderr.lower() or '语法错误' in result.stderr, result.stderr
    print(('unchecked BUILD' if options.aot else 'checked BUILD') + ' ABI 值、引用和非空返回检查通过')
if __name__ == '__main__':
    main()
