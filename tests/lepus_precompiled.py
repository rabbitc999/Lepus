"""核对标准库核心内存装载、源码回退及无磁盘标准库缓存。"""
from compiler_path import compiler_path
from project_temp import tempfile
from pathlib import Path
import argparse
import os
import shutil
import subprocess
import re

ROOT = Path(__file__).resolve().parents[1]


def main():
    """在隔离目录运行实际编译器，对照启用与关闭内嵌单元的行为。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--lepus', type=Path, default=compiler_path())
    compiler = parser.parse_args().lepus.resolve()
    with tempfile.TemporaryDirectory(prefix='precompiled-export-') as directory:
        build = Path(directory)
        units = []
        for name, text in (('short', 'fn main() {}\n'),
                           ('long', 'module other;\n' + '\n' * 1000 + 'fn main() {List<String> xs;xs.push("input");}\n')):
            source = build / (name + '.lep')
            source.write_text(text, encoding='utf-8')
            output = build / (name + '.unit')
            exported = subprocess.run([str(compiler), 'check', str(source), '--build-stdlib-unit', str(output)],
                                      cwd=build, capture_output=True, encoding='utf-8', timeout=180)
            assert exported.returncode == 0, exported
            units.append(output.read_bytes())
        assert units[0] == units[1], '标准库核心二进制不能随用户路径、模块、类型或输入行数改变'
    with tempfile.TemporaryDirectory(prefix='precompiled-test-') as directory:
        work = Path(directory)
        isolated = work / compiler.name
        shutil.copy2(compiler, isolated)
        env = dict(os.environ, LEPUS_LANG='zh', LEPUS_LLVM_CLANG=str(ROOT / 'build/dependencies/llvm/toolchain/bin/clang.exe'))
        env.pop('LEPUS_NO_STDLIB_CACHE', None)
        # 占据旧默认缓存目录的位置，确认内嵌路径不需要在这里建立目录。
        (work / '.lepus').write_text('blocked cache directory', encoding='utf-8')
        cases = [
            'fn main() {println("embedded standard unit");}',
            'import std::core;\nfn main() {std::core::String qualified="core";'
            'String implicit=qualified;std::core::List<String> items;items.push(implicit);'
            'assert(items[0]=="core");}',
            'import std::big_number;\nfn main() {BigInteger value = BigInteger("9000000000000000000") + BigInteger(7);'
            'assert(value.toString()=="9000000000000000007");}',
            'fn main() {List<int64> a;a.push(4);a.push(5);assert(a[0]+a[1]==9);}',
            'import std::parse;\nfn main() {assert(std::parse::Parse::parseInt64("42").unwrap()==42);}',
            '$macro twice(n) -> {\nn+n\n}\nint64 calls=0;fn next() -> int64 {calls=calls+1;return 3;}fn main() {assert($twice(next())==6 && calls==1);}',
        ]
        for index, text in enumerate(cases):
            source = work / f'case{index}.lep'
            source.write_text(text, encoding='utf-8')
            results = []
            for disable in (False, True):
                command = [str(isolated), 'run', str(source), '--out', str(work / f'out{index}-{disable}'), '--stats']
                if disable:
                    command.append('--no-stdlib-cache')
                result = subprocess.run(command, cwd=work, env=env, capture_output=True,
                                        encoding='utf-8', timeout=180)
                assert result.returncode == 0, (index, disable, result)
                if not disable:
                    assert '标准库预编译：命中' in result.stderr, (index, result.stderr)
                    assert '标准模块二进制命中：std::__range' in result.stderr, result.stderr
                    assert re.search(r'标准模板二进制：[1-9]\d* 命中，0 源码收集', result.stderr), result.stderr
                results.append(result.stdout)
            assert results[0] == results[1], (index, results)
        for module in sorted((ROOT / 'source/std').glob('*.lep')):
            if module.stem == 'core':
                continue
            source = work / 'import.lep'
            source.write_text('import std::' + module.stem + ';\nfn main() {}\n', encoding='utf-8')
            checked = subprocess.run([str(isolated), 'check', str(source), '--stats'], cwd=work,
                                     env=env, capture_output=True, encoding='utf-8', timeout=180)
            assert checked.returncode == 0 and '标准库预编译：命中' in checked.stderr, (module.name, checked)
            modules = re.search(r'标准模块二进制：(\d+) 命中，(\d+) 源码解析', checked.stderr)
            assert modules and int(modules[1]) >= 1 and int(modules[2]) == 0, (module.name, checked.stderr)
            # std::core 预加载大数字模块，后者已在核心单元中恢复。
            if module.stem != 'big_number':
                assert '标准模块二进制命中：std::' + module.stem in checked.stderr, (module.name, checked.stderr)
            assert re.search(r'标准模板二进制：[1-9]\d* 命中，0 源码收集', checked.stderr), (module.name, checked.stderr)
        (work / 'middle.lep').write_text('module middle;\nimport std::parse;\n'
            'struct Record{int64 value;};\nfn number() -> int64 {return std::parse::Parse::parseInt64("42").unwrap();}\n', encoding='utf-8')
        combinations = (
            'import middle;\nimport std::json;\nfn main() {middle::Record r;r.value=middle::number();assert(r.value==42);println("mixed modules");}',
            'import std::json;\nimport middle;\nfn main() {assert(middle::number()==42);println("mixed modules");}',
            'import std::binary;\nimport std::text;\nimport std::parse;\n'
            '$macro once(n) -> {\nn+n\n}\nint64 calls=0;fn next() -> int64 {calls=calls+1;return 3;}\n'
            'fn main() {assert($once(next())==6 && calls==1);println("mixed modules");}',
        )
        for index, text in enumerate(combinations):
            source = work / 'combined.lep'
            source.write_text(text, encoding='utf-8')
            values = []
            for disable in (False, True):
                command = [str(isolated), 'run', str(source), '--out', str(work / f'combined-{index}-{disable}'), '--stats']
                if disable: command.append('--no-stdlib-cache')
                result = subprocess.run(command, cwd=work, env=env, capture_output=True, encoding='utf-8', timeout=180)
                assert result.returncode == 0, (index, disable, result)
                if not disable:
                    assert re.search(r'标准模块二进制：[1-9]\d* 命中，0 源码解析', result.stderr), result.stderr
                values.append(result.stdout)
            assert values == ['mixed modules\n', 'mixed modules\n'], values
        for old_spelling in ('import std::lang;\nfn main() {}',
                             'fn main() {std::lang::String value="legacy";}'):
            source.write_text(old_spelling + '\n', encoding='utf-8')
            for extra in ([], ['--no-stdlib-cache']):
                rejected = subprocess.run([str(isolated), 'check', str(source), *extra], cwd=work,
                                          env=env, capture_output=True, encoding='utf-8', timeout=180)
                assert rejected.returncode != 0, rejected
                if old_spelling.startswith('import'):
                    assert 'std::lang' in rejected.stderr, rejected
        for statement in ('int64 value="wrong";', 'std::core::__std_eprint("private");'):
            source.write_text('fn main() {' + statement + '}\n', encoding='utf-8')
            failures = []
            for extra in ([], ['--no-stdlib-cache']):
                rejected = subprocess.run([str(isolated), 'check', str(source), *extra], cwd=work,
                                          env=env, capture_output=True, encoding='utf-8', timeout=180)
                assert rejected.returncode != 0, rejected
                failures.append(rejected.stderr)
            assert failures[0] == failures[1], failures
        assert not list(work.rglob('*.unit'))
        assert not list(work.rglob('lepus-stdlib-cache'))
        assert (work / '.lepus').read_text(encoding='utf-8') == 'blocked cache directory'
        removed = subprocess.run([str(isolated), 'check', str(source), '--stdlib-cache-dir', str(work / 'old')],
                                 cwd=work, env=env, capture_output=True, encoding='utf-8', timeout=30)
        assert removed.returncode != 0 and '已删除' in removed.stderr and not (work / 'old').exists(), removed
    print('embedded standard modules: isolated compiler, all imports, mixed ordering, generics, macro hygiene and zero disk cache passed')


if __name__ == '__main__':
    main()
