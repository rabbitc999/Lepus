"""真实 LEPUS 嵌套 panic 诊断回归（1.0.8 单一路径：没有符号压缩开关）。"""
import argparse
import os
from pathlib import Path
import subprocess
from project_temp import tempfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--lepus', default='lepus')
    args = parser.parse_args()
    compiler = Path(args.lepus).resolve()
    if not compiler.exists():
        compiler = compiler.with_suffix('.exe')
    with tempfile.TemporaryDirectory(prefix='lepus-panic-') as folder:
        directory = Path(folder)
        source = directory / 'nested.lep'
        source.write_text('fn inner() -> int64 { std::core::panic("nested failure"); return 0; }\n'
                          'fn outer() -> int64 { return inner(); }\nfn main() { let __boom = outer(); }\n',
                          encoding='utf-8')

        def command(items):
            result = subprocess.run([str(x) for x in items], cwd=directory, capture_output=True,
                                    env=dict(os.environ, LEPUS_LANG='zh'),
                                    timeout=15 if len(items) > 1 and items[1] == 'run' else 180)
            return (result, result.stderr.decode('utf-8', errors='replace'))

        result, stderr = command([compiler, 'run', source, '--out', directory / 'plain'])
        assert result.returncode != 0 and 'nested failure' in stderr
        assert stderr.splitlines()[0].startswith('lepus build: panic：'), stderr
        # 追踪始终带源码位置与调用栈：崩溃诊断不再受产物打包方式影响。
        assert '调用栈' in stderr and 'inner' in stderr, stderr
        # 线程 panic 诊断随底层线程系统一并移除；本发行版只验证单执行上下文的 panic。


if __name__ == '__main__':
    main()
