"""验证 Any、枚举、闭包、结构体、接口胖引用与错误边界，无外部依赖。"""
from compiler_path import compiler_path
from pathlib import Path
import argparse
import os
import subprocess
ROOT = Path(__file__).resolve().parents[1]
WORK = ROOT / 'build/lepus-object-types'
EXE = '.exe' if os.name == 'nt' else ''

def execute(*args):
    """收集中文诊断和资源泄漏信息，限制程序执行时间。"""
    return subprocess.run([str(x) for x in args], cwd=ROOT, env=dict(os.environ, LEPUS_LANG='zh'), capture_output=True, encoding='utf-8', errors='replace', timeout=240)

def main():
    """三种执行路径验证正常组合，错误用例区分编译期与运行期。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--lepus', type=Path, default=compiler_path())
    parser.add_argument('--vm', type=Path)
    args = parser.parse_args()
    compiler = args.lepus.resolve()
    WORK.mkdir(parents=True, exist_ok=True)
    source = ROOT / 'example/samples/object_type_combinations.lep'
    expected = 'object type combinations OK\n'
    for backend in ('run',):
        output = WORK / (backend + EXE)
        result = execute(compiler, backend, source, '--out', output, *[])
        assert result.returncode == 0, (backend, result.stderr)
        assert result.returncode == 0 and result.stdout == expected and (not result.stderr), result
    if args.vm:
        prefix = WORK / 'binary'
        result = execute(compiler, 'svmb', source, '--out', prefix)
        assert result.returncode == 0, result.stderr
        result = execute(args.vm.resolve(), 'run', prefix.with_suffix('.svmb'), '--data', prefix.with_suffix('.data.bin'), '--layout', prefix.with_suffix('.layout'))
        assert result.returncode == 0 and result.stdout.partition('\n\n;')[0] == expected.rstrip() and (not result.stderr), result
        assert '没释放' not in result.stdout, result
    errors = {'local_struct': 'struct S{String name;};fn main() {S value;Any box;box.set(value);}', 'local_enum': 'enum E{Empty,Text(String value);};fn main() {E value=E::Text("x");Any box;box.set(value);}', 'temporary_struct': 'struct S{String name;};fn make() -> S {S value;return value;}fn main() {Any box;box.set(make());}', 'local_array': 'fn main() {int64 values[2];Any box;box.set(values);}', 'runtime_array': 'fn main() {int64 values[]=new[2];Any box;box.set(values);}', 'readonly_function': 'int64 fn(int64) global;fn add(int64 x) -> int64 {return x;}fn main() {global=add;Any box;box.set(&global);(int64 fn(int64)) &const ref=box.getReference();ref=add;}', 'readonly_object': 'fn main() {const Any box=1;box.set(2);}', 'get_value_reference': 'int64 global;fn main() {Any box;box.set(&global);int64 &const ref=box.getValue();}', 'get_reference_value': 'fn main() {Any box;box.set(1);int64 value=box.getReference();}', 'optional_value': 'fn main() {Any box;Option<int64> value=box.getOptional();}', 'escape_box': 'fn bad() -> Any {int64 local=1;Any box;box.set(&local);return box;}fn main() {}', 'escape_box_copy': 'fn bad() -> Any {int64 local=1;Any box;box.set(&local);return box.copy();}fn main() {}', 'escape_optional': 'fn bad() -> Option<int64 &const> {int64 local=1;Any box;box.set(&local);return box.getOptional();}fn main() {}', 'escape_reference': 'fn bad() -> int64 &const {int64 local=1;Any box;box.set(&local);return box.getReference();}fn main() {}', 'escape_forwarded': 'fn wrap(int64 &const ref) -> Any {Any box;box.set(&ref);return box;}fn bad() -> Any {int64 local=1;return wrap(&local);}fn main() {}', 'escape_container': 'fn bad() -> List<Any> {int64 local=1;Any box;box.set(&local);List<Any> values;values.push(box);return values;}fn main() {}', 'escape_global': 'Any global;fn main() {int64 local=1;global.set(&local);}', 'escape_inner_block': 'fn main() {Any box;{int64 local=1;box.set(&local);}}', 'opaque_argument': 'Any global;fn store(Any box) {global=box;}fn main() {int64 local=1;Any box;box.set(&local);store(box);}', 'opaque_function_argument': 'Any global;fn store(Any box) {global=box;}fn main() {int64 local=1;Any box;box.set(&local);void fn(Any) callback=store;callback(box);}', 'opaque_variadic_argument': 'Any global;fn store(Any... boxes) {global=boxes[0];}fn main() {int64 local=1;Any box;box.set(&local);store(box);}', 'opaque_enum_receiver': 'Any global;fn save(Any box) -> Any {global=box;return box;}fn main() {int64 local=1;Any box;box.set(&local);Option<Any> item=Option<Any>::Value(box);item.transform(save);}', 'opaque_struct_argument': 'struct S{Any value;};S global;fn save(S value) {global=value;}fn main() {int64 local=1;S value;value.value.set(&local);save(value);}'}
    for name, text in errors.items():
        invalid = WORK / (name + '.lep')
        invalid.write_text(text + '\n', encoding='utf-8')
        result = execute(compiler, '--check', invalid)
        assert result.returncode != 0 and result.stderr, (name, result)
        if name.startswith(('escape_', 'opaque_')):
            assert 'LEP1204' in result.stderr, (name, result.stderr)
        if name.startswith('readonly_'):
            assert '只读' in result.stderr or '不可变' in result.stderr, (name, result.stderr)
    runtime_errors = {'scalar_mismatch': 'fn main() {Any box;box.set("x");int64 value=box.getValue();let __boom = value;}', 'function_mismatch': 'fn add(int64 x) -> int64 {return x;}fn main() {Any box;box.set(add);int64 fn(float64) value=box.getValue();}', 'enum_mismatch': 'enum A{X;};enum B{Y;};A global;fn main() {Any box;box.set(global);B value=box.getValue();}', 'empty_value': 'fn main() {Any box;int64 value=box.getValue();let __boom = value;}', 'readonly_interface': 'trait I{fn bump() ;};struct S {int64 value; } impl I for S {}; impl S {fn bump() {self.value=self.value+1;}};S global;fn main() {Any box;box.set(&global);I &const view=box.getReference();view.bump();}'}
    for name, text in runtime_errors.items():
        invalid = WORK / (name + '.lep')
        invalid.write_text(text + '\n', encoding='utf-8')
        result = execute(compiler, 'run', invalid, '--out', WORK / name)
        assert result.returncode == 1 and '运行期错误' in result.stderr, (name, result)
        if name == 'readonly_interface':
            assert '只读接收者不能调用修改方法' in result.stderr, result.stderr
        executable = WORK / (name + EXE)
if __name__ == '__main__':
    main()
