"""验证显式宏结果类别与模块声明生成。"""
import argparse
import os
from pathlib import Path
import subprocess
from compiler_path import compiler_path
from project_temp import tempfile

ROOT = Path(__file__).resolve().parents[1]


def main():
    """运行生成声明，并确认错误位置、结果类别和冲突被拒绝。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--lepus', type=Path, default=compiler_path())
    options = parser.parse_args()
    definitions = '\n$macro FUNCTION(name:ident) -> item {\nfn name() -> int64 {return 42;}\n}\n$macro RECORD<T>(name:ident) -> item {\nstruct name {T value;}\n}\n$macro ID<T>(name:ident) -> item {\nfn name(T value) -> T {return value;}\n}\n$macro CHOICE(name:ident) -> item {\nenum name {Value(int64 value), Empty}\n}\n$macro API(name:ident) -> item {\ntrait name {fn get() -> int64 ;}\n}\n$macro PRIVATE(name:ident) -> item {\nfn helper() -> int64 {return 42;}\nfn name() -> int64 {return helper();}\n}\n$macro EXPR(x:value) -> expr {\nx+x\n}\n$macro STMT(mut &x:value) -> stmt {\nx+=1;\n}\n'
    cases = [('declarations', definitions + '\n$FUNCTION(answer);\n$ID<int64>(identity);\n$ID<String>(textIdentity);\n$RECORD<int64>(Record);\n$CHOICE(Choice);\n$API(Read);\n$PRIVATE(first);\n$PRIVATE(second);\nstruct Reader { } impl Read for Reader {}; impl Reader {fn get() -> int64 {return 42;}}\nfn helper() -> int64 {return 7;}\nfn main() {\nassert(answer()==42 && first()==42 && second()==42 && helper()==7);\nRecord record;record.value=identity(42);assert(record.value==42);\nassert(textIdentity("hello")=="hello");\nChoice choice=Choice::Value(42);\nassert(match(choice){Choice::Value(v)=>{v} Choice::Empty=>{0}}==42);\nReader reader;Read read=reader;assert(read.get()==42);\nint64 n=$EXPR(21);$STMT(n);assert(n==43);\n}\n', None),
('nested', '''
$macro INNER(name:ident) -> item {
fn name() -> int64 {return 42;}
}
$macro OUTER(name:ident) -> item {
$INNER(name);
}
$OUTER(answer);
fn main() {assert(answer()==42);}
''', None),
('private_types', """
$macro PRIVATE_TYPE(name:ident) -> item {
struct Hidden {int64 value;}
enum HiddenChoice {Value(int64 value), Empty}
fn name() -> int64 {Hidden value;value.value=42;HiddenChoice choice=HiddenChoice::Value(value.value);return match(choice){HiddenChoice::Value(v)=>{v} HiddenChoice::Empty=>{0}};}
}
$PRIVATE_TYPE(first);
$PRIVATE_TYPE(second);
struct Hidden {String text;}
fn main() {assert(first()==42 && second()==42);}
""", None),
('imported', """
import helpers;
$helpers::EXPORTED(answer);
$helpers::RECORD(PublicRecord);
fn hidden() -> int64 {return 7;}
fn main() {assert(answer()==42 && hidden()==7);PublicRecord value;value.item=42;assert(value.item==42);}
""", None),
('duplicate', definitions+'$FUNCTION(answer);\n$FUNCTION(answer);\nfn main() {}', '重复'),
('duplicate_type', definitions+'$RECORD<int64>(Record);\n$RECORD<int64>(Record);\nfn main() {}', '重名'),
('body_check', '$macro BAD(name:ident) -> item {\nfn name() -> int64 {return missing;}\n}\n$BAD(answer);\nfn main() {}', '没声明'),
('missing_type', '$macro RECORD<T>(name:ident) -> item {\nstruct name{T value;}\n}\n$RECORD(Record);\nfn main() {}', '无法推导'),
('item_in_function', definitions+'fn main() {$FUNCTION(answer);}', '声明位置'),
('stmt_in_expression', definitions+'fn main() {int64 n=0;int64 x=$STMT(n);}', '表达式位置'),
('value_parameter', '$macro BAD(x:value) -> item {\nfn f() -> int64 {return x;}\n}\nfn main() {}', '显式标注语法类别'),
('bad_category', '$macro BAD() -> unknown {\n0\n}\nfn main() {}', '宏结果类别'),
('bad_shape', '$macro BAD() -> stmt {\n1\n}\nfn main() {$BAD();}', '显式类别'),
('cycle', '$macro LOOP() -> item {\n$LOOP();\n}\n$LOOP();\nfn main() {}', '循环依赖'),
('invalid_item', '$macro BAD() -> item {\nint64 value=1;\n}\n$BAD();\nfn main() {}', '只能生成'),
('unused_import', '$macro BAD() -> item {\nimport helpers;\n}\nfn main() {}', '声明宏只能生成'),
('unused_module', '$macro BAD() -> item {\nmodule unexpected;\n}\nfn main() {}', '声明宏只能生成'),
('legacy_at_top', '$macro OLD() -> {\n1\n}\n$OLD();\nfn main() {}', '声明位置'),
]
    failures = []
    with tempfile.TemporaryDirectory(prefix='macro-declarations-') as directory:
        (Path(directory)/'helpers.lep').write_text('module helpers;\nstruct HelperType{int64 value;}\nfn hidden() -> int64 {return 42;}\n$macro EXPORTED(name:ident) -> item {\nfn name() -> int64 {return hidden();}\n}\n$macro RECORD(name:ident) -> item {\nstruct name{int64 item;}\n}\n', encoding='utf-8')
        for name, source, diagnostic in cases:
            path = Path(directory)/f'{name}.lep'
            path.write_text(source, encoding='utf-8')
            result = subprocess.run([str(options.lepus.resolve()), 'check' if diagnostic else 'run', str(path), '--out', str(Path(directory)/name)], cwd=ROOT, env=dict(os.environ, LEPUS_LANG='zh'), capture_output=True, encoding='utf-8', timeout=180)
            if diagnostic:
                if result.returncode == 0 or diagnostic not in result.stderr:
                    failures.append((name, result))
                if name in ('unused_import', 'unused_module') and ('第 2 行第 1 列' not in result.stderr or path.name not in result.stderr):
                    failures.append((name + '_source', result))
            else:
                if (result.returncode, result.stdout, result.stderr) != (0, '', ''):
                    failures.append((name, result))
    assert not failures, failures
    print(f'宏声明生成通过：{len(cases)} 项')


if __name__ == '__main__':
    main()
