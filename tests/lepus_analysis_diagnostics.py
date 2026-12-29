"""验证编译器一次收集多个独立错误，以及语义结束后的借用检查。"""
from compiler_path import compiler_path
from pathlib import Path
import argparse
import json
import os
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]


def main():
    """检查跨语句、跨函数、多阶段诊断及原始源码定位。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--lepus", type=Path, default=compiler_path())
    compiler = parser.parse_args().lepus.resolve()
    work = ROOT / "build/lepus-analysis-diagnostics"
    work.mkdir(parents=True, exist_ok=True)
    sources = {
        "effects": ("fn main() {\n int64 i=1,j=2;\n i=i++;\n j+=j++;\n return;\n}\n", {3: "LEP1301", 4: "LEP1301"}),
        "borrow": ("fn first() -> int64 &mut {\n int64 x=1;\n return &x;\n}\nfn second() -> int64 &mut {\n int64 y=2;\n return &y;\n}\nfn main() {return;}\n", {3: "LEP1204", 7: "LEP1204"}),
        "mixed": ("fn first() -> int64 &mut {\n int64 x=1;\n x=x++;\n return &x;\n}\nfn main() {\n missingOne();\n missingTwo();\n return;\n}\n", {3: "LEP1301", 4: "LEP1204", 7: "LEP1200", 8: "LEP1200"}),
    }
    for name, (text, expected) in sources.items():
        source = work / (name + ".lep")
        source.write_text(text, encoding="utf-8")
        result = subprocess.run([str(compiler), "--diagnostics=json", str(source)], cwd=ROOT,
                                capture_output=True, encoding="utf-8", errors="replace", timeout=90)
        assert result.returncode != 0, (name, result)
        payload = json.loads(result.stdout)
        diagnostics = payload["diagnostics"]
        actual = {d["span"]["line"]: d["code"] for d in diagnostics}
        assert actual == expected, (name, actual, expected, diagnostics, result.stderr)
        for diagnostic in diagnostics:
            assert Path(diagnostic["span"]["file"]).resolve() == source.resolve(), diagnostic
            assert diagnostic["source"] == text.splitlines()[diagnostic["span"]["line"] - 1], diagnostic
        plain = subprocess.run([str(compiler), "--check", str(source)], cwd=ROOT,
                               capture_output=True, encoding="utf-8", errors="replace", timeout=90)
        assert plain.returncode != 0 and len(re.findall(r"^lepus: ", plain.stderr, re.MULTILINE)) == len(expected), plain
        assert "lepus：" not in plain.stderr, plain.stderr
    module_cases = {
        "gui_not_imported": ("fn main() {\n std::gui::drawText();\n}\n", "未导入模块：std::gui；请先添加 `import std::gui;` 后再调用：std::gui::drawText", "Module not imported: std::gui; add `import std::gui;` before calling: std::gui::drawText", "import std::gui;"),
        "math_not_imported": ("fn main() {\n std::math::sqrt(4.0);\n}\n", "未导入模块：std::math；请先添加 `import std::math;` 后再调用：std::math::sqrt", "Module not imported: std::math; add `import std::math;` before calling: std::math::sqrt", "import std::math;"),
        "gui_missing_function": ("import std::gui;\nfn main() {\n std::gui::missingFunction();\n}\n", "模块中未定义函数：std::gui::missingFunction", "Function is not defined in module: std::gui::missingFunction", None),
        "gui_wrong_arguments": ("import std::gui;\nfn main() {\n std::gui::drawText();\n}\n", "找不到匹配的重载", "找不到匹配的重载", None),
        "unknown_module": ("fn main() {\n std::missing_module::call();\n}\n", "调用的模块不存在或未加载：std::missing_module", "Called module does not exist or is not loaded: std::missing_module", None),
        "own_module": ("module demo;\nfn main() {\n demo::missingFunction();\n}\n", "模块中未定义函数：demo::missingFunction", "Function is not defined in module: demo::missingFunction", None),
    }
    for name, (text, chinese, english, suggestion) in module_cases.items():
        source = work / (name + ".lep")
        source.write_text(text, encoding="utf-8")
        for language, expected in (("zh", chinese), ("en", english)):
            result = subprocess.run([str(compiler), "--diagnostics=json", str(source)], cwd=ROOT,
                                    env=dict(os.environ, LEPUS_LANG=language), capture_output=True,
                                    encoding="utf-8", errors="replace", timeout=90)
            assert result.returncode != 0, (name, result)
            diagnostics = json.loads(result.stdout)["diagnostics"]
            assert len(diagnostics) == 1, (name, diagnostics)
            diagnostic = diagnostics[0]
            assert expected in diagnostic["message"], (name, language, diagnostic)
            if name != "gui_wrong_arguments":
                assert diagnostic["message"] == expected, (name, language, diagnostic)
            assert diagnostic["code"] == "LEP1200", (name, diagnostic)
            assert Path(diagnostic["span"]["file"]).resolve() == source.resolve(), diagnostic
            if suggestion:
                assert suggestion in diagnostic["message"], diagnostic
            else:
                assert "import " not in diagnostic["message"], diagnostic
    for name, text in {
        "gui_imported": 'import std::gui;\nfn main() {std::gui::Point p; std::gui::drawText("test", p, 12.0, (uint32)0);}\n',
        "math_imported": "import std::math;\nfn main() {std::math::sqrt(4.0);}\n",
    }.items():
        source = work / (name + ".lep")
        source.write_text(text, encoding="utf-8")
        result = subprocess.run([str(compiler), "--check", str(source)], cwd=ROOT,
                                capture_output=True, encoding="utf-8", errors="replace", timeout=90)
        assert result.returncode == 0, (name, result.stdout, result.stderr)
    for language in ("zh", "en"):
        missing = subprocess.run([str(compiler), "--mode"], cwd=ROOT, env=dict(os.environ, LEPUS_LANG=language),
                                 capture_output=True, encoding="utf-8", errors="replace", timeout=90)
        assert missing.returncode != 0 and missing.stderr.startswith("lepus: "), (language, missing)
        assert "lepus：" not in missing.stderr and "lepus: lepus:" not in missing.stderr, missing.stderr
    print("多诊断验证通过：跨语句、跨函数、借用与语义混合错误、模块导入诊断及 JSON 定位")


if __name__ == "__main__":
    main()
