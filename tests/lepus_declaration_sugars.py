"""检查返回控制表达式、局部具名闭包与字段派生的语义边界。"""
from compiler_path import compiler_path
from pathlib import Path
import argparse
import json
import os
import subprocess
from project_temp import tempfile
ROOT = Path(__file__).resolve().parents[1]
BINARY = Path(os.environ.get('LEPUS_BIN', str(compiler_path())))

def run(arguments, timeout=60):
    """以真实编译器运行验证场景，返回完整的退出状态与诊断。"""
    return subprocess.run([str(BINARY), *map(str, arguments)], cwd=ROOT, capture_output=True, text=True, encoding='utf-8', timeout=timeout)

def main():
    """验证正常程序，以及即使不调用也必须拒绝的类型和生命周期错误。"""
    global BINARY
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--lepus',type=Path,default=BINARY)
    options = parser.parse_args()
    BINARY = options.lepus.resolve()
    with tempfile.TemporaryDirectory(prefix='declaration-sugar-samples-') as directory:
        for name in ('return_expression', 'named_function', 'derive'):
            result = run(['run', ROOT / f'example/samples/{name}.lep', '--out', Path(directory) / name])
            expected = (ROOT / f'example/expected/{name}.txt').read_text().strip()
            assert result.returncode == 0 and result.stdout.strip() == expected, (name, result.stdout, result.stderr)
    errors = [('fn bad() -> int64[] {return {int64 values[]=new[1];defer {println("{}",values[0]);}yield (values);};} fn main() {}', '延迟清理仍借用'), ('fn bad<T>(T value) -> T {return if(true){int32 small=1;yield (small);}else{yield (value);};} fn main() {bad<int64>(2);}', '类型必须一致'), ('fn bad<T>(T value) -> T {return {return value;};} fn main() {bad<int64>(2);}', '禁止嵌套 return'), ('fn bad() -> int64 { return { return 1; }; } fn main() {}', '禁止嵌套 return'), ('fn bad() -> int64 { return loop { break target; }; } fn main() {}', '禁止按循环标签退出'), ('fn bad() -> int64 { return loop { break level all extra; }; } fn main() {}', 'LEP1001'), ('fn bad(bool yes) -> int64 {return if(yes){int32 small=1;yield (small);}else{int64 large=2;yield (large);};} fn main() {}', '类型必须一致'), ('fn bad(bool yes) -> int64 {return {if(yes){yield (1);}};} fn main() {}', '每条正常路径'), ('fn bad() -> int64 &const {return {int64 local=1;yield (&local);};} fn main() {}', 'LEP1204'), ('fn bad() -> String {return {String local="owned";defer {println("{}",local);}yield (local);};} fn main() {}', '延迟清理仍借用'), ('fn main() {int64 x=1;fn bad() -> int64 {x=2;let __boom = x;}bad();}', 'LEP1203'), ('fn bad() -> int64 fn() {int64 x=1;fn read() -> int64 {return x;}return read;} fn main() {}', 'LEP1204'), ('fn main() {int64 value=1 + fn bad() -> int64 {let __boom = 2;};}', None)]
    (ROOT / 'tmp').mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='declaration-sugars-', dir=ROOT / 'tmp') as directory:
        for index, (source, message) in enumerate(errors):
            path = Path(directory) / f'bad-{index}.lep'
            path.write_text(source, encoding='utf-8')
            result = run(['check', path, 'json'])
            assert result.returncode != 0, (source, result.stdout)
            if message:
                diagnostics = json.loads(result.stdout)['diagnostics']
                assert any((message in item['message'] or message == item['code'] for item in diagnostics)), (source, diagnostics)
    print(f'声明语法糖：3 个正常程序、{len(errors)} 个语义与生命周期错误通过')
if __name__ == '__main__':
    main()
