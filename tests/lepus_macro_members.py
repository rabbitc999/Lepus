"""验证类型成员宏的接收者、卫生名称、泛型与冲突边界。"""
import argparse
import os
from pathlib import Path
import subprocess
from compiler_path import compiler_path
from project_temp import tempfile

ROOT = Path(__file__).resolve().parents[1]


def main():
    """以原生运行与类型拒绝验证成员生成，保留可单独复验的案例名。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--lepus', type=Path, default=compiler_path())
    parser.add_argument('--case', action='append', default=[])
    options = parser.parse_args()
    getter = '''$macro GET(name:ident, field:ident) -> member {
fn name() -> int64 {return self.field;}
}
'''
    cases = [
        ('getter', getter + 'struct Cell{int64 value;$GET(read,value);}fn main() {Cell c;c.value=7;assert(c.read()==7);}', None),
        ('private', '''$macro METHODS(name:ident) -> member {
fn helper() -> int64 {return 42;}
fn name() -> int64 {return self.helper();}
}
struct Cell{$METHODS(first);$METHODS(second); }; impl Cell {fn helper() -> int64 {return 7;}}
fn main() {Cell c;assert(c.first()==42&&c.second()==42&&c.helper()==7);}
''', None),
        ('field', '''$macro CELL(field:ident, get:ident) -> member {
int64 field;
fn get() -> int64 {return self.field;}
}
struct Cell{$CELL(value,read);}fn main() {Cell c;c.value=3;assert(c.read()==3);}
''', None),
        ('generic', '''$macro VALUE<T>(get:ident) -> member {
fn get() -> T {return self.value;}
}
struct Cell<T>{T value;$VALUE<T>(read);}
fn main() {Cell<int64> c;c.value=7;assert(c.read()==7);Cell<String> s;s.value="hello";assert(s.read()=="hello");}
''', None),
        ('nested', getter + '''$macro OUT(name:ident, field:ident) -> member {
$GET(name,field);
}
struct Cell{int64 value;$OUT(read,value);}fn main() {Cell c;c.value=9;assert(c.read()==9);}
''', None),
        ('interface', '$macro API(name:ident) -> member {\nfn name() -> int64 ;\n}\ntrait Read{$API(read);}struct Cell { } impl Read for Cell {}; impl Cell {fn read() -> int64 {return 7;}}\nfn main() {Cell c;Read r=c;assert(r.read()==7);}\n', None),
        ('interface_default', '$macro API(name:ident) -> member {\nfn name() -> int64 {return 7;}\n}\ntrait Read{$API(read);}struct Cell {} impl Read for Cell {}\nfn main() {Cell c;Read r=c;assert(r.read()==7);}\n', None),
        ('conflict', getter + 'struct Cell{int64 value;$GET(read,value); }; impl Cell {fn read() -> int64 {return 0;}}fn main() {}', ['冲突']),
        ('field_conflict', '''$macro FIELD(name:ident) -> member {
int64 name;
}
struct Cell{int64 value;$FIELD(value);}fn main() {}
''', ['冲突']),
        ('interface_field', '$macro FIELD(name:ident) -> member {\nint64 name;\n}\ntrait Cell{$FIELD(value);}fn main() {}\n', ['接口不能']),
        ('cycle', '''$macro CYCLE() -> member {
$CYCLE();
}
struct Cell{$CYCLE();}fn main() {}
''', ['循环依赖']),
        ('wrong_result', '''$macro EXPR() -> expr {
7
}
struct Cell{$EXPR();}fn main() {}
''', ['member']),
        ('runtime_parameter', '''$macro BAD(n:value) -> member {
int64 value;
}
struct Cell{$BAD(1);}fn main() {}
''', ['语法类别']),
        ('prototype', '''$macro API(name:ident) -> member {
fn name() -> int64 ;
}
struct Cell{$API(read);}fn main() {}
''', ['方法体']),
    ]
    cases.extend([
        ('private_static', '''$macro COUNT<T>(name:ident) -> member {
static int64 counter;
fn name() -> int64 {T::counter+=1;return T::counter;}
}
struct Cell{$COUNT<Cell>(first);$COUNT<Cell>(second);}
fn main() {Cell c;assert(c.first()==1&&c.first()==2&&c.second()==1);}
''', None),
        ('owning_field_borrow', '''$macro OWN(field:ident, set:ident, read:ident) -> member {
String field;
fn set(String value) {self.field=value;}
fn read() -> String &const {return &self.field;}
}
struct Cell{$OWN(text,set,read);}
fn main() {Cell c;c.set("hello");String &const text=c.read();assert(text=="hello");}
''', None),
        ('deferred_generic', '''$macro VALUE<T>(name:ident) -> member {
fn name() -> T {return self.value;}
}
struct Cell<T>{T value;$VALUE<T>(read);}
fn make<T>(T value) -> Cell<T> {Cell<T> result;result.value=value;return result;}
fn main() {let c=make(7);assert(c.read()==7);let s=make("text");assert(s.read()=="text");}
''', None),
        ('inherited_generic_interface', '$macro API<T>(name:ident) -> member {\nfn name() -> T ;\n}\ntrait Base<T>{$API<T>(read);}trait Read:Base<int64>{}\nstruct Cell { } impl Read for Cell {}; impl Cell {fn read() -> int64 {return 7;}}\nfn main() {Cell c;Read r=c;assert(r.read()==7);}\n', None),
        ('constructor', '''$macro CTOR(name:ident) -> member {
name(int64 value){self.value=value;}
}
struct Cell{int64 value;$CTOR(Cell);}fn main() {Cell c=new Cell(7);assert(c.value==7);}
''', None),
        ('member_outside', getter + 'fn main() {$GET(read,value);}', ['成员宏只能']),
        ('imported', 'import member_tools;\nstruct Cell{$member_tools::METHOD(read);}fn helper() -> int64 {return 99;}fn main() {Cell c;assert(c.read()==7);}', None),
        ('generic_missing', '''$macro VALUE<T>(name:ident) -> member {
fn name() -> T {return self.value;}
}
struct Cell{int64 value;$VALUE(read);}fn main() {}
''', ['无法推导']),
        ('reserved_name', getter + 'struct Cell{int64 value;$GET(__lepus_bad,value);}fn main() {}', ['__lepus_']),
        ('factory', '''$macro FACTORY<T>(name:ident) -> member {
static fn name(int64 value) -> T {self.value=value;return self;}
}
struct Cell{int64 value;$FACTORY<Cell>(create);}
fn main() {Cell c=Cell::create(7);assert(c.value==7);}
''', None),
        ('static_receiver_rejected', '''$macro BAD(name:ident) -> member {
static fn name() {self.value=7;}
}
struct Cell{int64 value;$BAD(reset);}fn main() {Cell::reset();}
''', ['只能用在 struct']),
        ('field_methods', '''$macro TOTAL<T>(name:ident) -> member {
fn name() -> int64 {int64 total=0;
$for (field in $fields<T>()) {
total+=$member(self,field);
}
return total;}
}
struct Cell{int64 a;int64 b;$TOTAL<Cell>(total);}
fn main() {Cell c;c.a=3;c.b=4;assert(c.total()==7);}
''', None),
        ('field_cycle', '''$macro BAD<T>(name:ident) -> member {
$if ($fields<T>().count==0) {
int64 name;
}
}
struct Cell{$BAD<Cell>(value);}fn main() {}
''', ['循环依赖']),
        ('conditional', '''$macro METHODS(name:ident) -> member {
$if (true) {
fn name() -> int64 {return 7;}
} $else {
Unknown invalid;
}
}
struct Cell{$METHODS(read);}fn main() {Cell c;assert(c.read()==7);}
''', None),
        ('associated', '''$macro ITEM(name:ident, get:ident) -> member {
type name=int64;
fn get() -> name {return 7;}
}
struct Cell{$ITEM(Item,read);}fn main() {Cell c;assert(c.read()==7);}
''', None),
        ('overload', '''$macro METHODS(name:ident) -> member {
fn name(int64 value) -> int64 {return value;}
fn name(bool value) -> int64 {if(value){return 7;}return 0;}
}
struct Cell{$METHODS(read);}fn main() {Cell c;assert(c.read(3)==3&&c.read(true)==7);}
''', None),
    ])
    if options.case:
        cases = [case for case in cases if case[0] in options.case]
    failures = []
    with tempfile.TemporaryDirectory(prefix='macro-members-') as directory:
        work = Path(directory)
        (work / 'member_tools.lep').write_text('module member_tools;\nfn helper() -> int64 {return 7;}\n$macro METHOD(name:ident) -> member {\nfn name() -> int64 {return helper();}\n}\n', encoding='utf-8')
        for name, source, diagnostics in cases:
            path = work / f'{name}.lep'
            path.write_text(source, encoding='utf-8')
            result = subprocess.run([str(options.lepus.resolve()), 'check' if diagnostics else 'run', str(path), '--out', str(work / name)], cwd=ROOT, env=dict(os.environ, LEPUS_LANG='zh'), capture_output=True, text=True, encoding='utf-8', timeout=240)
            valid = result.returncode != 0 and result.stdout == '' and all(text in result.stderr for text in diagnostics) if diagnostics else (result.returncode, result.stdout, result.stderr) == (0, '', '')
            if not valid:
                failures.append((name, result.returncode, result.stdout, result.stderr))
    assert not failures, failures
    print(f'成员宏通过：{len(cases)} 项')


if __name__ == '__main__':
    main()
