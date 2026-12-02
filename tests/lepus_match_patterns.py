"""验证 match 的或模式、四种圆括号区间及普通元组仍可使用。"""
from compiler_path import compiler_path
from project_temp import tempfile
from pathlib import Path
import argparse
import os
import subprocess
ROOT = Path(__file__).resolve().parents[1]
EXE = '.exe' if os.name == 'nt' else ''

def main():
    """检查四种开闭端点，拒绝非整数区间的端点类型与三元组模式。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--lepus', type=Path, default=compiler_path())
    compiler = parser.parse_args().lepus.resolve()

    def run(*args):
        return subprocess.run(list(map(str, args)), cwd=ROOT, capture_output=True, encoding='utf-8', errors='replace', timeout=240, env=dict(os.environ, LEPUS_LANG='zh'))

    with tempfile.TemporaryDirectory(prefix='lepus-match-patterns-') as folder:
        work = Path(folder)
        for name in ('match_or_string', 'match_range'):
            source = ROOT / 'example/samples' / (name + '.lep')
            expected = (ROOT / 'example/expected' / (name + '.txt')).read_text(encoding='utf-8')
            for backend in ('run',):
                output = work / (name + '-' + backend + EXE)
                result = run(compiler, backend, source, '--out', output)
                assert result.returncode == 0, result
                assert result.returncode == 0 and result.stdout == expected and (not result.stderr), result
        rejected = 0
        for name, subject, lo, hi in (('float', '1.0', '0.0', '2.0'), ('string', '"m"', '"a"', '"z"')):
            source = work / (name + '-interval.lep')
            source.write_text('void main(){match(' + subject + '){(' + lo + ',' + hi + ')=>{let __boom = 1;} _=>{return;}}}\n', encoding='utf-8')
            result = run(compiler, '--check', source)
            assert result.returncode != 0 and result.stderr, result
            assert 'match 区间模式只支持整数或 char' in result.stderr, result
            rejected += 1
        source = work / 'tuple3.lep'
        source.write_text('void main(){match(1){(0,1,2)=>{let __boom = 1;} _=>{return;}}}\n', encoding='utf-8')
        result = run(compiler, '--check', source)
        assert result.returncode != 0 and result.stderr, result
        rejected += 1
        source = work / 'intervals.lep'
        source.write_text('void main(){int64 hits=0;match(1){(0,2)=>{hits+=1;} _=>{}}match(2){(0,=2)=>{hits+=2;} _=>{}}match(0){(=0,2)=>{hits+=4;} _=>{}}match(2){(=0,=2)=>{hits+=8;} _=>{}}assert(hits==15);println("interval patterns OK");}\n', encoding='utf-8')
        result = run(compiler, 'run', source, 'out', work / 'intervals')
        assert result.returncode == 0 and result.stdout == 'interval patterns OK\n' and (not result.stderr), result
        source = work / 'boundaries.lep'
        source.write_text('void main(){\n        let pair=(1,2);assert(pair[0]==1 && pair[1]==2);\n        match(0){(=0,=0)=>{} _=>{assert(false);}}\n        match(0){(=0,0)=>{assert(false);} _=>{}}\n        match(1.0){_ if 0.0 <= 1.0 && 1.0 < 1.0 =>{assert(false);} _=>{}}\n        match(1.0){1.0=>{} _=>{assert(false);}}\n        match(""){""=>{} _=>{assert(false);}}\n        match(""){_ if false=>{assert(false);} _=>{}}\n        return;\n    }\n', encoding='utf-8')
        result = run(compiler, 'run', source, 'out', work / 'boundaries')
        assert result.returncode == 0 and (not result.stderr), result
        print(f'match pattern samples and {rejected} rejection cases passed', flush=True)
if __name__ == '__main__':
    main()
