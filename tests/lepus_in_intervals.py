"""验证 `in` 布尔区间判断：四种括号区间、括号区间字面量、断言与 match 守卫。"""
from compiler_path import compiler_path
from project_temp import tempfile
from pathlib import Path
import argparse
import os
import subprocess
ROOT = Path(__file__).resolve().parents[1]
EXE = '.exe' if os.name == 'nt' else ''

def main():
    """检查四种开闭端点在布尔位置的等价脱糖，拒绝反向常量区间与非法类型。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--lepus', type=Path, default=compiler_path())
    compiler = parser.parse_args().lepus.resolve()

    def run(*args):
        return subprocess.run(list(map(str, args)), cwd=ROOT, capture_output=True, encoding='utf-8', errors='replace', timeout=240, env=dict(os.environ, LEPUS_LANG='zh'))

    with tempfile.TemporaryDirectory(prefix='lepus-in-intervals-') as folder:
        work = Path(folder)
        # 四种开闭端点：x in (a,b) 等价于 a < x && x < b，=端点改用 <=。
        source = work / 'forms.lep'
        source.write_text(
            'void main(){\n'
            '    int64 hits = 0;\n'
            '    int64 x = 2;\n'
            '    if (x in (0,3)) { hits += 1; }\n'
            '    if (x in (0,=2)) { hits += 2; }\n'
            '    if (x in (=0,3)) { hits += 4; }\n'
            '    if (x in (=0,=2)) { hits += 8; }\n'
            '    if (!(x in (3,10))) { hits += 16; }\n'
            '    assert(hits == 31);\n'
            '    println("interval forms OK");\n'
            '}\n', encoding='utf-8')
        result = run(compiler, 'run', source, 'out', work / 'forms')
        assert result.returncode == 0 and result.stdout == 'interval forms OK\n' and (not result.stderr), result
        # 端点开闭边界：开端点不包含，闭端点包含。
        source = work / 'boundaries.lep'
        source.write_text(
            'void main(){\n'
            '    if (0 in (=0,=0)) { println("closed bounds"); }\n'
            '    if (0 in (0,=0)) { assert(false); } else { println("open lo"); }\n'
            '    if (0 in (=0,0)) { assert(false); } else { println("open hi"); }\n'
            '    println("boundaries OK");\n'
            '}\n', encoding='utf-8')
        result = run(compiler, 'run', source, 'out', work / 'boundaries')
        assert result.returncode == 0 and result.stdout == 'closed bounds\nopen lo\nopen hi\nboundaries OK\n' and (not result.stderr), result
        # 左侧只求值一次；动态反向区间恒为假且不报错。
        source = work / 'evaluate.lep'
        source.write_text(
            'int64 g_calls = 0;\n'
            'int64 next() { g_calls += 1; return 5; }\n'
            'void main(){\n'
            '    if (next() in (=0,=10)) { }\n'
            '    assert(g_calls == 1);\n'
            '    int64 lo = 2; int64 hi = 10;\n'
            '    if (next() in (lo,=hi)) { println("in range"); }\n'
            '    if (next() in (hi,=lo)) { assert(false); } else { println("dynamic reverse false"); }\n'
            '    println("evaluate OK");\n'
            '}\n', encoding='utf-8')
        result = run(compiler, 'run', source, 'out', work / 'evaluate')
        assert result.returncode == 0 and result.stdout == 'in range\ndynamic reverse false\nevaluate OK\n' and (not result.stderr), result
        # match 守卫组合条件、while / assert 布尔位置、浮点与 char。
        source = work / 'contexts.lep'
        source.write_text(
            'void main(){\n'
            '    int64 v = 5;\n'
            '    match (v) {\n'
            '        3 => { assert(false); }\n'
            '        _ if v in (0,=9) => { println("guard in"); }\n'
            '        _ => { assert(false); }\n'
            '    }\n'
            '    float64 f = 0.5;\n'
            '    assert(f in (0.0,=1.0));\n'
            "    assert('m' in ('a','z'));\n"
            '    while (v in (=5,=5)) { break; }\n'
            '    println("contexts OK");\n'
            '}\n', encoding='utf-8')
        result = run(compiler, 'run', source, 'out', work / 'contexts')
        assert result.returncode == 0 and result.stdout == 'guard in\ncontexts OK\n' and (not result.stderr), result
        # 括号里的区间字面量与 in 共用端点开闭编码。
        source = work / 'range_literal.lep'
        source.write_text(
            'void main(){\n'
            '    if (7 in (1..=8)) { println("closed literal"); }\n'
            '    if (0 in (1..=8)) { assert(false); } else { }\n'
            '    if (0 in (1..8)) { assert(false); } else { }\n'
            '    println("range literal OK");\n'
            '}\n', encoding='utf-8')
        result = run(compiler, 'run', source, 'out', work / 'range_literal')
        assert result.returncode == 0 and result.stdout == 'closed literal\nrange literal OK\n' and (not result.stderr), result
        # for-in 语法不回归：IN 仍按循环关键字解释。
        source = work / 'for_in.lep'
        source.write_text(
            'void main(){\n'
            '    int64 total = 0;\n'
            '    for (int64 i in 1..=4) { total += i; }\n'
            '    for x in 1..3 { total += x; }\n'
            '    assert(total == 10 + 3);\n'
            '    println("for-in OK");\n'
            '}\n', encoding='utf-8')
        result = run(compiler, 'run', source, 'out', work / 'for_in')
        assert result.returncode == 0 and result.stdout == 'for-in OK\n' and (not result.stderr), result
        # 混合整数主体与浮点端点：与手写两次比较完全等价（含自动提升）。
        source = work / 'mixed.lep'
        source.write_text(
            'void main(){\n'
            '    int64 x = 5;\n'
            '    if (x in (0.0,=10.0)) { println("mixed ok"); } else { assert(false); }\n'
            '    if (x in (5.0,2.0)) { assert(false); } else { println("mixed empty"); }\n'
            '    println("mixed OK");\n'
            '}\n', encoding='utf-8')
        result = run(compiler, 'run', source, 'out', work / 'mixed')
        assert result.returncode == 0 and result.stdout == 'mixed ok\nmixed empty\nmixed OK\n' and (not result.stderr), result
        rejected = 0
        # 常量反向区间编译期报错；动态反向只在运行期得到假。
        checks = (
            ('reverse.lep', 'void main(){int64 x=1;if (x in (5,=2)) {}}', '`in` 区间下界不能大于上界'),
            ('tuple3.lep', 'void main(){int64 x=1;if (x in (0,1,2)) {}}', '`in` 的右侧必须是区间'),
            ('string.lep', 'void main(){if ("m" in ("a","z")) {}}', '`in` 的左侧必须是整数、char 或浮点数'),
            ('string_endpoint.lep', 'void main(){int64 x=1;if (x in ("a","z")) {}}', '`in` 区间端点必须是整数、char 或浮点数'),
        )
        for name, text, message in checks:
            source = work / name
            source.write_text(text + '\n', encoding='utf-8')
            result = run(compiler, '--check', source)
            assert result.returncode != 0 and message in result.stderr, (name, result)
            rejected += 1
        print(f'in interval samples and {rejected} rejection cases passed', flush=True)
if __name__ == '__main__':
    main()
