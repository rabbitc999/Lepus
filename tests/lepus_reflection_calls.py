"""验收当前发行版已移除编译期与运行期反射能力。"""
import argparse
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import subprocess

from compiler_path import compiler_path
from project_temp import tempfile


CASES = {
    "module": ("import std::reflect;\nfn main() {}\n", "std::reflect"),
    "annotation": ("@Reflect struct Record { int64 value; };\nfn main() {}\n", "Reflect"),
}


def main():
    """核对反射模块、注解语法与 --reflection 能力开关均被拒绝。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--lepus", type=Path, default=compiler_path())
    compiler = parser.parse_args().lepus.resolve()

    with tempfile.TemporaryDirectory(prefix="reflection-removed-") as directory:
        work = Path(directory)

        def check(name, text, extra=()):
            source = work / f"{name}.lep"
            source.write_text(text, encoding="utf-8")
            return subprocess.run(
                [str(compiler), "check", str(source), "--lang", "en", *extra],
                capture_output=True, text=True, encoding="utf-8",
                errors="replace", timeout=240,
            )

        def rejected(case):
            name, (text, expected) = case
            result = check(name, text)
            assert result.returncode != 0 and expected in result.stderr, (
                name, result.stdout, result.stderr,
            )

        with ThreadPoolExecutor(max_workers=2) as pool:
            list(pool.map(rejected, CASES.items()))

        flag = check("reflection-flag", "fn main() {}\n", ("--reflection",))
        assert flag.returncode != 0 and "LEPUS_WITH_REFLECTION" in flag.stderr, (
            flag.stdout, flag.stderr,
        )

    print("已确认反射模块、注解语法与 --reflection 能力开关均不可用。")


if __name__ == "__main__":
    main()
