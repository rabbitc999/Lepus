"""验证函数默认参数的绑定、求值时机、资源与错误诊断。"""
from compiler_path import compiler_path
from pathlib import Path
import argparse
import os
import subprocess
from project_temp import tempfile
ROOT = Path(__file__).resolve().parents[1]

def main():
    """运行原生 BUILD 默认参数回归，并检查非法默认参数。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--lepus', type=Path, default=compiler_path())
    args = parser.parse_args()
    compiler = args.lepus.resolve()
    env = dict(os.environ, LEPUS_LANG='zh')

    def run(*command):
        return subprocess.run([str(x) for x in command], cwd=ROOT, env=env, capture_output=True, encoding='utf-8', errors='replace', timeout=240)
    with tempfile.TemporaryDirectory(prefix='lepus-default-arguments-') as folder:
        work = Path(folder)
        source = ROOT / 'tests/fixtures/default_arguments.lep'
        for backend in ('run',):
            output = work / (backend + ('.exe' if os.name == 'nt' else ''))
            result = run(compiler, backend, source, 'out', output)
            assert result.returncode == 0, (backend, result.stdout, result.stderr)
            if backend != 'run':
                result = run(output)
            assert (result.returncode, result.stdout, result.stderr) == (0, 'defaults ok\n', ''), result
        cases = {'invalid_expression_unused': ('fn f(int64 a=true+1) -> int64 {return a;}', '不能隐式混用'), 'required_after_default': ('fn f(int64 a=1,int64 b) -> int64 {return b;}', '默认参数后不能有必填参数'), 'wrong_type_unused': ('fn f(int64 a="bad") -> int64 {return a;}', '类型'), 'parameter_reference': ('fn f(int64 a,int64 b=a) -> int64 {return b;}', '不能引用形参'), 'unknown_name': ('fn f(int64 a=missing) -> int64 {return a;}', 'missing'), 'missing_required': ('fn f(int64 a,int64 b=2) -> int64 {return a+b;} fn main() {let __boom = f();}', '重载'), 'too_many': ('fn f(int64 a=2) -> int64 {return a;} fn main() {let __boom = f(1,2);}', '重载'), 'ambiguous': ('fn f(int64 a=1) -> int64 {return a;} fn f(String a="x") -> int64 {return 2;} fn main() {let __boom = f();}', '多个重载'), 'function_pointer': ('fn f(int64 a=1) -> int64 {return a;} fn main() {int64 fn(int64) p=f;let __boom = p();}', '实参个数'), 'enum_payload': ('enum E{Value(int64 a=1);};', '载荷不能使用默认参数'), 'interface': ('trait I{fn f(int64 a=1) -> int64 ;};', '接口方法暂不支持默认参数'), 'self_reference': ('struct S{int64 x; }; impl S {fn f(int64 a=self.x) -> int64 {return a;}};', '不能引用 self')}
        for name, (code, diagnostic) in cases.items():
            if 'main()' not in code:
                code += 'fn main() {}'
            invalid = work / (name + '.lep')
            invalid.write_text(code, encoding='utf-8')
            result = run(compiler, 'check', invalid, 'json')
            assert result.returncode != 0 and diagnostic in result.stdout + result.stderr, (name, result.stdout, result.stderr)
if __name__ == '__main__':
    main()
