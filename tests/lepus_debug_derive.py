"""验证 Debug 派生的字段、载荷、UTF-8 转义、嵌套协议与拒绝规则。"""
import argparse
import os
from pathlib import Path
import subprocess

from compiler_path import compiler_path
from project_temp import tempfile


def main():
    """以真实编译器执行调试协议，明确拒绝没有契约的字段。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--lepus', type=Path, default=compiler_path())
    parser.add_argument('--case', action='append', default=[])
    args = parser.parse_args()
    cases = [
        ('struct', '''struct Data{int64 number;bool enabled; $std::macro::Debug<Data>(debug); }
fn main() {Data value;value.number=7;value.enabled=true;assert(value.debug()=="Data { number: 7, enabled: true }");}''', None),
        ('empty', 'struct Empty{ $std::macro::Debug<Empty>(debug); }fn main() {Empty value;assert(value.debug()=="Empty {}");}', None),
        ('static', '''struct Data{static int64 counter;int64 value; $std::macro::Debug<Data>(debug); }
fn main() {Data::counter=99;Data value;value.value=7;assert(value.debug()=="Data { value: 7 }");}''', None),
        ('unicode', '''struct Text{String value; $std::macro::Debug<Text>(debug); }
fn main() {Text value;value.value="中文😀\\n\\r\\t\\"\\\\";value.value.append(std::core::format("{}",cast<char>(1)));value.value.append(std::core::format("{}",cast<char>(127)));assert(value.debug()=="Text { value: \\"中文😀\\\\n\\\\r\\\\t\\\\\\"\\\\\\\\\\\\x01\\\\x7f\\" }");}''', None),
        ('scalars', '''struct Numbers{int8 a;int16 b;int32 c;int64 d;uint8 e;uint16 f;uint32 g;uint64 h;float32 i;float64 j;bool k;char l; $std::macro::Debug<Numbers>(debug); }
fn main() {Numbers value;value.a=(int8)-8;value.b=(int16)-16;value.c=(int32)-32;value.d=-64;value.e=(uint8)8;value.f=(uint16)16;value.g=(uint32)32;value.h=18446744073709551615u;value.i=(float32)1.5;value.j=2.5;value.k=true;value.l='Q';String text=value.debug();assert(text.contains("a: -8")&&text.contains("h: 18446744073709551615")&&text.contains("l: 'Q'"));}''', None),
        ('nested', '''struct Inner{int64 value; $std::macro::Debug<Inner>(debug); }
struct Outer{Inner item; $std::macro::Debug<Outer>(debug); }
fn main() {Outer value;value.item.value=7;assert(value.debug()=="Outer { item: Inner { value: 7 } }");}''', None),
        ('enum', '''enum Event{None,One(int64 value),Pair(int64 left,String right),Many(int8 a,int16 b,int32 c,int64 d); $std::macro::Debug<Event>(debug); };
fn main() {assert(Event::None.debug()=="Event::None");assert(Event::One(7).debug()=="Event::One(value: 7)");assert(Event::Pair(7,"中文").debug()=="Event::Pair(left: 7, right: \\"中文\\")");assert(Event::Many((int8)1,(int16)2,(int32)3,4).debug()=="Event::Many(a: 1, b: 2, c: 3, d: 4)");}''', None),
        ('generic', '''struct Box<T>{T value; $std::macro::Debug<Box<T>>(debug); }
fn main() {Box<int16> value;value.value=(int16)7;assert(value.debug().contains("Box<int16>"));assert(value.debug().contains("value: 7"));}''', None),
        ('manual', 'struct Inner { } impl Debug for Inner {}; impl Inner {fn debug() -> String {return "manual";}}\nstruct Outer{Inner value; $std::macro::Debug<Outer>(debug); }\nfn main() {Outer value;assert(value.debug()=="Outer { value: manual }");}', None),
        ('interface', '''struct Data{int64 value; $std::macro::Debug<Data>(debug); }
fn main() {Data value;value.value=7;Debug contract=value;assert(contract.debug()=="Data { value: 7 }");}''', None),
        ('nested_enum', '''enum State{None,Value(int64 number); $std::macro::Debug<State>(debug); };
struct Holder{State state; $std::macro::Debug<Holder>(debug); }
fn main() {Holder value;value.state=State::Value(7);assert(value.debug()=="Holder { state: State::Value(number: 7) }");}''', None),
        ('resource', 'int64 closed=0;\nstruct Resource {int64 id; } impl Closeable for Resource {} impl Debug for Resource {}; impl Resource {fn close() {if(self.id!=0){closed+=1;self.id=0;}}fn debug() -> String {return std::core::format("resource {}",self.id);}}\nstruct Holder{Resource resource; $std::macro::Debug<Holder>(debug); }\nfn inspect() {Holder value;value.resource.id=7;assert(value.debug()=="Holder { resource: resource 7 }");assert(value.resource.id==7&&closed==0);}\nfn main() {inspect();assert(closed==1);}', None),
        ('character_escape', '''struct Letter{char value; $std::macro::Debug<Letter>(debug); }
fn main() {Letter value;value.value='\\n';assert(value.debug()=="Letter { value: '\\\\n' }");value.value='\\'';assert(value.debug()=="Letter { value: '\\\\'' }");}''', None),
        ('inherited', 'trait Inspect:Debug{}\nstruct Inner { } impl Inspect for Inner {}; impl Inner {fn debug() -> String {return "inherited";}}\nstruct Holder{Inner value; $std::macro::Debug<Holder>(debug); }\nfn main() {Holder value;assert(value.debug()=="Holder { value: inherited }");}', None),
        ('string_shadow', 'struct String { } impl Debug for String {}; impl String {fn debug() -> std::core::String {return "custom";}}\nstruct Holder{String custom;std::core::String text; $std::macro::Debug<Holder>(debug); }\nfn main() {Holder value;value.text="中文";assert(value.debug()=="Holder { custom: custom, text: \\"中文\\" }");}', None),
        ('combined', 'struct Data  {String text; $std::macro::Equal<Data>(leftEqual); $std::macro::Hash<Data>(hash); $std::macro::Clone<Data>(clone);  $std::macro::Debug<Data>(debug); } impl Equal<bool, Data> for Data {} impl Hash<Data> for Data {} impl Clone<Data> for Data {}\nfn main() {Data value;value.text="中文";let copied=value.clone();assert(value==copied&&value.hash(value)==copied.hash(copied)&&value.debug()==copied.debug());}', None),
        ('module_name', '''module debug_shapes;
struct Data{int64 value; $std::macro::Debug<Data>(debug); }
fn main() {Data value;value.value=7;assert(value.debug()=="debug_shapes::Data { value: 7 }");}''', None),
        ('protocol_shadow', 'trait Debug{fn identifier() -> int64 ;}\nstruct Data{int64 value; $std::macro::Debug<Data>(debug); }\nfn main() {Data value;value.value=7;std::core::Debug contract=value;assert(contract.debug()=="Data { value: 7 }");}', None),
        ('conflict', 'struct Data{fn debug() -> String {return "manual";} $std::macro::Debug<Data>(debug); }fn main() {}', ['生成成员名称或签名冲突']),
        ('missing', 'struct Inner{int64 value;}\nstruct Outer{Inner value; $std::macro::Debug<Outer>(debug); }fn main() {}', ['接口引用 Debug &const', '需要实现该接口', 'Inner']),
        ('method_without_interface', 'struct Inner{ }; impl Inner {fn debug() -> String {return "unregistered";}}\nstruct Outer{Inner value; $std::macro::Debug<Outer>(debug); }fn main() {}', ['接口引用 Debug &const', '需要实现该接口', 'Inner']),
        ('array', 'struct Data{int64 values[2]; $std::macro::Debug<Data>(debug); }fn main() {}', ['Debug']),
        ('reference', 'struct Data{int64 &const value; $std::macro::Debug<Data>(debug); }fn main() {}', ['Debug']),
        ('container', 'struct Data{List<int64> values; $std::macro::Debug<Data>(debug); }fn main() {}', ['Debug']),
        ('function', 'struct Data{int64 fn(int64) callback; $std::macro::Debug<Data>(debug); }fn main() {}', ['Debug']),
    ]
    if args.case:
        cases = [case for case in cases if case[0] in args.case]
        assert len(cases) == len(set(args.case))
    env = dict(os.environ, LEPUS_LANG='zh')
    with tempfile.TemporaryDirectory(prefix='debug-derive-') as directory:
        work = Path(directory)
        for name, code, diagnostic in cases:
            source = work / (name + '.lep')
            if code.startswith('module '):
                declaration, code = code.split('\n', 1)
                code = declaration + '\nimport std::macro;\n' + code
            else:
                code = 'import std::macro;\n' + code
            source.write_text(code, encoding='utf-8')
            command = [str(args.lepus.resolve()), 'check' if diagnostic else 'run', str(source)]
            if not diagnostic:
                command += ['--quiet', '--out', str(work / name)]
            result = subprocess.run(command, cwd=work, env=env, capture_output=True, encoding='utf-8', timeout=180)
            if diagnostic:
                assert result.returncode != 0 and all(text in result.stdout + result.stderr for text in diagnostic), (name, result)
            else:
                assert (result.returncode, result.stdout, result.stderr) == (0, '', ''), (name, result)
            print(name + ' 通过', flush=True)
    print(f'Debug 派生通过：{len(cases)} 项')


if __name__ == '__main__':
    main()
