"""验证引用返回与跨作用域保存的生命周期检查，不依赖第三方包。"""
from compiler_path import compiler_path
from pathlib import Path
import argparse
import json
import os
import subprocess
ROOT = Path(__file__).resolve().parents[1]
WORK = ROOT / 'build/lepus-reference-escape'

def execute(*args):
    """运行工具并保留诊断和资源清理输出。"""
    return subprocess.run([str(arg) for arg in args], cwd=ROOT, capture_output=True, encoding='utf-8', errors='replace', timeout=180)

def main():
    """运行正常生命周期及独立的逃逸拒绝场景。"""
    parser = argparse.ArgumentParser()
    parser.add_argument('--lepus', type=Path, default=compiler_path())
    args = parser.parse_args()
    compiler = args.lepus.resolve()
    WORK.mkdir(parents=True, exist_ok=True)
    cases = {'local': 'fn bad() -> int64 &mut {int64 x=1;return &x;}', 'alias': 'fn bad() -> int64 &mut {int64 x=1;int64 &mut a=&x;int64 &const b=a;return (int64 &mut)b;}', 'value_parameter': 'fn bad(int64 x) -> int64 &mut {return &x;}', 'string_parameter': 'fn bad(String x) -> String &const {return &x;}', 'struct_parameter': 'struct S{int64 x;};fn bad(S s) -> int64 &mut {return &s.x;}', 'field': 'struct S{int64 x;};fn bad() -> int64 &mut {S s;return &s.x;}', 'identity': 'fn identity(int64 &mut x) -> int64 &mut {return x;}fn bad() -> int64 &mut {int64 x=1;return identity(&x);}', 'option': 'fn bad() -> Option<int64 &mut> {int64 x=1;return Option<int64 &mut>::Value(&x);}', 'option_alias': 'fn bad() -> Option<int64 &mut> {int64 x=1;Option<int64 &mut> a=Option<int64 &mut>::Value(&x);return a;}', 'option_unwrap': 'fn bad() -> int64 &mut {int64 x=1;Option<int64 &mut> a=Option<int64 &mut>::Value(&x);return a.unwrap();}', 'tuple': 'fn bad() -> (int64 &mut,int64) {int64 x=1;return (&x,2);}', 'global_store': 'Option<int64 &mut> saved;fn bad() {int64 x=1;saved=Option<int64 &mut>::Value(&x);}', 'parameter_store': 'Option<int64 &mut> saved;fn bad(int64 &mut x) {saved=Option<int64 &mut>::Value(x);}', 'outer_store': 'fn bad() {Option<int64 &mut> saved;{int64 x=1;saved=Option<int64 &mut>::Value(&x);}}', 'output_store': 'fn bad(Option<int64 &mut> &mut saved) {int64 x=1;saved=Option<int64 &mut>::Value(&x);}', 'reference_field': 'struct Box{int64 &mut value;};fn bad() -> Box {int64 x=1;Box b;b.value=&x;return b;}', 'outer_field': 'struct Box{int64 &mut value;};fn bad() {Box b;{int64 x=1;b.value=&x;}}', 'rebind': 'fn bad() {int64 x=1;int64 &mut p=&x;{int64 y=2;p=&y;}}', 'destructure': 'fn bad() -> int64 &const {int64 x=1;(int64 &const,int64) pair=(&x,2);let (p,n)=pair;return p;}', 'match': 'fn bad() -> int64 &mut {int64 x=1;Option<int64 &mut> a=Option<int64 &mut>::Value(&x);match(a){Option<int64 &mut>::Value(p)=>{return p;}Option<int64 &mut>::None=>{return &global;}}return &global;}int64 global=0;', 'list_push': 'fn bad() -> List<int64 &mut> {int64 x=1;List<int64 &mut> values;values.push(&x);return values;}', 'outer_list': 'fn bad() {List<int64 &mut> values;{int64 x=1;values.push(&x);}}', 'list_index': 'fn bad() -> List<int64 &mut> {int64 x=1;List<int64 &mut> values;values.push(&global);values[0]=&x;return values;}int64 global=0;', 'allocated_payload': 'struct Box{int64 &mut value; }; impl Box {fn Box(int64 &mut x) {self.value=&x;}};fn bad() -> Box &mut {int64 x=1;Box &mut b=new(&x);return b;}', 'temporary_receiver': 'struct S{int64 x; }; impl S {fn reference() -> int64 &mut {return &self.x;}};fn make() -> S {S x;return x;}fn bad() -> int64 &mut {return make().reference();}', 'field_alias': 'struct Box{int64 &mut value;};fn bad() -> Box {int64 x=1;Box b;Box &mut p=&b;p.value=&x;return b;}', 'list_alias': 'fn bad() -> List<int64 &mut> {int64 x=1;List<int64 &mut> values;List<int64 &mut> &mut p=&values;p.push(&x);return values;}'}
    for name, source in cases.items():
        path = WORK / (name + '.lep')
        path.write_text(source + '\nfn main() {return;}\n', encoding='utf-8')
        result = execute(compiler, '--check', path)
        assert result.returncode != 0 and 'LEP1204' in result.stderr, (name, result)
        result = execute(compiler, '--diagnostics=json', path)
        diagnostic = json.loads(result.stdout)['diagnostics'][0]
        assert result.returncode != 0 and diagnostic['code'] == 'LEP1204', (name, result)
        assert Path(diagnostic['span']['file']).name == path.name, (name, diagnostic)
        assert diagnostic['span']['line'] == 1 and diagnostic['span']['column'] >= 1, (name, diagnostic)
    normal = ROOT / 'example/samples/reference_lifetimes.lep'
    result = execute(compiler, 'run', normal, '--out', WORK / 'normal-interpret')
    assert result.returncode == 0 and result.stdout == 'reference lifetimes OK\n' and (not result.stderr), result
if __name__ == '__main__':
    main()
