"""验证宏模板和调用方片段的控制出口、函数边界及清理。"""
import argparse
import os
from pathlib import Path
import subprocess
from compiler_path import compiler_path
from project_temp import tempfile

ROOT=Path(__file__).resolve().parents[1]


def main():
    """实际执行有限循环，核对来源归属并拒绝越界控制片段。"""
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--lepus',type=Path,default=compiler_path())
    parser.add_argument('--case',action='append',default=[])
    options=parser.parse_args()
    loop='''$macro WRAP(body:block) -> stmt {
int64 local=0;
while(local<1){local+=1;body;}
}
'''
    cases=[
        ('caller_break',loop+'''fn main() {int64 value=0;loop{value+=1;$WRAP({break;});value+=100;break;}assert(value==1);}''',None),
        ('caller_continue',loop+'''fn main() {int64 turns=0;int64 after=0;while(turns<3){turns+=1;$WRAP({continue;});after+=1;}assert(turns==3&&after==0);}''',None),
        ('caller_return',loop+'''fn read() -> int64 {$WRAP({return 42;});return 0;}fn main() {assert(read()==42);}''',None),
        ('caller_yield',loop+'''fn main() {int64 value=loop{$WRAP({yield 42;});yield 0;};assert(value==42);}''',None),
        ('local_loop',loop+'''fn main() {int64 value=0;$WRAP({loop{value+=1;break;}value+=10;});assert(value==11);}''',None),
        ('template_break','''$macro STOP() -> stmt {
break;
}
fn main() {int64 value=0;loop{value+=1;$STOP();value+=100;}assert(value==1);}''',None),
        ('template_continue','''$macro NEXT() -> stmt {
continue;
}
fn main() {int64 value=0;int64 after=0;while(value<3){value+=1;$NEXT();after+=1;}assert(after==0);}''',None),
        ('template_return','''$macro DONE() -> stmt {
return 42;
}
fn read() -> int64 {$DONE();}fn main() {assert(read()==42);}''',None),
        ('expression_return','''$macro BAD() -> expr {
return 7;
1
}
fn read() -> int64 {int64 value=$BAD();return value;}fn main() {assert(read()==1);}''',['expr 宏模板']),
        ('expression_value','''$macro VALUE(x:value) -> expr {
int64 local=x+1;
local+1
}
fn main() {assert($VALUE(40)==42);}''',None),
        ('nested',loop+'''$macro OUT(body:block) -> stmt {
$WRAP(body);
}
fn main() {int64 value=0;loop{value+=1;$OUT({break;});value+=100;break;}assert(value==1);}''',None),
        ('closure_local_return','''$macro MAKE() -> expr {
fn(){return 42;}
}
fn main() {let f=$MAKE();assert(f()==42);}''',None),
        ('generic_closure_return','''$macro MAKE() -> expr {
fn<T>(T value){return value;}
}
fn main() {let f=$MAKE();assert(f(42)==42);}''',None),
        ('cross_function_return','''$macro MAKE(body:block) -> expr {
fn(){body;return 0;}
}
fn main() {let f=$MAKE({return 42;});f();}''',['函数边界']),
        ('argument_closure',loop+'''fn main() {int64 value=0;$WRAP({let f=fn(){return 42;};value=f();});assert(value==42);}''',None),
        ('expression_caller_yield','''$macro EXPR(body:block) -> expr {
int64 local=3;
body;
yield local;
}
fn main() {int64 value=loop{int64 ignored=$EXPR({yield 42;});yield 0;};assert(value==42);}''',None),
        ('template_yield_cleanup','''int64 cleaned=0;
fn cleanup() {cleaned+=1;}
$macro CHOOSE(first: value) -> expr {
    defer cleanup();
    if(first){yield 42;}
    yield 7;
}
fn main() {assert($CHOOSE(true)==42);$CHOOSE(false);assert(cleaned==2);}''',None),
        ('continue_cleanup',loop+'''int64 cleaned=0;fn cleanup() {cleaned+=1;}fn main() {int64 turns=0;while(turns<3){defer cleanup();turns+=1;$WRAP({continue;});}assert(cleaned==3);}''',None),
        ('break_cleanup',loop+'''int64 cleaned=0;fn cleanup() {cleaned+=1;}fn main() {loop{defer cleanup();$WRAP({break;});}assert(cleaned==1);}''',None),
        ('return_cleanup',loop+'''int64 cleaned=0;fn cleanup() {cleaned+=1;}fn read() -> int64 {defer cleanup();$WRAP({return 42;});return 0;}fn main() {assert(read()==42&&cleaned==1);}''',None),
        ('caller_named',loop+'''fn main() {int64 value=0;outer:loop{loop{value+=1;$WRAP({break outer;});value+=100;break;}value+=1000;break;}assert(value==1);}''',None),
        ('borrow_reachability','''$macro WRAP(body:block) -> stmt {
loop{body;break;};
}
fn main() {List<int64> values;loop{$WRAP({break;});List<int64> moved=__move(values);}values.push(7);assert(values[0]==7);}''',None),
    ]
    propagation='struct Failure { } impl Error for Failure {}; impl Failure {fn toString() -> String {return "failure";}}\nfn leaf(bool fail) -> Result<int64,Error> {if(fail){Failure error;return Result<int64,Error>::Fail(error);}return Result<int64,Error>::Ok(41);}\n'
    verify='fn main() {assert(outer(false).unwrap()==42);assert(outer(true).isErr());}'
    cases.extend([
        ('caller_propagation',loop+propagation+'fn outer(bool fail) -> Result<int64,Error> {$WRAP({let value=leaf(fail)?;return Result<int64,Error>::Ok(value+1);});return Result<int64,Error>::Ok(0);}'+verify,None),
        ('template_propagation',propagation+'''$macro GET(value:expr,out:ident) -> stmt {
let out=value?;
}
fn outer(bool fail) -> Result<int64,Error> {$GET(leaf(fail),value);return Result<int64,Error>::Ok(value+1);}
'''+verify,None),
        ('expression_propagation',propagation+'''$macro GET(value:expr) -> expr {
value?
}
fn outer(bool fail) -> Result<int64,Error> {let value=$GET(leaf(fail));return Result<int64,Error>::Ok(value+1);}
'''+verify,['expr 宏模板']),
        ('expression_caller_propagation',propagation+'''$macro ID(value:expr) -> expr {
value
}
fn outer(bool fail) -> Result<int64,Error> {let value=$ID(leaf(fail)?);return Result<int64,Error>::Ok(value+1);}
'''+verify,None),
        ('option_propagation',loop+'''fn leaf(bool none) -> Option<int64> {if(none){return Option<int64>::None;}return Option<int64>::Value(41);}
fn outer(bool none) -> Option<int64> {$WRAP({let value=leaf(none)?;return Option<int64>::Value(value+1);});return Option<int64>::None;}
fn main() {assert(outer(false).unwrap()==42);assert(outer(true).isNone());}''',None),
        ('generic_nested',loop+'''$macro OUT<T>(body:block) -> stmt {
$WRAP(body);
}
fn main() {int64 turns=0;int64 after=0;while(turns<3){turns+=1;$OUT<int64>({continue;});after+=1;}assert(after==0);}''',None),
    ])
    owned='int64 drops=0;\nstruct Item {int64 score; } impl Drop for Item {}; impl Item {fn drop() {drops+=1;}}\n$macro OWN(item:value,body:block) -> stmt {\nitem.score+=1;\nbody;\n}\n'
    cases.extend([
        ('owned_break',owned+'fn main() {Item item;item.score=7;loop{$OWN(item,{break;});}assert(item.score==7&&drops==1);}',None),
        ('owned_continue',owned+'fn main() {Item item;item.score=7;int64 turns=0;while(turns<3){turns+=1;$OWN(item,{continue;});}assert(item.score==7&&drops==3);}',None),
        ('owned_return',owned+'fn run() {Item item;item.score=7;$OWN(item,{return;});}fn main() {run();assert(drops==2);}',None),
        ('caller_named_while',loop+'fn main() {int64 value=0;outer:while(true){loop{value+=1;$WRAP({break outer;});value+=100;break;}value+=1000;break;}assert(value==1);}',None),
        ('expression_local_named','''$macro VALUE() -> expr {
local: loop{break local;}
42
}
fn main() {int64 value=0;loop{value=$VALUE();value+=1;break;}assert(value==43);}''',None),
        ('return_expression_boundary','''$macro DONE() -> stmt {
return 42;
}
fn read() -> int64 {return {$DONE();yield 0;};}fn main() {assert(read()==42);}''',['禁止嵌套 return']),
        ('return_expression_label','''$macro EXIT() -> stmt {
break local;
}
fn read() -> int64 {return {local: loop{$EXIT();}yield 0;};}fn main() {read();}''',['禁止按循环标签退出']),
        ('return_expression_local_function','''$macro FUNCTION() -> expr {
fn(){return 42;}
}
fn read() -> int64 {return {let f=$FUNCTION();yield f();};}fn main() {assert(read()==42);}''',None),
    ])
    cases.extend([
        ('return_expression_propagation',propagation+'''$macro GET(value:expr,out:ident) -> stmt {
let out=value?;
}
fn outer(bool fail) -> Result<int64,Error> {return {$GET(leaf(fail),value);yield Result<int64,Error>::Ok(value+1);};}
'''+verify,['return 表达式内部禁止使用']),
        ('return_cached_caller_propagation',propagation+'''$macro ID(value:value) -> expr {
value
}
fn outer(bool fail) -> Result<int64,Error> {return Result<int64,Error>::Ok($ID(leaf(fail)?)+1);}
'''+verify,None),
    ])
    if options.case:
        cases=[item for item in cases if item[0] in options.case]
        assert len(cases)==len(set(options.case)),options.case
    failures=[]
    with tempfile.TemporaryDirectory(prefix='macro-control-flow-') as directory:
        work=Path(directory)
        for name,source,diagnostic in cases:
            path=work/(name+'.lep')
            path.write_text(source,encoding='utf-8')
            result=subprocess.run([str(options.lepus.resolve()),'check' if diagnostic else 'run',str(path),'--out',str(work/name)],cwd=ROOT,env=dict(os.environ,LEPUS_LANG='zh'),capture_output=True,text=True,encoding='utf-8',timeout=180)
            valid=result.returncode!=0 and all(part in result.stderr for part in diagnostic) if diagnostic else (result.returncode,result.stdout,result.stderr)==(0,'','')
            if not valid: failures.append((name,result.returncode,result.stdout,result.stderr))
    assert not failures,failures
    print(f'宏控制流来源归属通过：{len(cases)} 项')


if __name__=='__main__':
    main()
