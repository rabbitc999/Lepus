"""显式/隐式转换协议的解释与 VM、只读性及值语义回归。"""
from compiler_path import compiler_path
from pathlib import Path
import argparse
import os
import json
import subprocess
from project_temp import tempfile
import unittest
ROOT = Path(__file__).resolve().parents[1]
COMPILER = compiler_path()

class ConversionTests(unittest.TestCase):

    def setUp(self):
        self.temp = tempfile.TemporaryDirectory(prefix='lepus-conversions-')
        self.addCleanup(self.temp.cleanup)
        self.work = Path(self.temp.name)

    def run_program(self, code, expected=''):
        source = self.work / 'main.lep'
        source.write_text(code, encoding='utf-8')
        for backend in ('run',):
            with self.subTest(backend=backend):
                output = self.work / (backend + ('.exe' if os.name == 'nt' else ''))
                command = [str(COMPILER), backend, str(source), 'out', str(output)]
                if backend != 'run':
                    command += ['opt', '0']
                result = subprocess.run(command, cwd=ROOT, capture_output=True, text=True, encoding='utf-8', errors='replace', timeout=240)
                self.assertEqual(result.returncode, 0, (result.stdout, result.stderr))
                if backend != 'run':
                    result = subprocess.run([str(output)], capture_output=True, text=True, encoding='utf-8', errors='replace', timeout=60)
                self.assertEqual((result.returncode, result.stdout, result.stderr), (0, expected, ''))

    def test_protocol_selection(self):
        self.run_program((ROOT / 'example/samples/conversion_interfaces.lep').read_text(encoding='utf-8'), 'conversions: implicit=7 explicit=107 generic=9\n')

    def test_string_and_source_lifetime(self):
        self.run_program('\nint64 drops = 0;\nstruct Source  {\n    String text; } impl ExplicitConvert<String> for Source {} impl Drop for Source {}; impl Source {\n    fn explicitConvert() -> String { return self.text; }\n    fn drop() { drops = drops + 1; }\n};\nstruct Automatic  {\n    String text; } impl ImplicitConvert<String> for Automatic {}; impl Automatic {\n    fn implicitConvert() -> String { return self.text; }\n};\nfn make() -> Source { Source s; s.text="source"; return s; }\nfn use(String value) -> String { return value; }\nfn returned(Automatic &const value) -> String { return value; }\nfn variadic(String... values) { assert(values[0]=="automatic"); assert(values[1]=="automatic"); }\nfn main() {\n    Source named=make();\n    String explicit=cast<String>(named);\n    explicit[0]=\'X\'; assert(named.text=="source");\n    {\n        int64 i=0;\n        while (i<20) {\n\n        String temporary=cast<String>(make());\n        assert(temporary=="source");\n    \n            i=i+1;\n        }\n    }\n    assert(drops==20);\n    Automatic value;value.text="automatic";\n    String first=value; String second=use(value); String third=returned(&value);\n    first[0]=\'X\';assert(value.text=="automatic");\n    first=value;assert(first==second && second==third);\n    List<String> items;items.push(value);assert(items[0]=="automatic");\n    assert(value.text=="automatic");\n    return;\n}')

    def test_aggregate_values(self):
        self.run_program('\nstruct Target { String text; List<int64> numbers; };\nstruct Source  {\n    String text; } impl ImplicitConvert<Target> for Source {} impl ExplicitConvert<Target> for Source {}; impl Source {\n    fn implicitConvert() -> Target { Target t;t.text=self.text;t.numbers.push(7);return t; }\n    fn explicitConvert() -> Target { Target t;t.text=self.text;t.numbers.push(8);return t; }\n};\nfn returned(Source &const s) -> Target { return s; }\nfn consume(Target t) -> int64 { assert(t.text=="hello");return t.numbers[0]; }\nfn main() {\n    Source s;s.text="hello";\n    Target a=s;Target b=s;Target c=cast<Target>(s);\n    a.text[0]=\'X\';a.numbers[0]=10;\n    assert(b.text=="hello" && b.numbers[0]==7 && c.numbers[0]==8);\n    a=s;assert(a.text=="hello" && a.numbers[0]==7);\n    Target r=returned(&s);assert(r.numbers[0]==7);\n    assert(consume(s)==7);\n    List<Target> items;items.push(s);assert(items[0].numbers[0]==7);\n    Map<String,Target> literal={"key":s};assert(literal["key"].numbers[0]==7);\n    assert(s.text=="hello");\n    return;\n}')

    def test_object_results(self):
        self.run_program('\nstruct Source  { } impl ImplicitConvert<Any> for Source {} impl ExplicitConvert<Any> for Source {}; impl Source {\n    fn implicitConvert() -> Any { Any value=7;return value; }\n    fn explicitConvert() -> Any { Any value=8;return value; }\n};\nfn returned(Source &const source) -> Any { return source; }\nfn consume(Any value) -> int64 { return (int64)value.getValue(); }\nfn main() {\n    Source source;\n    Any a=source;assert((int64)a.getValue()==7);\n    a=source;assert((int64)a.getValue()==7);\n    Any b=cast<Any>(source);assert((int64)b.getValue()==8);\n    Any c=returned(&source);assert((int64)c.getValue()==7);\n    assert(consume(source)==7);\n    List<Any> items;items.push(source);Any item=items[0];\n    assert((int64)item.getValue()==7);\n    return;\n}')

    def test_compile_time_rejections(self):
        cases = {'explicit_only': 'struct S { } impl ExplicitConvert<int64> for S {}; impl S {fn explicitConvert() -> int64 {return 1;}};fn main() {S s;int64 x=s;}', 'wrong_signature': 'struct S { } impl ImplicitConvert<int64> for S {}; impl S {fn implicitConvert() -> String {return "x";}};fn main() {}', 'missing_method': 'struct S {int64 value;} impl ImplicitConvert<int64> for S {};fn main() {}', 'no_chain': 'struct S { } impl ImplicitConvert<int32> for S {}; impl S {fn implicitConvert() -> int32 {return (int32)1;}};fn main() {S s;int64 x=s;}', 'readonly_implicit': 'struct S {int64 n; } impl ImplicitConvert<int64> for S {}; impl S {fn implicitConvert() -> int64 {self.n=self.n+1;return self.n;}};fn main() {S original;const S s=original;int64 x=s;}', 'readonly_indirect_explicit': 'struct S {int64 n; } impl ExplicitConvert<int64> for S {}; impl S {fn explicitConvert() -> int64 {self.n=self.n+1;return self.n;}fn read() -> int64 {return (int64)self;}};fn main() {S original;const S s=original;let __boom = s.read();}', 'readonly_indirect_implicit': 'struct S {int64 n; } impl ImplicitConvert<int64> for S {}; impl S {fn implicitConvert() -> int64 {self.n=self.n+1;return self.n;}fn read() -> int64 {return self;}};fn main() {S original;const S s=original;let __boom = s.read();}', 'readonly_indirect_assignment': 'struct S {int64 n; } impl ImplicitConvert<int64> for S {}; impl S {fn implicitConvert() -> int64 {self.n=self.n+1;return self.n;}fn read() -> int64 {int64 x=0;x=self;return x;}};fn main() {S original;const S s=original;let __boom = s.read();}', 'readonly_indirect_alias': 'struct S {int64 n; } impl ExplicitConvert<int64> for S {}; impl S {fn explicitConvert() -> int64 {self.n=self.n+1;return self.n;}};struct W{S field; }; impl W {fn read() -> int64 {S &mut alias=&self.field;return (int64)alias;}};fn main() {W original;const W w=original;let __boom = w.read();}', 'object_local_address': 'struct S{int64 n;};fn main() {S s;Any o;o.set(s);}', 'readonly_explicit': 'struct S {int64 n; } impl ExplicitConvert<int64> for S {}; impl S {fn explicitConvert() -> int64 {self.n=self.n+1;return self.n;}};fn main() {S s;S &const r=&s;int64 x=(int64)r;}'}
        for name, code in cases.items():
            with self.subTest(case=name):
                path = self.work / (name + '.lep')
                path.write_text(code, encoding='utf-8')
                result = subprocess.run([str(COMPILER), 'check', str(path), 'json'], capture_output=True, text=True, encoding='utf-8', errors='replace', timeout=30)
                self.assertNotEqual(result.returncode, 0, (name, result.stdout, result.stderr))
                diagnostics = json.loads(result.stdout)['diagnostics']
                self.assertTrue(diagnostics)
                if name.startswith('readonly_'):
                    self.assertIn('修改方法', diagnostics[0]['message'])
                self.assertFalse(path.with_suffix('.quad').exists())
if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--lepus', type=Path, default=COMPILER)
    args, remaining = parser.parse_known_args()
    COMPILER = args.lepus.resolve()
    unittest.main(argv=[__file__, *remaining], verbosity=2)
