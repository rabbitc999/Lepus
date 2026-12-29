"""验证 Any 目标装箱、异构泛型容器、精确解包及资源和借用边界。"""
from compiler_path import compiler_path
from pathlib import Path
import argparse
import os
import subprocess
ROOT = Path(__file__).resolve().parents[1]

def main():
    """用默认优化的 VM 与 checked VM 检查装箱的统一行为。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--lepus', type=Path, default=compiler_path())
    args = parser.parse_args()
    compiler = args.lepus.resolve()
    work = ROOT / 'tmp/lepus-any-generics'
    work.mkdir(parents=True, exist_ok=True)
    cases = {'macro': ((ROOT / 'example/samples/any_generics.lep').read_text(encoding='utf-8'), 'A=6 B=4\n1 2\n'), 'containers': ('fn main() {\n    List<Any> list = [1, "two", true, 1.5];\n    list.push(\'A\');\n    Any character = list[4];\n    assert(tryGet<char>(&character).unwrap() == \'A\');\n    list.insert(1, "inserted");\n    Any text = list[1];\n    assert(tryGet<String>(&text).unwrap() == "inserted");\n    list[1] = false;\n    Any flag = list[1];\n    assert(tryGet<bool>(&flag).unwrap() == false);\n    Any number = list[0];\n    assert(isType<int64>(&number));\n    assert(!isType<float64>(&number));\n    assert(!tryGet<String>(&number).isValue());\n    List<Any> copied = list;\n    list.clear();\n    assert(copied.len() == 6);\n    Set<Any> values;\n    Any key = "key";\n    values.add(key);\n    values.add(key);\n    values.add(2);\n    values.add(false);\n    assert(values.len() == 3);\n    assert(values.has(key) != 0);\n    Map<Any, Any> map;\n    map.put(key, "before");\n    map.put(key, 7);\n    map.put(2, "two");\n    assert(map.len() == 2);\n    Any value = map[key];\n    assert(tryGet<int64>(&value).unwrap() == 7);\n    Map<String, Any> named = {"answer": 42, "text": "hello"};\n    Any answer = named["answer"];\n    assert(tryGet<int64>(&answer).unwrap() == 42);\n    Map<Any, int64> keys;\n    keys.put(key, 1);\n    assert(keys[key] == 1);\n    println("containers OK");\n    return;\n}', 'containers OK\n'), 'generic': ('struct Box<T> { T value; };\nfn identity<T>(T value) -> T { return value; }\nfn returned() -> Any { return "returned"; }\nfn resultBlock() -> Any { return { yield (9); }; }\nint64 calls = 0;\nfn fresh() -> String { calls = calls + 1; return "fresh" + " text"; }\nfn main() {\n    Any value = identity<Any>(fresh());\n    assert(calls == 1);\n    assert(tryGet<String>(&value).unwrap() == "fresh text");\n    Box<Any> box;\n    box.value = 17;\n    assert(tryGet<int64>(&box.value).unwrap() == 17);\n    Option<Any> optional = Option<Any>::Value("optional");\n    Any payload = optional.unwrap();\n    assert(tryGet<String>(&payload).unwrap() == "optional");\n    value = returned();\n    assert(tryGet<String>(&value).unwrap() == "returned");\n    value = resultBlock();\n    assert(tryGet<int64>(&value).unwrap() == 9);\n    List<int64> numbers = [1, 2];\n    List<Any> mixed;\n    mixed.push(numbers);\n    numbers.push(3);\n    Any nested = mixed[0];\n    List<int64> extracted = tryGet<List<int64>>(&nested).unwrap();\n    assert(extracted.len() == 2);\n    int64 bias = 5;\n    let callback = fn copy (int64 x) -> int64 { x + bias };\n    mixed.push(callback);\n    Any callable = mixed[1];\n    let extractedCallback = tryGet<int64 fn(int64)>(&callable).unwrap();\n    assert(extractedCallback(3) == 8);\n    Any preserved = value;\n    value.clear();\n    assert(tryGet<int64>(&preserved).unwrap() == 9);\n    assert(value.isEmpty());\n    assert(!tryGet<int64>(&value).isValue());\n    value.set("again");\n    assert(isType<String>(&value));\n    println("generic OK");\n    return;\n}', 'generic OK\n')}
    cases['interfaces'] = ('trait Readable { fn read() -> int64 ; };\ntrait Writable { fn write(int64 value) ; };\nstruct Counter  {\n    int64 value; } impl Readable for Counter {} impl Writable for Counter {}; impl Counter {\n    fn read() -> int64 { return self.value; }\n    fn write(int64 value) { self.value = value; }\n};\nCounter global;\nfn globalView() -> Readable &const { return &global; }\nfn consume(Readable &const value) -> int64 { return value.read(); }\nfn forward(Counter &const value) -> Readable &const { return &value; }\nfn main() {\n    Counter counter;\n    counter.value = 7;\n    Readable &const reader = &counter;\n    Writable &mut writer = &counter;\n    assert(reader.read() == 7);\n    writer.write(11);\n    assert(reader.read() == 11);\n    Readable &const copied = reader;\n    assert(copied.read() == 11);\n    assert(consume(&counter) == 11);\n    Readable &const forwarded = forward(&counter);\n    assert(forwarded.read() == 11);\n    global.value = 13;\n    Readable &const saved = globalView();\n    assert(saved.read() == 13);\n    println("interfaces OK");\n    return;\n}', 'interfaces OK\n')
    env = dict(os.environ, LEPUS_LANG='zh')
    for name, (code, expected) in cases.items():
        source = work / (name + '.lep')
        source.write_text(code, encoding='utf-8')
        for backend in ('run',):
            output = work / (name + '-' + backend + ('.exe' if os.name == 'nt' else ''))
            result = subprocess.run([str(compiler), backend, str(source), '--out', str(output)], cwd=ROOT, env=env, capture_output=True, encoding='utf-8', timeout=240)
            assert result.returncode == 0, (name, backend, result.stdout, result.stderr)
            assert (result.returncode, result.stdout, result.stderr) == (0, expected, ''), (name, backend, result)
    errors = {'interface_missing': 'trait I{fn read() -> int64 ;};struct S{ }; impl S {fn read() -> int64 {return 1;}};fn main() {S s;I &const i=&s;}', 'interface_mutability': 'trait I{fn write() ;};struct S { } impl I for S {}; impl S {fn write() {}};fn main() {S original;const S s=original;I &mut i=&s;}', 'interface_escape': 'trait I{fn read() -> int64 ;};struct S { } impl I for S {}; impl S {fn read() -> int64 {return 1;}};fn bad() -> I &const {S s;return &s;}fn main() {}', 'interface_inner_scope': 'trait I{fn read() -> int64 ;};struct S { } impl I for S {}; impl S {fn read() -> int64 {return 1;}};fn main() {S outer;I &const i=&outer;{S inner;i=&inner;}let __boom = i.read();}', 'mixed_return_branches': 'fn bad(bool b) -> Any {return if(b){1}else{"text"};}fn main() {}', 'typed_list': 'fn main() {List<int64> values;values.push("bad");}', 'local_struct': 'struct S{int64 x;};fn main() {S s;List<Any> values;values.push(s);}', 'local_array': 'fn main() {int64 a[2];List<Any> values;values.push(a);}', 'escape_list': 'fn bad() -> List<Any> {int64 x=1;List<Any> a;a.push(&x);return a;}fn main() {}', 'escape_map': 'fn bad() -> Map<String,Any> {int64 x=1;Map<String,Any> a;a.put("x",&x);return a;}fn main() {}', 'escape_return': 'fn bad() -> Any {int64 x=1;return &x;}fn main() {}', 'readonly_clear': 'fn main() {const Any a=1;a.clear();}', 'clear_arguments': 'fn main() {Any a;a.clear(1);}', 'void_box': 'fn nothing() {} fn main() {List<Any> a;a.push(nothing());}'}
    for name, code in errors.items():
        source = work / (name + '.lep')
        source.write_text(code, encoding='utf-8')
        result = subprocess.run([str(compiler), 'check', str(source)], cwd=ROOT, env=env, capture_output=True, encoding='utf-8', timeout=60)
        assert result.returncode != 0, (name, result.stdout, result.stderr)
    source = work / 'interface-readonly-runtime.lep'
    source.write_text('trait I{fn write() ;};struct S {int64 x; } impl I for S {}; impl S {fn write() {self.x=1;}};fn main() {S s;I &const i=&s;i.write();}', encoding='utf-8')
    for backend in ('run',):
        output = work / ('interface-readonly-' + backend + ('.exe' if os.name == 'nt' else ''))
        result = subprocess.run([str(compiler), backend, str(source), '--out', str(output)], cwd=ROOT, env=env, capture_output=True, encoding='utf-8', timeout=240)
        assert result.returncode != 0 and '只读接收者' in result.stderr, result
if __name__ == '__main__':
    main()
