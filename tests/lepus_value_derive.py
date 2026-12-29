"""验证标准相等、哈希和克隆成员宏的字段、载荷与拥有值语义。"""
import argparse
import os
from pathlib import Path
import subprocess
from compiler_path import compiler_path
from project_temp import tempfile

ROOT=Path(__file__).resolve().parents[1]


def main():
    """执行值语义与明确拒绝用例，不用原始内存比较充当协议实现。"""
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--lepus',type=Path,default=compiler_path())
    parser.add_argument('--case',action='append',default=[])
    args=parser.parse_args()
    leaf='struct Leaf  {int64 number;String text; $std::macro::Equal<Leaf>(leftEqual); $std::macro::Hash<Leaf>(hash); $std::macro::Clone<Leaf>(clone); } impl Equal<bool, Leaf> for Leaf {} impl Hash<Leaf> for Leaf {} impl Clone<Leaf> for Leaf {}\n'
    choice=leaf+'enum Choice  {None,Pair(Leaf item,String text),Triple(int8 a,int16 b,int32 c),Quad(int8 a,int16 b,int32 c,int64 d); $std::macro::Equal<Choice>(leftEqual); $std::macro::Hash<Choice>(hash); $std::macro::Clone<Choice>(clone); } impl Equal<bool, Choice> for Choice {} impl Hash<Choice> for Choice {} impl Clone<Choice> for Choice {};\n'
    cases=[
        ('scalars','struct Scalars  {bool active;char letter;int8 a;uint8 b;int16 c;uint16 d;int32 e;uint32 f;int64 g;uint64 h;float32 i;float64 j;String text; $std::macro::Equal<Scalars>(leftEqual); $std::macro::Hash<Scalars>(hash); $std::macro::Clone<Scalars>(clone); } impl Equal<bool, Scalars> for Scalars {} impl Hash<Scalars> for Scalars {} impl Clone<Scalars> for Scalars {}\nfn main() {Scalars a;a.active=true;a.letter=\'Z\';a.a=-128;a.b=255;a.c=-32768;a.d=65535;a.e=-2147483648;a.f=4294967295u;a.g=-9223372036854775808;a.h=18446744073709551615u;a.i=(float32)1.5;a.j=-2.25;a.text="值tail";Scalars b=a.clone();assert(a==b&&a.hash(a)==b.hash(b));Map<Scalars,int64> values;values.put(a,7);assert(values.has(b)!=0);b.text="changed";assert(!(a==b)&&values.has(b)==0&&a.text=="值tail");}',None),
        ('static_fields','struct Configuration{int64 id;}\nstruct Data  {static Configuration configuration;int64 value; $std::macro::Equal<Data>(leftEqual); $std::macro::Hash<Data>(hash); $std::macro::Clone<Data>(clone); } impl Equal<bool, Data> for Data {} impl Hash<Data> for Data {} impl Clone<Data> for Data {}\nfn main() {Data a;a.value=7;Data b=a.clone();assert(a==b&&a.hash(a)==b.hash(b));}',None),
        ('nested_owned',leaf+'struct Box<T>  {T value;String label; $std::macro::Equal<Box<T>>(leftEqual); $std::macro::Hash<Box<T>>(hash); $std::macro::Clone<Box<T>>(clone); } impl Equal<bool, Box<T>> for Box<T> {} impl Hash<Box<T>> for Box<T> {} impl Clone<Box<T>> for Box<T> {}\nfn main() {Box<Leaf> a;a.value.number=7;a.value.text="original";a.label="box";let b=a.clone();assert(a==b&&a.hash(a)==b.hash(b));b.value.text="copy";b.label="other";assert(a.value.text=="original"&&a.label=="box"&&!(a==b));}',None),
        ('enum_payloads',choice+'''fn main() {Leaf leaf;leaf.number=7;leaf.text="owned";Choice a=Choice::Pair(leaf,"pair");let b=a.clone();assert(a==b&&a.hash(a)==b.hash(b));Choice c=Choice::Triple(1,2,3);let d=c.clone();assert(c==d&&c.hash(c)==d.hash(d));Choice e=Choice::Quad(1,2,3,4);let f=e.clone();assert(e==f&&e.hash(e)==f.hash(f)&&!(c==e)&&!(a==Choice::None));}''',None),
        ('nested_enum',choice+'struct Box  {Choice choice; $std::macro::Equal<Box>(leftEqual); $std::macro::Hash<Box>(hash); $std::macro::Clone<Box>(clone); } impl Equal<bool, Box> for Box {} impl Hash<Box> for Box {} impl Clone<Box> for Box {}\nfn main() {Box a;a.choice=Choice::Quad(1,2,3,4);let b=a.clone();assert(a==b&&a.hash(a)==b.hash(b));}',None),
        ('enum_in_enum',choice+'enum Outer  {None,Value(Choice value); $std::macro::Equal<Outer>(leftEqual); $std::macro::Hash<Outer>(hash); $std::macro::Clone<Outer>(clone); } impl Equal<bool, Outer> for Outer {} impl Hash<Outer> for Outer {} impl Clone<Outer> for Outer {};\nfn main() {Outer a=Outer::Value(Choice::Triple(1,2,3));let b=a.clone();assert(a==b&&a.hash(a)==b.hash(b));}',None),
        ('float_zero','struct Value  {float32 small;float64 large; $std::macro::Equal<Value>(leftEqual); $std::macro::Hash<Value>(hash); $std::macro::Clone<Value>(clone); } impl Equal<bool, Value> for Value {} impl Hash<Value> for Value {} impl Clone<Value> for Value {}\nfn main() {Value positive;positive.small=(float32)0.0;positive.large=0.0;Value negative;negative.small=(float32)-0.0;negative.large=-0.0;assert(positive==negative&&positive.hash(positive)==negative.hash(negative));Map<Value,int64> values;values.put(positive,7);assert(values.has(negative)!=0);}',None),
        ('hash_uses_argument','struct Value  {int64 number; $std::macro::Equal<Value>(leftEqual); $std::macro::Hash<Value>(hash); } impl Equal<bool, Value> for Value {} impl Hash<Value> for Value {}\nfn main() {Value a;a.number=1;Value b;b.number=2;assert(a.hash(b)==b.hash(b));}',None),
        ('unicode_map','struct Label  {String text; $std::macro::Equal<Label>(leftEqual); $std::macro::Hash<Label>(hash); $std::macro::Clone<Label>(clone); } impl Equal<bool, Label> for Label {} impl Hash<Label> for Label {} impl Clone<Label> for Label {}\nfn main() {\nLabel a;a.text="中文😀suffix";let b=a.clone();Map<Label,int64> values;values.put(a,7);\nassert(a==b);\nassert(a.hash(a)==b.hash(b));\nassert(values.has(b)!=0);\nb.text="中文😀other";\nassert(!(a==b));\nassert(values.has(b)==0);\n}',None),
        ('manual_nested','int64 clones=0;\nstruct Key {int64 id;String label; } impl Equal<bool,Key> for Key {} impl Hash<Key> for Key {} impl Clone<Key> for Key {}; impl Key {\nfn leftEqual(Key other) -> bool {return self.id==other.id;}\nfn hash(Key value) -> uint64 {return (uint64)value.id;}\nfn clone() -> Key {clones+=1;Key result;result.id=self.id;result.label=self.label;return result;}}\nstruct Box  {Key key; $std::macro::Equal<Box>(leftEqual); $std::macro::Hash<Box>(hash); $std::macro::Clone<Box>(clone); } impl Equal<bool, Box> for Box {} impl Hash<Box> for Box {} impl Clone<Box> for Box {}\nfn main() {Box a;a.key.id=7;a.key.label="original";let b=a.clone();assert(clones==1);b.key.label="changed";assert(a==b&&a.hash(a)==b.hash(b)&&a.key.label=="original");Map<Box,int64> values;values.put(a,9);assert(values.has(b)!=0);}',None),
        ('resource_clone','int64 closed=0;\nstruct Resource {int64 id; } impl Closeable for Resource {} impl Clone<Resource> for Resource {}; impl Resource {\nfn close() {if(self.id!=0){closed+=1;self.id=0;}}\nfn clone() -> Resource {Resource result;result.id=self.id+1;return move result;}}\nstruct Box  {Resource resource; $std::macro::Clone<Box>(clone); } impl Clone<Box> for Box {}\nfn main() {{Box a;a.resource.id=1;let b=a.clone();assert(a.resource.id==1&&b.resource.id==2);}assert(closed==2);}',None),
        ('resource_enum_clone','int64 closed=0;\nstruct Resource {int64 id; } impl Closeable for Resource {} impl Clone<Resource> for Resource {}; impl Resource {\nfn close() {if(self.id!=0){closed+=1;self.id=0;}}\nfn clone() -> Resource {Resource result;result.id=self.id+1;return move result;}}\nenum Owned  {None,Value(Resource resource); $std::macro::Clone<Owned>(clone); } impl Clone<Owned> for Owned {};\nfn main() {{Resource source;source.id=1;Owned a=Owned::Value(move source);let b=a.clone();assert(closed==0);}assert(closed==2);}',None),
        ('missing_generic','struct Plain{int64 value;}struct Box<T>  {T value; $std::macro::Hash<Box<T>>(hash); } impl Hash<Box<T>> for Box<T> {}fn main() {Box<Plain> value;}',['hash']),
        ('missing_equal','struct Plain{int64 value;}struct Box  {Plain value; $std::macro::Equal<Box>(leftEqual); } impl Equal<bool, Box> for Box {}fn main() {}',['==']),
        ('missing_hash','struct Plain{int64 value;}struct Box  {Plain value; $std::macro::Hash<Box>(hash); } impl Hash<Box> for Box {}fn main() {}',['hash']),
        ('missing_clone','struct Plain{int64 value;}struct Box  {Plain value; $std::macro::Clone<Box>(clone); } impl Clone<Box> for Box {}fn main() {}',['clone']),
        ('noncopyable','struct Resource { } impl Closeable for Resource {}; impl Resource {fn close() {}}struct Box  {Resource value; $std::macro::Clone<Box>(clone); } impl Clone<Box> for Box {}fn main() {}',['clone']),
        ('array','struct Box{int64 values[2]; $std::macro::Hash<Box>(hash); }fn main() {}',['hash']),
        ('reference','struct Box  {int64 &const value; $std::macro::Hash<Box>(hash); } impl Hash<Box> for Box {}fn main() {}',['hash']),
        ('conflict','struct Box  {fn hash(Box value) -> uint64 {return 7u;} $std::macro::Hash<Box>(hash); } impl Hash<Box> for Box {}fn main() {}',['冲突']),
    ]
    if args.case:
        cases=[case for case in cases if case[0] in args.case]
        assert len(cases)==len(set(args.case))
    failures=[]
    with tempfile.TemporaryDirectory(prefix='value-derive-') as directory:
        work=Path(directory)
        for name,source,diagnostics in cases:
            path=work/(name+'.lep')
            path.write_text('import std::macro;\n' + source,encoding='utf-8')
            result=subprocess.run([str(args.lepus.resolve()),'check' if diagnostics else 'run',str(path),'--out',str(work/name)],cwd=ROOT,env=dict(os.environ,LEPUS_LANG='zh'),capture_output=True,text=True,encoding='utf-8',timeout=240)
            valid=result.returncode!=0 and all(text in result.stderr for text in diagnostics) if diagnostics else (result.returncode,result.stdout,result.stderr)==(0,'','')
            if not valid:failures.append((name,result.returncode,result.stdout,result.stderr))
            print(name,'通过' if valid else ('失败 '+repr(failures[-1])),flush=True)
    assert not failures,failures
    print(f'值语义派生通过：{len(cases)} 项')


if __name__=='__main__':main()
