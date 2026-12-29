"""验证旧库删除及标准模块迁移后的查找、独立部署和用户同名模块。"""
from compiler_path import compiler_path
import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
from project_temp import tempfile
ROOT = Path(__file__).resolve().parents[1]


def main():
    """从空目录运行独立编译器，确认旧库不能由磁盘或内嵌资产恢复。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--lepus', type=Path, default=compiler_path())
    compiler = parser.parse_args().lepus.resolve()
    if not compiler.is_file() and os.name == "nt":
        compiler = compiler.with_suffix(".exe")
    env = dict(os.environ, LEPUS_LANG='zh')
    env.setdefault('LEPUS_LLVM_CLANG', str(ROOT / 'build/dependencies/llvm/toolchain/bin/clang.exe') if os.name == 'nt' else 'clang')
    with tempfile.TemporaryDirectory(prefix='lepus-removed-libraries-') as directory:
        work = Path(directory)
        standalone = work / compiler.name
        shutil.copyfile(compiler, standalone)
        modules = ['robot', 'robot::types', 'robot::control', 'robot::filter',
                   'robot::kinematics', 'robot::localization', 'robot::pointcloud', 'car', 'utils', 'reflect']
        for module in modules:
            source = work / 'main.lep'
            source.write_text('import '+module+';\nfn main() {return;}\n', encoding='utf-8')
            result = subprocess.run([str(standalone), 'check', str(source), 'json'],
                                    cwd=work, env=env, capture_output=True,
                                    encoding='utf-8', timeout=120)
            assert result.returncode != 0, (module, result.stdout, result.stderr)
            assert json.loads(result.stdout)['diagnostics'], (module, result.stdout, result.stderr)
        # 删除的是内置库，不占用或禁止用户自己定义的同名模块。
        for module in ('robot', 'car'):
            (work / (module+'.lep')).write_text('module '+module+';\nfn value() -> int64 {return 7;}\n', encoding='utf-8')
            source.write_text('import '+module+';\nfn main() {assert('+module+'::value()==7);return;}\n', encoding='utf-8')
            result = subprocess.run([str(standalone), 'run', str(source), 'out', str(work/'program')],
                                    cwd=work, env=env, capture_output=True,
                                    encoding='utf-8', timeout=120)
            assert (result.returncode, result.stdout, result.stderr) == (0, '', ''), result
    index = json.loads((ROOT/'tools/lepus_stdlib_api.json').read_text(encoding='utf-8'))
    assert not any(name in ('car', 'robot', 'utils', 'reflect') or name.startswith('robot::') for name in index['modules'])
    assert not any(row['module'] == 'car' or row['module'].startswith('robot') for row in index['functions'])
    print('已移除库验证通过：10 个旧导入拒绝、2 个用户同名模块可用、API 索引无旧库')


if __name__ == '__main__':
    main()
