"""验证词法及语义诊断的源码摘录不含多余空竖线行。"""

# 发行版裁剪后 std::toml 标准库模块已移除；原 TOML 注释往返检查随之移除，
# 本测试只保留仍属核心能力的诊断布局检查。
from compiler_path import compiler_path
from pathlib import Path
import argparse
import os
import re
import subprocess
from project_temp import tempfile
ROOT = Path(__file__).resolve().parents[1]

def main():
    """检查中文非法字符与未声明名称的诊断源码摘录布局。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--lepus", default=str(compiler_path()))
    compiler = Path(parser.parse_args().lepus).resolve()
    with tempfile.TemporaryDirectory(prefix="lepus-layout-", dir=ROOT / "build") as folder:
        source = Path(folder) / "layout.lep"
        for text, message in [
            ("fn main()\n{\n    中文测试\n}\n", "认不出来的字符"),
            ("fn main()\n{\n    missingValue = 1;\n}\n", "missingValue"),
        ]:
            source.write_text(text, encoding="utf-8")
            result = subprocess.run([str(compiler), "--check", str(source)], cwd=ROOT,
                                    capture_output=True, text=True, encoding="utf-8",
                                    env=dict(os.environ, LEPUS_LANG="zh"), timeout=90)
            diagnostic = result.stdout + result.stderr
            assert result.returncode != 0 and message in diagnostic, diagnostic
            assert not re.search(r"(?m)^\s*\|\s*$", diagnostic), diagnostic
            assert re.search(r"(?m)^\s*3\s*\|", diagnostic), diagnostic
            assert re.search(r"(?m)^\s*\|\s*~+", diagnostic), diagnostic
    print("diagnostic layout: PASS")

if __name__ == "__main__":
    main()
