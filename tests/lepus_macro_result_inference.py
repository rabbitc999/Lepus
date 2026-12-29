"""验证显式 res 结果来源与实参来源混合推导，推导不执行实参。"""
from pathlib import Path
import argparse
import os
import subprocess
from compiler_path import compiler_path
from project_temp import tempfile

ROOT = Path(__file__).resolve().parents[1]
DEFINITION = '''
$macro Example<T:res, U:b>(a, b) -> {
{
    T left = cast<T>(a);
    U right = b;
    yield left + cast<T>(right);
}
}
'''


def main():
    """运行期核对实际求值次数，并检查缺少结果上下文及错误来源的诊断。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--lepus', type=Path, default=compiler_path())
    compiler = parser.parse_args().lepus.resolve()
    valid = DEFINITION + '\nint64 calls = 0;\nfn nextA() -> int64 {calls=calls*10+1;return 3;}\nfn nextB() -> int16 {calls=calls*10+2;return (int16)4;}\nfn returned() -> int32 {return $Example((int64)5,(int16)6);}\nfn consume(int32 value) -> int32 {return value;}\ntrait Value { fn get() -> int64 ; }\nstruct Box { } impl Value for Box {}; impl Box { fn get() -> int64 {return 42;} }\n$macro Wrap<T:res, U:b>(a,b) -> {\n{\n    T result=b;\n    yield result;\n}\n}\nfn genericReturn<T>(int64 a,int16 b) -> T {return $Example(a,b);}\n$replace Inline<T:res, U:b>(a,b) cast<T>(a)+cast<T>(b)\n$macro Forward<T:res, U:b>(a,b) -> {\n    $Example<T,U>(a,b)\n}\n$macro Nested(a,b) -> {\n    $Example(a,b)\n}\nfn main() {\n    int32 initialized=$Example(nextA(),nextB());\n    assert(initialized==7 && calls==12);\n    int32 assigned=0;assigned=$Example((int64)7,(int16)8);\n    assert(assigned==15 && returned()==11);\n    assert(consume($Example((int64)9,(int16)10))==19);\n    int32 nested=$Forward((int64)11,(int16)12);assert(nested==23);\n    int32 nestedExpected=$Nested((int64)11,(int16)12);assert(nestedExpected==23);\n    let explicitValue=$Example<int32,int16>((int64)13,(int16)14);\n    assert(explicitValue==27);\n    float64 real=$Example(1.25,2.5);assert(real==3.75);\n    float64 explicitWins=$Example<int32,float64>(1.75,2.5);assert(explicitWins==3.0);\n    int32 inlineResult=$Inline((int64)3,(int16)4);assert(inlineResult==7);\n    assert(genericReturn<int32>(3,(int16)4)==7);\n    Box box;Value owned=$Wrap(0,box);assert(owned.get()==42);\n}\n'
    rejected = [
        (DEFINITION + 'fn main() {let value=$Example(1,2);}', '缺少静态类型约束'),
        (DEFINITION + 'fn main() {int32 value=$Example<int32>(1,2);}', '类型实参数量'),
        ('$macro Bad<T:missing>(a) -> {\ncast<T>(a)\n}\nfn main() {int64 x=$Bad(1);}', '推导来源不是形参'),
        ('trait Expected { fn get() -> int64 ; }\nstruct Unrelated { int64 value; }\n$macro Wrap<T:res,U:b>(a,b) -> {\n{ T result=b; yield result; }\n}\nfn main() {Unrelated source;Expected result=$Wrap(0,source);}\n', '类型未实现目标接口'),
    ]
    with tempfile.TemporaryDirectory(prefix='macro-result-inference-') as directory:
        work = Path(directory)
        for index, (text, diagnostic) in enumerate([(valid, None), *rejected]):
            source = work / f'case{index}.lep'
            source.write_text(text, encoding='utf-8')
            result = subprocess.run([str(compiler), 'run' if diagnostic is None else 'check', str(source),
                                     '--out', str(work / f'case{index}')], cwd=ROOT,
                                    env=dict(os.environ, LEPUS_LANG='zh'), capture_output=True,
                                    encoding='utf-8', timeout=240)
            if diagnostic is None:
                assert (result.returncode, result.stdout, result.stderr) == (0, '', ''), result
            else:
                assert result.returncode != 0 and diagnostic in result.stderr, result
    print('res and argument inference: initialization, assignment, return, argument, nesting, explicit types and single evaluation passed')


if __name__ == '__main__':
    main()
