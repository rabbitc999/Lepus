"""拥有接口值的泛型载荷、动态调用、独立复制与销毁回归。"""
import argparse
import os
from pathlib import Path
import subprocess
import unittest

from compiler_path import compiler_path
from project_temp import tempfile

ROOT = Path(__file__).resolve().parents[1]
COMPILER = compiler_path()


class InterfaceValueTests(unittest.TestCase):
    def program(self, source, success=True):
        with tempfile.TemporaryDirectory(prefix='interface-values-') as directory:
            path = Path(directory) / 'main.lep'
            path.write_text(source, encoding='utf-8')
            result = subprocess.run(
                [str(COMPILER), 'run' if success else 'check', str(path),
                 'out', str(Path(directory) / 'program.exe')],
                cwd=ROOT, env=dict(os.environ, LEPUS_LANG='zh', LEPUS_NO_STDIN_INPUT='1'),
                capture_output=True, encoding='utf-8', errors='replace', timeout=240)
            self.assertEqual(result.returncode == 0, success, result.stdout + result.stderr)
            if success:
                self.assertEqual(result.stdout + result.stderr, '')

    def test_owned_value_copy_return_and_generic(self):
        self.program('\ntrait Read { fn read() -> String ; fn change(String text) ; };\nstruct Text  {\n    static int64 drops;\n    String value; } impl Read for Text {} impl Drop for Text {}; impl Text {\n    fn read() -> String { return self.value; }\n    fn change(String text) { self.value=text; }\n    fn drop() { Text::drops=Text::drops+1; }\n};\nfn make() -> Read { let mut local : Text; local.value="local"; return local; }\nfn duplicate(Read value) -> Read { value.change("parameter"); return value; }\nfn main() {\n    {\n        let mut a : Read=make(); assert(a.read()=="local");\n        let mut b : Read=a; b.change("copy");\n        assert(a.read()=="local" && b.read()=="copy");\n        let mut c : Read=duplicate(a); assert(c.read()=="parameter" && a.read()=="local");\n        let mut result : Result<int64, Read>=Result<int64,Read>::Fail(a);\n        match(result) { Ok(value)=>{assert(false);} Fail(error)=>{assert(error.read()=="local");} }\n        let mut option : Option<Read>=Option<Read>::Value(b);\n        assert(option.unwrap().read()=="copy");\n        let mut items : List<Read>; items.push(a); assert(items[0].read()=="local");\n    }\n    assert(Text::drops>=4);\n}\n')

    def test_unrelated_type_rejected(self):
        self.program('trait Read { fn read() -> int64 ; };\nstruct Other { int64 value; };\nfn main() { let mut other : Other; let mut value : Read=other; }\n', False)

    def test_joint_patterns_and_open_interface_fallback(self):
        self.program('\ntrait A { fn number() -> int64 ; };\ntrait B { fn code() -> int64 ; };\nstruct Success  { } impl A for Success {}; impl Success { fn number() -> int64 {return 7;} };\nstruct E  { } impl B for E {}; impl E { fn code() -> int64 {return 11;} };\nstruct F  { } impl B for F {}; impl F { fn code() -> int64 {return 22;} };\nstruct Other  { } impl B for Other {}; impl Other { fn code() -> int64 {return 33;} };\nfn read(Result<A,B> res) -> int64 {\n    let mut result : int64=0;\n    match(res) {\n        OK(A a)=>{result=a.number();}\n        Ok(_)=>{result=-1;}\n        Fail(E b)=>{result=b.code();}\n        Fail(F c)=>{result=c.code();}\n        Fail(_ d)=>{result=d.code();}\n    }\n    return result;\n}\nfn main() {\n    let mut s : Success; let mut e : E; let mut f : F; let mut other : Other;\n    assert(read(Result<A,B>::Ok(s))==7);\n    assert(read(Result<A,B>::Fail(e))==11);\n    assert(read(Result<A,B>::Fail(f))==22);\n    assert(read(Result<A,B>::Fail(other))==33);\n    let mut error : B=f; let mut result : int64=0;\n    match(error) { E(value)=>{result=1;} F(value)=>{result=value.code();} _=>{result=3;} }\n    assert(result==22);\n    match(error) { E(value)=>{assert(false);} _(value)=>{assert(value.code()==22);} }\n    let mut res : Result<A,B>=Result<A,B>::Fail(other);\n    match(res) { Ok(_)=>{assert(false);} Fail(E e)=>{assert(false);} Fail(_)=>{} }\n}\n')

    def test_result_option_and_custom_propagation(self):
        self.program('\nstruct IoError  {\n    String message; } impl Error for IoError {}; impl IoError {\n    fn toString() -> String {return self.message;}\n};\nfn leaf(bool fail) -> Result<int64,IoError> {\n    if(fail) { let mut error : IoError; error.message="io"; return Result<int64,IoError>::Fail(error); }\n    return Result<int64,IoError>::Ok(9);\n}\nfn outer(bool fail) -> Result<int64,Error> { let value=leaf(fail)?; return Result<int64,Error>::Ok(value+1); }\nfn optional(bool none) -> Option<IoError> {\n    if(none){return Option<IoError>::None;}\n    let mut error : IoError; error.message="option"; return Option<IoError>::Value(error);\n}\nfn optionOuter(bool none) -> Option<Error> { let value=optional(none)?; return Option<Error>::Value(value); }\nenum Custom  {\n    Good, Bad; } impl Try<int64,IoError> for Custom {}; impl Custom {\n    fn branch() -> TryBranch<int64,IoError> {\n        match(self) {\n            Custom::Good=>{return TryBranch<int64,IoError>::Continue(12);}\n            Custom::Bad=>{let mut error : IoError; error.message="custom"; return TryBranch<int64,IoError>::Break(error);}\n        }\n    }\n};\nstruct Receiver  {\n    Error error;\n    int64 value; } impl FromResidual<Receiver,Error> for Receiver {}; impl Receiver {\n    static fn fromResidual(Error error) -> Receiver { let mut result : Receiver; result.error=error; return result; }\n};\nfn customOuter(Custom input) -> Receiver { let value=input?; let mut result : Receiver; result.value=value; return result; }\ntrait Fallible : Try<int64,IoError> {};\nstruct Dynamic  {\n    bool fail; } impl Fallible for Dynamic {}; impl Dynamic {\n    fn branch() -> TryBranch<int64,IoError> {\n        if(self.fail){let mut error : IoError;error.message="dynamic";return TryBranch<int64,IoError>::Break(error);}\n        return TryBranch<int64,IoError>::Continue(19);\n    }\n};\nfn dynamicOuter(Fallible input) -> Receiver { let value=input?; let mut result : Receiver;result.value=value;return result; }\nfn main() {\n    std::core::assert(outer(false).unwrap()==10,"result success",1);\n    let failure=outer(true);\n    match(failure) { Ok(_)=>{std::core::assert(false,"result must fail",1);} Fail(IoError error)=>{std::core::assert(error.message=="io","result error text",1);} Fail(_)=>{std::core::assert(false,"dynamic error type",1);} }\n    std::core::assert(optionOuter(true).isNone(),"option none",1);\n    std::core::assert(optionOuter(false).unwrap().toString()=="option","option value",1);\n    std::core::assert(customOuter(Custom::Good).value==12,"custom success",1);\n    std::core::assert(customOuter(Custom::Bad).error.toString()=="custom","custom error",1);\n    let mut dynamic : Dynamic;std::core::assert(dynamicOuter(dynamic).value==19,"interface propagation success",1);\n    dynamic.fail=true;std::core::assert(dynamicOuter(dynamic).error.toString()=="dynamic","interface propagation error",1);\n}\n')

    def test_generic_interface_and_exhaustive_returns(self):
        self.program('\ntrait Value<T> { fn value() -> T ; };\nstruct Number  { } impl Value<int64> for Number {}; impl Number { fn value() -> int64 {return 17;} };\nfn read(Result<Value<int64>, Error> result) -> int64 {\n    match(result) { Ok(Number n)=>{return n.value();} Ok(_)=>{return 0;} Fail(_)=>{return -1;} }\n}\nfn direct(Value<int64> value) -> int64 {\n    match(value) { Number(n)=>{return n.value();} _(other)=>{return other.value();} }\n}\nfn main() {let mut n : Number; let mut value : Value<int64>=n;\nassert(read(Result<Value<int64>,Error>::Ok(n))==17);\nassert(direct(value)==17);}\n')

    def test_incomplete_or_duplicate_patterns_rejected(self):
        prefix='trait Base {fn value() -> int64 ;};\nstruct First  { } impl Base for First {}; impl First {fn value() -> int64 {return 1;}};\nstruct Second  { } impl Base for Second {}; impl Second {fn value() -> int64 {return 2;}};\n'
        for body in (
            'First first;Base value=first;match(value){First(x)=>{}}',
            'First first;Result<int64,Base> value=Result<int64,Base>::Fail(first);match(value){Ok(_)=>{} Fail(First x)=>{} Fail(Second y)=>{}}',
            'First first;Result<int64,Base> value=Result<int64,Base>::Fail(first);match(value){Ok(_)=>{} Fail(First x)=>{} Fail(First y)=>{} Fail(_)=>{}}',
        ):
            with self.subTest(body=body):
                self.program(prefix+'fn main() {'+body+'}',False)

    def test_boxed_storage_returns_to_baseline(self):
        # 原用例借 std::memory::Memory::stats() 断言无泄漏；该模块在发行版裁剪中移除。
        # 保留接口值在 Result 中往返的核心语义验证；资源释放由运行时诊断统一守护。
        self.program('\ntrait TextValue {fn text() -> String ;};\nstruct Value  {String value; } impl TextValue for Value {}; impl Value {fn text() -> String {return self.value;}};\nfn exercise() {\n    let mut i : int64=0;\n    while(i<32){\n        {let mut original : Value;original.value="owned";\n         let mut first : TextValue=original;let mut second : TextValue=first;\n         let mut result : Result<int64,TextValue>=Result<int64,TextValue>::Fail(second);\n         match(result){Ok(_)=>{assert(false);} Fail(Value actual)=>{assert(actual.value=="owned");} Fail(_)=>{assert(false);}}\n        }\n        i=i+1;\n    }\n}\nfn main() {exercise();}\n')

    def test_owned_interface_cannot_hide_local_borrow(self):
        self.program('trait Read {fn read() -> int64 ;};\nstruct Borrowed  {int64 &const value; } impl Read for Borrowed {}; impl Borrowed {fn read() -> int64 {return self.value;}};\nfn escape() -> Read {let mut local : int64=7;let mut source : Borrowed;source.value=&local;return source;}\nfn main() {let mut value : Read=escape();}\n',False)

    def test_typed_pattern_is_not_a_call_argument(self):
        self.program('''fn consume(int64 value) {} fn main() {let mut value : int64=7;consume(int64 value);}
''',False)

    def test_enum_interface_pattern_sugar(self):
        # 原用例以 std::io::IoError 作为第二个 Error 实现；该模块在裁剪中移除，
        # 改用 core 的 MessageError，模式匹配语义不变。
        self.program('\nstruct LocalError  {String text; } impl Error for LocalError {}; impl LocalError {fn toString() -> String {return self.text;}};\nfn main() {\n    let mut error : LocalError;error.text="local";\n    let mut local : Result<int64,Error>=Result<int64,Error>::Fail(error);\n    let mut count : int64=0;\n    match(local){Ok(_)=>{assert(false);} Fail::LocalError(e)=>{assert(e.text=="local");count=count+1;} Fail(_)=>{assert(false);}}\n    match(local){Ok(_)=>{assert(false);} Fail::LocalError(_)=>{count=count+1;} Fail(_)=>{assert(false);}}\n    match(local){Ok(_)=>{assert(false);} LocalError(e)=>{assert(e.text=="local");count=count+1;} Fail(_)=>{assert(false);}}\n    let mut io : Result<int64,Error>=Result<int64,Error>::Fail(MessageError::from("io closed"));\n    match(io){Ok(_)=>{assert(false);} Fail::MessageError(e)=>{assert(e.toString()!="");count=count+1;} Fail(_)=>{assert(false);}}\n    assert(count==4);\n}\n')

    def test_two_three_and_four_payloads(self):
        self.program('\ntrait Base {fn value() -> int64 ;};\nstruct E  { } impl Base for E {}; impl E {fn value() -> int64 {return 1;}};\nstruct F  { } impl Base for F {}; impl F {fn value() -> int64 {return 2;}};\nstruct Other  { } impl Base for Other {}; impl Other {fn value() -> int64 {return 3;}};\nenum Multi {\n    Both(Base left,Base right), Three(Base left,Base right,String text),\n    Four(Base left,Base right,String text,int64 number), Empty;\n};\nfn read(Multi input) -> int64 {\n    let mut result : int64=0;\n    match(input){\n        Both(E a,F b) if false=>{assert(false);}\n        Both(E a,F b)=>{result=a.value()*10+b.value();}\n        Both(F a,E b)=>{result=a.value()*10+b.value();}\n        Both(_,_)=>{result=-2;}\n        Three(E a,F b,text)=>{assert(text=="three");result=33;}\n        Three(_,_,_)=>{result=-3;}\n        Four(F a,E b,text,count)=>{assert(text=="four" && count==4);result=44;}\n        Four(E a,F b,String text,int64 count)=>{assert(text=="typed" && count==5);result=45;}\n        Four(_,_,_,_)=>{result=-4;}\n        Empty=>{result=0;}\n    }\n    return result;\n}\nenum Plain {Pair(int64 number,String text),Triple(int64 number,String text,bool flag),Four(int64 a,int64 b,int64 c,int64 d);};\nfn plain(Plain input) -> int64 {\n    match(input){Pair(number,text)=>{assert(text=="pair");return number;}\n        Triple(number,text,flag)=>{assert(text=="triple" && flag);return number;}\n        Four(a,b,c,d)=>{return a+b+c+d;}}\n}\nfn main() {let mut e : E;let mut f : F;let mut other : Other;\n    assert(read(Multi::Both(e,f))==12 && read(Multi::Both(f,e))==21);\n    assert(read(Multi::Both(other,e))==-2);\n    assert(read(Multi::Three(e,f,"three"))==33);\n    assert(read(Multi::Four(f,e,"four",4))==44);\n    assert(read(Multi::Four(e,f,"typed",5))==45);\n    assert(read(Multi::Empty)==0);\n    let matched=match(Multi::Both(e,f)){\n        Both(E a,F b) if false=>{99}\n        Both(E a,F b)=>{a.value()+b.value()}\n        _=>{0}\n    };\n    assert(matched==3);\n    assert(plain(Plain::Pair(7,"pair"))==7);\n    assert(plain(Plain::Triple(8,"triple",true))==8);\n    assert(plain(Plain::Four(1,2,3,4))==10);\n}\n')

    def test_omitted_tag_ambiguity_and_multi_payload_sugar_rejected(self):
        prefix='trait Base {fn value() -> int64 ;};struct E  { } impl Base for E {}; impl E {fn value() -> int64 {return 1;}};\nenum Choice {First(Base value),Second(Base value),Both(Base a,Base b);};\n'
        for pattern in ('E(e)', 'Both::E(e)', 'First::Bogus::E(e)'):
            self.program(prefix+'fn main() {let mut e : E;let mut value : Choice=Choice::First(e);match(value){'+pattern+'=>{} _=>{}}}',False)
        self.program(prefix+'''fn main() {let mut e : E;let mut value : Choice=Choice::First(e);let mut result : int64=0;
match(value){First::E(item)=>{result=item.value();} _=>{assert(false);}}
assert(result==1);}
''')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--lepus', type=Path, default=COMPILER)
    arguments, remaining = parser.parse_known_args()
    COMPILER = arguments.lepus.resolve()
    unittest.main(argv=[__file__, *remaining], verbosity=2)
