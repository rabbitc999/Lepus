"""核对显式宏参数类别、求值次数、语法隔离和引用行为。"""
import argparse
import os
from pathlib import Path
import subprocess

from compiler_path import compiler_path
from project_temp import tempfile

ROOT = Path(__file__).resolve().parents[1]


def main():
    """使用真实编译器运行正例，并核对类别错配和名称角色错误。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--lepus', type=Path, default=compiler_path())
    parser.add_argument('--raw', action='store_true')
    options = parser.parse_args()
    compiler = options.lepus.resolve()
    definitions = '''
let mut count : int64=0;
fn next() -> int64 {count+=1;return count;}
let mut trace : int64=0;
fn first() -> int64 {trace=trace*10+1;return 3;}
fn second() -> int64 {trace=trace*10+2;return 4;}
fn verify(bool condition) {if(!condition){let mut zero : int64=0;let failure=1/zero;}}
$macro VALUE(x:value) -> {
x+x
}
$macro EXPR(x:expr) -> {
x+x
}
$macro IGNORE_VALUE(x:value) -> {
0
}
$macro IGNORE_EXPR(x:expr) -> {
0
}
$macro COPY(x:value) -> {
{x+=1;yield x;}
}
$macro UPDATE(mut &x:value) -> {
x+=1;
}
$macro DECLARE(name:ident, value:value) -> {
let mut name : int64=value;
}
$macro ZERO(T:type) -> {
cast<T>(0)
}
$macro STATEMENT(body:stmt) -> {
body;
}
$macro BLOCK(body:block) -> {
body;
}
$replace INLINE(x:expr) x+x
$macro FORWARD(x:expr) -> {
$EXPR(x)
}
$macro FORWARD_VALUE(x:value) -> {
$EXPR(x)
}
$macro FORWARD_TO_VALUE(x:expr) -> {
$VALUE(x)
}
$macro TYPED<T:res,U:b>(a:value,b:value) -> {
{let mut left : T=cast<T>(a);let mut right : U=b;yield left+cast<T>(right);}
}
$macro MIXED(a:value,b:expr) -> {
a+b+b
}
$macro MIXED_REVERSE(a:expr,b:value) -> {
a+b
}
$macro SYNTAX_BUMP(x:expr) -> {
x+=1;
}
enum Choice {Value(int64 item), Empty}
$macro TAKE(T:type,item:value) -> {
match(item){T::Value(value)=>{value} T::Empty=>{0}}
}
'''
    valid = definitions + '''
fn main() {
    count=0;let mut once : int64=$VALUE(next());verify(once==2 && count==1);
    count=0;let mut twice : int64=$EXPR(next());verify(twice==3 && count==2);
    count=0;let mut unused : int64=$IGNORE_VALUE(next());verify(unused==0 && count==1);
    count=0;unused=$IGNORE_EXPR(next());verify(unused==0 && count==0);
    let mut original : int64=10;let mut copied : int64=$COPY(original);verify(original==10 && copied==11);
    $UPDATE(original);verify(original==11);
    $DECLARE(created,42);verify(created==42);
    let mut zero : int32=$ZERO(int32);verify(zero==0);
    $STATEMENT(original+=1;);verify(original==12);
    $BLOCK({original+=1;});verify(original==13);
    count=0;let mut inlineValue : int64=$INLINE(next());verify(inlineValue==3 && count==2);
    count=0;let mut forwarded : int64=$FORWARD(next());verify(forwarded==3 && count==2);
    count=0;forwarded=$FORWARD_VALUE(next());verify(forwarded==2 && count==1);
    count=0;forwarded=$FORWARD_TO_VALUE(next());verify(forwarded==2 && count==1);
    let mut typed : int32=$TYPED((int64)1,(int16)2);verify(typed==3);
    count=0;let mut mixed : int64=$MIXED(next(),next());verify(mixed==6 && count==3);
    trace=0;let mut ordered : int64=$MIXED_REVERSE(first(),second());verify(ordered==7 && trace==21);
    $SYNTAX_BUMP(original);verify(original==14);
    let mut payload : int64=$TAKE(Choice,Choice::Value(42));verify(payload==42);
}
'''
    cases = [('valid', valid, None)]
    if not options.raw:
        cases.append(('generic_interface_types', definitions + '\nstruct Holder<T>{T item;}\ntrait Read {fn get() -> int64 ;}\nstruct Reader { } impl Read for Reader {}; impl Reader {fn get() -> int64 {return 42;}}\n$macro CONSTRUCT(T:type) -> {\n{let mut result : T;yield result;}\n}\n$macro CONVERT(T:type,value:value) -> {\n{let mut result : T=value;yield result;}\n}\nfn main() {\n    let mut holder : Holder<int64>=$CONSTRUCT(Holder<int64>);holder.item=42;verify(holder.item==42);\n    let mut reader : Reader;let mut result : Read=$CONVERT(Read,reader);verify(result.get()==42);\n}\n', None))
        cases.append(('module_types', '''import left;
import right;
$macro CONSTRUCT(T:type) -> {
{let mut result : T;yield result;}
}
fn main() {
    let mut a : left::Holder<int64>=$CONSTRUCT(left::Holder<int64>);
    let mut b : right::Holder<int64>=$CONSTRUCT(right::Holder<int64>);
    a.item=11;b.item=22;assert(a.item==11 && b.item==22);
}
''', None))
    for name, call in [('ident', '$DECLARE(1+2,42);'), ('type', 'int64 value=$ZERO(1+2);'),
                       ('value', 'int64 value=$VALUE(int64);'), ('expr', 'int64 value=$EXPR(int64);'),
                       ('block', '$BLOCK(1+2);'), ('stmt', '$STATEMENT(int64);')]:
        cases.append((name, definitions + 'fn main() {' + call + '}', '形参类别不匹配'))
    cases += [
        ('unknown', '$macro BAD(x:mystery) -> {\nx\n}\nfn main() {}', '不支持的宏形参类别'),
        ('reference', '$macro BAD(&x:expr) -> {\nx\n}\nfn main() {}', '引用参数只能标注 value'),
        ('readonly', '$macro BAD(&x:value) -> {\nx+=1;\n}\nfn main() {let mut x : int64=0;$BAD(x);}', '只读'),
        ('name_value', '$macro BAD(x:value) -> {\nlet mut x : int64=1;\n}\nfn main() {$BAD(created);}', '标识符'),
        ('name_expr', '$macro BAD(x:expr) -> {\nlet mut x : int64=1;\n}\nfn main() {$BAD(created);}', '标识符'),
    ]
    with tempfile.TemporaryDirectory(prefix='macro-categories-') as folder:
        for module in ('left', 'right'):
            (Path(folder) / (module + '.lep')).write_text('module ' + module + ';\nstruct Holder<T>{T item;}\n', encoding='utf-8')
        for name, source, diagnostic in cases:
            path = Path(folder) / (name + '.lep')
            path.write_text(source, encoding='utf-8')
            result = subprocess.run([str(compiler), 'check' if diagnostic else 'run', str(path),
                                     *(['--raw'] if options.raw else []), '--out', str(Path(folder) / name)],
                                    cwd=ROOT, env=dict(os.environ, LEPUS_LANG='zh'), capture_output=True,
                                    encoding='utf-8', timeout=180)
            if diagnostic:
                assert result.returncode != 0 and diagnostic in result.stderr, (name, result)
            else:
                assert (result.returncode, result.stdout, result.stderr) == (0, '', ''), (name, result)
    print(f'宏显式参数类别通过：{len(cases)} 项，raw={options.raw}')


if __name__ == '__main__':
    main()
