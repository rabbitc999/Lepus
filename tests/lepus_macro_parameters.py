"""卫生宏值参数单次求值、副本修改与显式引用绑定回归。"""
import argparse
import os
from pathlib import Path
import subprocess
import unittest
from compiler_path import compiler_path
from project_temp import tempfile

ROOT = Path(__file__).resolve().parents[1]
COMPILER = compiler_path()


class MacroParameterTests(unittest.TestCase):
    maxDiff = None
    def program(self, source, expected_error=None):
        with tempfile.TemporaryDirectory(prefix='macro-parameters-') as directory:
            path = Path(directory) / 'main.lep'
            path.write_text(source, encoding='utf-8')
            result = subprocess.run([str(COMPILER), 'run', str(path), 'out', str(Path(directory)/'program.exe')],
                cwd=ROOT, env=dict(os.environ, LEPUS_LANG='zh', LEPUS_NO_STDIN_INPUT='1'),
                capture_output=True, encoding='utf-8', errors='replace', timeout=240)
            if expected_error:
                self.assertNotEqual(result.returncode, 0, result.stdout+result.stderr)
                self.assertIn(expected_error, result.stderr)
            else:
                self.assertEqual((result.returncode,result.stdout,result.stderr),(0,'',''))

    def test_value_and_reference_parameters(self):
        self.program('''
$macro Twice(n) -> {
n+n
}
$macro Pair(a,b) -> {
a*100+b*10+a+b
}
$macro Bump(n) -> {
n=n+1;
}
$macro RefBump(mut &n) -> {
n=n+1;
}
$macro Read(&n) -> {
n+n
}
$macro Nested(n) -> {
$Twice($Twice(n))
}
$macro Ignore(n) -> {
42
}
let mut count : int64=0;
fn next() -> int64 {count=count+1;return count;}
fn main() {
    std::core::assert($Twice(next())==2 && count==1,"single evaluation",1);
    count=0;std::core::assert($Pair(next(),next())==123 && count==2,"argument order",1);
    count=0;std::core::assert($Nested(next())==4 && count==1,"nested evaluation",1);
    count=0;std::core::assert($Ignore(next())==42 && count==1,"unused argument",1);
    let mut x : int64=7;$Bump(x);std::core::assert(x==7,"value copy",1);
    $RefBump(x);std::core::assert(x==8,"mutable reference",1);
    std::core::assert($Read(x)==16,"readonly reference",1);x=9;assert(x==9);
}
''')

    def test_readonly_reference_rejects_mutation(self):
        self.program('''$macro Change(&n) -> {
n=n+1;
}
fn main() {let mut x : int64=1;$Change(x);}
''', '只读')

    def test_mutable_reference_rejects_const(self):
        self.program('''$macro Change(mut &n) -> {
n=n+1;
}
fn main() {const int64 x=1;$Change(x);}
''', '只读')

    def test_owned_parameter_is_independent(self):
        self.program('''$macro Edit(value) -> {
value.push("macro");
}
$macro RefEdit(mut &value) -> {
value.push("reference");
}
fn main() {let mut values : List<String>;values.push("caller");
$Edit(values);assert(values.len()==1);
$RefEdit(values);assert(values.len()==2 && values[1]=="reference");}
''')


if __name__ == '__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--lepus',type=Path,default=COMPILER)
    arguments,remaining=parser.parse_known_args()
    COMPILER=arguments.lepus.resolve()
    unittest.main(argv=[__file__,*remaining],verbosity=2)
