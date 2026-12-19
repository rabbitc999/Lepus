"""验证嵌套函数值调用直接接收 fn 实参，保留类型检查及临时闭包所有权。"""
from compiler_path import compiler_path
import os
from pathlib import Path
import subprocess
from project_temp import tempfile
ROOT = Path(__file__).resolve().parents[1]
COMPILER = Path(os.environ.get('LEPUS_COMPILER', compiler_path()))
SAMPLE = ROOT / 'example/samples/fn_inline_arguments.lep'

def invoke(*arguments):
    """固定中文诊断和非交互输入，捕获后端退出码及输出。"""
    return subprocess.run([str(value) for value in arguments], cwd=ROOT, env=dict(os.environ, LEPUS_LANG='zh', LEPUS_NO_STDIN_INPUT='1'), capture_output=True, encoding='utf-8', errors='replace', timeout=240)

def main():
    """解释执行和 VM 验证直接、推导、命名及捕获回调，并拒绝不匹配的签名。"""
    source = SAMPLE.read_text(encoding='utf-8')
    original = 'let tt = ff(fn (int64 x) -> int64 { x + 1 }, fn (int64 x) -> int64 { x + 2 });'
    variants = {'direct': original, 'inferred': 'let tt = ff(fn(x) { x + 1 }, fn(x) { x + 2 });', 'variables': 'int64 fn(int64) a=fn (int64 x) -> int64 {x+1};\n            int64 fn(int64) b=fn (int64 x) -> int64 {x+2};let tt=ff(a,b);', 'mixed': 'int64 fn(int64) a=fn (int64 x) -> int64 {x+1};\n            let tt=ff(a,fn (int64 x) -> int64 {x+2});', 'named': 'int64 fn(int64) a=increment;\n            let tt=ff(increment,fn (int64 x) -> int64 {x+2});', 'capture': 'int64 one=1;List<int64> increments;increments.push(2);\n            let tt=ff(fn copy (int64 x) -> int64 {x+one},\n                       fn copy (int64 x) -> int64 {x+increments[0]});'}
    with tempfile.TemporaryDirectory(prefix='lepus-inline-fn-') as directory:
        work = Path(directory)
        for name, statement in variants.items():
            code = source.replace(original, statement)
            code = 'fn increment(int64 x) -> int64 {return x+1;}\n' + code
            code = code.replace('int64 x = tuple[2];', 'assert(tuple[0](7)==8 && tuple[1](7)==9);\n    int64 x = tuple[2];')
            path = work / (name + '.lep')
            path.write_text(code, encoding='utf-8')
            for level in (0, 2):
                result = invoke(COMPILER, 'run', path, '--out', work / f'{name}-O{level}')
                assert (result.returncode, result.stdout, result.stderr) == (0, '2 5\n', ''), (name, level, result)
        for name, callback in {'wrong-parameter': 'fn (float64 x) -> int64 {return 1;}', 'wrong-result': 'fn (int64 x) -> float64 {return 1.0;}', 'wrong-arity': 'fn (int64 x,int64 y) -> int64 {return x+y;}'}.items():
            path = work / (name + '.lep')
            path.write_text(source.replace('fn (int64 x) -> int64 { x + 1 }', callback), encoding='utf-8')
            result = invoke(COMPILER, '--check', path)
            assert result.returncode != 0, (name, result)
            print(f'[通过] 拒绝 {name}', flush=True)
if __name__ == '__main__':
    main()
