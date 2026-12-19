"""验证类型侧与名称侧运行时数组声明的传参、复制、清理和错误边界。"""
import argparse
import os
from pathlib import Path
import subprocess

from compiler_path import compiler_path
from project_temp import tempfile

ROOT = Path(__file__).resolve().parents[1]

PROGRAM = 'int64 drops = 0;\nstruct Item  {\n    String text; } impl Drop for Item {}; impl Item {\n    fn drop() { drops += 1; }\n}\nfn readTypeSide(int64[] values) -> int64 { return values[0]; }\nfn readNameSide(int64 values[]) -> int64 { return values[0]; }\nfn changeCopy(String values[]) { values[0] = "copy"; }\nfn changeBorrow(String[] &mut values) { values[0] = "borrow"; }\nfn make() -> String[] {\n    return { String[] local = new[1]; local[0] = "result"; yield local; };\n}\nfn owned() {\n    Item[] first = new[2];\n    first[0].text = "alpha";\n    Item second[] = first;\n    second[0].text = "beta";\n    assert(first[0].text == "alpha" && second[0].text == "beta");\n    program::Item[] qualified = new[1];\n    qualified[0].text = "qualified";\n    assert(qualified[0].text == "qualified");\n}\nfn main() {\n    int64[] first = new[2], second = new[1];\n    first[0] = 7;\n    second[0] = 8;\n    int64 third[] = first;\n    third[0] = 9;\n    assert(first[0] == 7 && third[0] == 9);\n    assert(readTypeSide(first) == 7 && readNameSide(first) == 7);\n    assert(readTypeSide(third) == 9 && readNameSide(third) == 9);\n    assert(readTypeSide(second) == 8);\n    const int64[] frozen = first;\n    assert(frozen[0] == 7);\n    String[] words = new[1];\n    words[0] = "original";\n    changeCopy(words);\n    assert(words[0] == "original");\n    changeBorrow(&words);\n    assert(words[0] == "borrow");\n    String[] &mut borrowed = &words;\n    borrowed[0] = "referenced";\n    assert(words[0] == "referenced");\n    String returned[] = make();\n    assert(returned[0] == "result");\n    const String[] fixedWords = words;\n    assert(fixedWords[0] == "referenced");\n    List<String>[] nested = new[1];\n    nested[0].push("generic");\n    assert(nested[0][0] == "generic");\n    (int64, String)[] pairs = new[1];\n    pairs[0] = (3, "tuple");\n    assert(pairs[0][0] == 3 && pairs[0][1] == "tuple");\n    int64[] empty = new[0];\n    assert(len(empty) == 0);\n    owned();\n    assert(drops == 5);\n    println("runtime array declarations passed");\n}\n'


def main():
    """用实际编译器验证两种声明走相同所有权路径，非法借用仍被拒绝。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--lepus', type=Path, default=compiler_path())
    compiler = parser.parse_args().lepus.resolve()
    env = dict(os.environ, LEPUS_LANG='zh', LEPUS_QUIET='1')
    with tempfile.TemporaryDirectory(prefix='runtime-array-declarations-') as directory:
        work = Path(directory)
        source = work / 'declarations.lep'
        source.write_text(PROGRAM, encoding='utf-8')
        for backend in ('run', 'build'):
            output = work / (backend + ('.exe' if os.name == 'nt' else ''))
            result = subprocess.run([str(compiler), backend, str(source), '--out', str(output)],
                                    cwd=ROOT, env=env, capture_output=True, text=True, encoding='utf-8', timeout=300)
            assert result.returncode == 0, result
            if backend == 'build':
                result = subprocess.run([str(output)], cwd=work, env=env, capture_output=True,
                                        text=True, encoding='utf-8', timeout=60)
            assert (result.returncode, result.stdout, result.stderr) == (0, 'runtime array declarations passed\n', ''), result
        failures = (
            ('fn main() {int64[] values;}', '运行时数组必须初始化'),
            ('fn main() {int64[] values=7;}', '运行时数组初始化需要'),
            ('fn main() {const int64[] values=new[1];values[0]=1;}', None),
            ('fn bad() -> int64[] &const {int64[] values=new[1];return &values;} fn main() {}', 'LEP1204'),
            ('fn main() {int64[] values=new[1];let taken=move values;}', None),
        )
        for index, (code, expected) in enumerate(failures):
            source.write_text(code, encoding='utf-8')
            result = subprocess.run([str(compiler), 'check', str(source)], cwd=ROOT, env=env,
                                    capture_output=True, text=True, encoding='utf-8', timeout=120)
            assert result.returncode != 0, (index, result)
            if expected:
                assert expected in result.stderr, (index, result)
        source.write_text('fn f(int64[] values) {} fn f(int64 values[]) {} fn main() {}', encoding='utf-8')
        duplicate = subprocess.run([str(compiler), 'check', str(source)], cwd=ROOT, env=env,
                                   capture_output=True, text=True, encoding='utf-8', timeout=120)
        assert duplicate.returncode == 0 and '函数 f 重复定义' in duplicate.stderr, duplicate
    print('运行时数组声明：checked run、unchecked BUILD、双形参等价、独立复制、清理与五项拒绝边界通过')


if __name__ == '__main__':
    main()
