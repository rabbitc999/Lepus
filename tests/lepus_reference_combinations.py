"""验证引用生命周期与泛型、枚举、回调、容器和构造链的组合边界。"""
from compiler_path import compiler_path
from pathlib import Path
import argparse
import json
import os
import subprocess
ROOT = Path(__file__).resolve().parents[1]
WORK = ROOT / 'build/lepus-reference-combinations'

def execute(*args):
    """执行工具或产物，并保留失败诊断及运行时资源清理输出。"""
    return subprocess.run([str(arg) for arg in args], cwd=ROOT, capture_output=True, encoding='utf-8', errors='replace', timeout=180)

def main():
    """检查组合拒绝路径及解释执行、VM 的正常行为。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--lepus', type=Path, default=compiler_path())
    compiler = parser.parse_args().lepus.resolve()
    WORK.mkdir(parents=True, exist_ok=True)
    cases = {'generic_box': '\nstruct Box<T> { T value; };\nfn relay<T>(T value) -> T { return value; }\nfn bad() -> Box<int64 &mut> {\n    int64 local = 1;\n    Box<int64 &mut> box;\n    box.value = &local;\n    return relay(box);\n}', 'generic_enum': '\nenum Choice<T> { Empty, Found(T value); };\nfn bad() -> Choice<int64 &mut> {\n    int64 local = 1;\n    return Choice<int64 &mut>::Found(&local);\n}', 'nested_result': '\nfn bad() -> Result<Option<int64 &mut>, String> {\n    int64 local = 1;\n    return Result<Option<int64 &mut>, String>::Ok(Option<int64 &mut>::Value(&local));\n}', 'callback_argument': '\n\nfn invoke(int64 &mut fn(int64 &mut) callback, int64 &mut value) -> int64 &mut { return callback(value); }\nfn bad() -> int64 &mut {\n    int64 local = 1;\n    int64 &mut fn(int64 &mut) callback = fn (int64 &mut value) -> int64 &mut { return value; };\n    return invoke(callback, &local);\n}', 'lambda_local': '\nfn main() {\n    let callback = fn () -> int64 &mut {\n        int64 local = 1;\n        return &local;\n    };\n    return;\n}', 'lambda_value_parameter': '\nfn main() {\n    let callback = fn (int64 value) -> int64 &mut { return &value; };\n    return;\n}', 'generic_tuple': '\nfn relay<T>(T value) -> T { return value; }\nfn bad() -> (int64 &const, int64) {\n    int64 local = 1;\n    (int64 &const, int64) pair = (&local, 2);\n    return relay(pair);\n}', 'cast_option': '\nfn bad() -> Option<int64 &mut> {\n    int64 local = 1;\n    int64 &const read = &local;\n    return Option<int64 &mut>::Value((int64 &mut)read);\n}', 'constructor_chain': '\nstruct Entry {\n    String name; }; impl Entry {\n    static fn create(String name) -> Entry { self.name = name; }\n    fn borrow() -> String &const { return &self.name; }\n};\nfn bad() -> String &const {\n    return Entry::create("temporary").borrow();\n}', 'static_factory_chain': '\nstruct Entry {\n    String name; }; impl Entry {\n    static fn make() -> Entry { Entry entry; entry.name = "temporary"; return entry; }\n    fn borrow() -> String &const { return &self.name; }\n};\nfn bad() -> String &const { return Entry::make().borrow(); }\n', 'enum_method_match': '\nint64 global = 0;\nenum Entry {\n    Empty, Ref(int64 &const value); }; impl Entry {\n    fn borrow() -> int64 &const {\n        match (self) {\n            Entry::Ref(p) => { return p; }\n            Entry::Empty => { return &global; }\n        }\n        return &global;\n    }\n};\nfn bad() -> int64 &const { int64 local = 1; return Entry::Ref(&local).borrow(); }\n', 'generic_list': '\nfn relay<T>(T value) -> T { return value; }\nfn bad() -> List<int64 &mut> {\n    int64 local = 1;\n    List<int64 &mut> values;\n    values.push(&local);\n    return relay(values);\n}', 'nested_alias': '\nstruct Box<T> { T value; };\nfn bad() {\n    Box<Option<int64 &mut>> box;\n    Box<Option<int64 &mut>> &mut alias = &box;\n    {\n        int64 local = 1;\n        alias.value = Option<int64 &mut>::Value(&local);\n    }\n}', 'iterator_span': '\n\nfn bad() -> std::core::Iter<int64 &const> {\n    int64 local[2];\n    local[0] = 1;\n    return std::core::fromSpan<int64>(&local[0], 2);\n}'}
    for name, source in cases.items():
        source = source.lstrip('\n')
        if 'void main()' not in source:
            source += '\nfn main() { }\n'
        path = WORK / (name + '.lep')
        path.write_text(source, encoding='utf-8')
        result = execute(compiler, '--check', path)
        assert result.returncode != 0 and 'LEP1204' in result.stderr, (name, result)
        result = execute(compiler, '--diagnostics=json', path)
        assert result.returncode != 0, (name, result)
        diagnostic = json.loads(result.stdout)['diagnostics'][0]
        assert diagnostic['code'] == 'LEP1204', (name, diagnostic)
        span = diagnostic['span']
        assert Path(span['file']).name == path.name, (name, diagnostic)
        lines = source.splitlines()
        assert 1 <= span['line'] <= len(lines) and span['column'] >= 1, (name, diagnostic)
        assert diagnostic['source'].strip() == lines[span['line'] - 1].strip(), (name, diagnostic)
        print(f'[通过] 拒绝：{name}', flush=True)
    source = ROOT / 'example/samples/reference_combinations.lep'
    expected = (ROOT / 'example/expected/reference_combinations.txt').read_text(encoding='utf-8')
    result = execute(compiler, 'run', source, '--out', WORK / 'normal-interpret')
    assert result.returncode == 0 and result.stdout == expected and (not result.stderr), result
    module = WORK / 'borrowed_module.lep'
    module.write_text('module borrowed_module;\nint64 shared = 70;\nfn relay<T>(T value) -> T { return value; }\nfn sharedReference() -> int64 &const { return &borrowed_module::shared; }\n', encoding='utf-8')
    source = WORK / 'module_main.lep'
    source.write_text('import borrowed_module;\nfn main() {\nint64 value = 3;\nint64 &mut p = borrowed_module::relay(&value);\np = 4;\nassert(value == 4 && borrowed_module::sharedReference() == 70);\nprintln("module reference combinations OK");\nreturn;\n}\n', encoding='utf-8')
    result = execute(compiler, 'run', source, '--out', WORK / 'module-interpret')
    assert result.returncode == 0 and result.stdout == 'module reference combinations OK\n' and (not result.stderr), result
    module = WORK / 'bad_borrowed_module.lep'
    source = WORK / 'bad_module_main.lep'
    module.write_text('module bad_borrowed_module;\n' + cases['constructor_chain'].lstrip('\n'), encoding='utf-8')
    source.write_text('import bad_borrowed_module;\nfn main() { return; }\n', encoding='utf-8')
    result = execute(compiler, '--check', source)
    assert result.returncode != 0 and 'LEP1204' in result.stderr, result
    result = execute(compiler, '--diagnostics=json', source)
    assert result.returncode != 0, result
    diagnostic = json.loads(result.stdout)['diagnostics'][0]
    assert diagnostic['code'] == 'LEP1204' and Path(diagnostic['span']['file']).name == module.name, diagnostic
    assert diagnostic['span']['line'] == 8 and diagnostic['span']['column'] >= 1, diagnostic
    assert diagnostic['source'].strip() == 'return Entry::create("temporary").borrow();', diagnostic
if __name__ == '__main__':
    main()
