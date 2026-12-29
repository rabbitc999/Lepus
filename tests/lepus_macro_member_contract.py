"""验证方法接收者、直接语法效果及关联类型的编译期快照。"""
import argparse
import os
from pathlib import Path
import subprocess
from compiler_path import compiler_path
from project_temp import tempfile

ROOT = Path(__file__).resolve().parents[1]


def main():
    """执行真实源码，分别检查具体绑定、未绑定要求和非法描述符操作。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--lepus', type=Path, default=compiler_path())
    parser.add_argument('--case', action='append', default=[])
    args = parser.parse_args()
    declarations = 'trait Source {type Item; fn get() -> Item ;}\ntrait Derived:Source {fn count() -> int64 ;}\nstruct Cell { } impl Derived for Cell {}; impl Cell {type Item=int64;fn get() -> int64 {return 7;}fn count() -> int64 {return 1;}}\nstruct Box<T>{T value; }; impl Box<T> {fn read() -> T {return self.value;}static fn create(T v) -> Box<T> {self.value=v;return self;}}\n'
    cases = [
        ('receiver', declarations+'''fn main() {
assert(($methods<Cell>())[0].hasReceiver);
assert(($methods<Cell>())[0].receiverType.name=="Cell");
assert(($methods<Box<int16>>())[0].receiverType.name=="Box<int16>");
assert(!($methods<Box<int16>>())[1].hasReceiver);
}''',None),
        ('static_receiver', declarations+'fn main() {($methods<Box<int16>>())[1].receiverType.name;}', ['没有接收者']),
        ('binding', declarations+'''fn main() {
assert(($interfaces<Cell>())[0].associatedTypes.count==1);
assert(($interfaces<Cell>())[0].associatedTypes[0].name=="Item");
assert(($interfaces<Cell>())[0].associatedTypes[0].hasDefinition);
assert(($interfaces<Cell>())[0].associatedTypes[0].type.name=="int64");
assert(($interfaces<Cell>())[0].associatedTypes[0].declaringType=="program::Source");
assert(($methods<Cell>())[0].receiverType.associatedTypes.count==1);
assert(($methods<Cell>())[0].receiverType.associatedTypes[0].type.name=="int64");
}''',None),
        ('unbound', declarations+'''struct Uses{Source value;}
fn main() {assert(($fields<Uses>())[0].type.associatedTypes.count==1);assert(!($fields<Uses>())[0].type.associatedTypes[0].hasDefinition);}''',None),
        ('unbound_type', declarations+'''struct Uses{Source value;}
fn main() {($fields<Uses>())[0].type.associatedTypes[0].type.name;}''',['尚未绑定']),
        ('bounds', declarations+'fn main() {($interfaces<Cell>())[0].associatedTypes[1].name;}', ['关联类型索引越界']),
        ('loop', declarations+'''$macro COUNT<T>() -> expr {
int64 total=0;
$for (contract in $interfaces<T>()) {
$for (associated in contract.associatedTypes) {
$if (associated.hasDefinition) {
total+=1;
}
}
}
total
}
fn main() {assert($COUNT<Cell>()==2);}''',None),
        ('effects', '''struct Ops{ }; impl Ops {
fn read() -> int64 {return 1;}
fn touch(int64 &mut value) {*value+=1;}
fn address(int64 &mut value) -> int64 &mut {return value;}
fn unsafeRead() -> int64 {unsafe {return 1;}}
}
fn main() {
assert(!($methods<Ops>())[0].hasMutableParameters);
assert(!($methods<Ops>())[0].returnsMutableReference);
assert(!($methods<Ops>())[0].usesUnsafe);
assert(($methods<Ops>())[1].hasMutableParameters);
assert(($methods<Ops>())[2].returnsMutableReference);
assert(($methods<Ops>())[3].usesUnsafe);
}''',None),
        ('propagation', '''struct Ops{ }; impl Ops {
fn read(Result<int64,Error> result) -> Result<int64,Error> {let v=result?;return Result<int64,Error>::Ok(v);}
fn nested() -> Result<int64,Error> {let f=fn(Result<int64,Error> r){let v=r?;return Result<int64,Error>::Ok(v);};return f(Result<int64,Error>::Ok(7));}
}
fn main() {assert(($methods<Ops>())[0].hasPropagation);assert(!($methods<Ops>())[1].hasPropagation);}''',None),
        ('generic_binding', 'trait Read{type Item;fn get() -> Item ;}\nstruct Holder<T> {type Item=T;T value;fn get() -> T {return self.value;}} impl Read for Holder<T> {}\nfn main() {assert(($interfaces<Holder<int16>>())[0].associatedTypes[0].type.name=="int16");assert(($interfaces<Holder<String>>())[0].associatedTypes[0].type.name=="std::core::String");}',None),
        ('early_identity', 'trait Source{type Item;fn get() -> Item ;}\n$macro SNAP<T>(name:ident) -> member {\n$compile_assert(($interfaces<T>())[0].associatedTypes[0].type.name=="int64");\nfn name() -> uint64 {return ($interfaces<T>())[0].id;}\n}\nstruct Cell {type Item=int64;fn get() -> int64 {return 7;}$SNAP<Cell>(snapshot);} impl Source for Cell {}\nfn main() {Cell value;assert(value.snapshot()==($interfaces<Cell>())[0].id);}',None),
        ('inherited_receiver', 'trait Base{fn read() -> int64 {return 7;}}\nstruct Cell {} impl Base for Cell {}\nfn main() {assert(($methods<Cell>())[0].isInherited);assert(($methods<Cell>())[0].declaringType=="program::Base");assert(($methods<Cell>())[0].receiverType.name=="Cell");}',None),
        ('early_method_identity', 'trait Source{type Item;fn get() -> Item ;}\n$macro SNAP<T>(name:ident) -> member {\nfn name() -> uint64 {return ($methods<T>())[0].id;}\n}\nstruct Cell {type Item=int64;fn get() -> int64 {return 7;}$SNAP<Cell>(snapshot);} impl Source for Cell {}\nfn main() {Cell value;assert(value.snapshot()==($methods<Cell>())[0].id);}',None),
    ]
    if args.case:
        cases=[case for case in cases if case[0] in args.case]
        assert len(cases)==len(set(args.case))
    failures=[]
    with tempfile.TemporaryDirectory(prefix='macro-member-contract-') as directory:
        work=Path(directory)
        for name,source,diagnostics in cases:
            path=work/(name+'.lep')
            path.write_text(source,encoding='utf-8')
            result=subprocess.run([str(args.lepus.resolve()),'check' if diagnostics else 'run',str(path),'--out',str(work/name)],cwd=ROOT,env=dict(os.environ,LEPUS_LANG='zh'),capture_output=True,text=True,encoding='utf-8',timeout=240)
            valid=result.returncode!=0 and all(text in result.stderr for text in diagnostics) if diagnostics else (result.returncode,result.stdout,result.stderr)==(0,'','')
            if not valid:failures.append((name,result.returncode,result.stdout,result.stderr))
    assert not failures,failures
    print(f'方法与关联类型元数据通过：{len(cases)} 项')


if __name__=='__main__':
    main()
