"""对已确认的拥有值传播和数据快照问题执行定向回归。"""

# 发行版裁剪移除了大数内建类型与后端；原数值边界原生回归依赖 bignum
# 内核与 bigfloat.hpp，随裁剪移除。保留仍属核心能力的拥有值传播与快照回归。
from compiler_path import compiler_path
import argparse
import os
from pathlib import Path
import subprocess
from project_temp import tempfile

ROOT = Path(__file__).resolve().parents[1]


def run_owned(compiler, work, env):
    """重复成功、失败与容器载荷传播，要求输出正确并且没有资源残留诊断。"""
    result = subprocess.run([str(compiler), 'run', str(ROOT / 'tests/fixtures/compiler_safety_owned_try.lep'), '--out', str(work / 'owned')], cwd=work, capture_output=True, text=True, encoding='utf-8', errors='replace', env=env, timeout=180)
    assert result.returncode == 0 and result.stdout == 'owned propagation cleanup OK\n' and not result.stderr, result


def run_snapshot(compiler, work, env):
    """验证原生产物使用内嵌数据，不读取遗留的外部四元式数据映像。"""
    source = work / 'snapshot.lep'
    count = 2000
    source.write_text('fn main() {\n' + 'println("snapshot-safe");\n' * count + '}\n', encoding='utf-8')
    prefix = work / 'snapshot'
    built = subprocess.run([str(compiler), 'build', str(source), '--out', str(prefix)],
                           cwd=work, capture_output=True, text=True, encoding='utf-8', env=env, timeout=300)
    assert built.returncode == 0, built
    for suffix in ('.data.bin', '.layout', '.quad'):
        assert not prefix.with_suffix(suffix).exists(), suffix
        prefix.with_suffix(suffix).write_bytes(b'invalid external snapshot\0')
    source.write_text('fn main() {panic("modified source");}', encoding='utf-8')
    product = prefix.with_suffix('.exe' if os.name == 'nt' else '')
    result = subprocess.run([str(product)], cwd=work, capture_output=True, text=True,
                            encoding='utf-8', env=env, timeout=120)
    assert (result.returncode, result.stdout, result.stderr) == (0, 'snapshot-safe\n' * count, ''), result


def main():
    """执行针对性回归；可显式开启 sanitizer，不扩展随机探索。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--lepus', type=Path, default=compiler_path())
    args = parser.parse_args()
    env = dict(os.environ, LEPUS_LANG='zh', LEPUS_NO_STDIN_INPUT='1', ASAN_OPTIONS='detect_leaks=1:halt_on_error=1', UBSAN_OPTIONS='halt_on_error=1:print_stacktrace=1')
    with tempfile.TemporaryDirectory(prefix='lepus-known-safety-') as directory:
        work = Path(directory)
        run_owned(args.lepus.resolve(), work, env)
        run_snapshot(args.lepus.resolve(), work, env)
    print('已确认问题回归通过：拥有值传播、数据快照')


if __name__ == '__main__':
    main()
