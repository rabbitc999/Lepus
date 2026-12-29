"""验证成员宏自动登记普通及泛型接口。"""

import argparse
import json
from pathlib import Path
import subprocess

from compiler_path import compiler_path
from native_lsp_transport import Transport, position
from project_temp import tempfile


def descendants(node):
    """遍历编辑器展开树的结构节点。"""
    if node is None:
        return
    yield node
    for child in node.get("children", ()):
        yield from descendants(child)


def main():
    """实际调用生成的方法，并检查无效的接口登记。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--lepus", type=Path, default=compiler_path())
    args = parser.parse_args()
    constrained = '\ntrait Count<T> { fn count() -> int64 ; }\ntrait More : Count<int64> {}\n$macro COUNT(name:ident) -> member {\n$implement More;\nfn name() -> int64 { return 42; }\n}\nstruct Record { $COUNT(count); }\nfn read_count<T:Count<int64>>(T value) -> int64 { return value.count(); }\n'
    cases = (
        ("interfaces", '\ntrait Read<T> { fn read() -> T ; }\ntrait Named { fn label() -> String ; }\n$macro AUTO<T>(reader:ident, labeler:ident) -> member {\n$implement Read<T>;\n$implement Named;\n$implement Named;\nfn reader() -> T { return self.value; }\nfn labeler() -> String { return "auto"; }\n}\nstruct Entry<T> {\n    T value;\n    $AUTO<T>(read, label);\n}\nfn main() {\n    Entry<int64> entry;\n    entry.value = 42;\n    Read<int64> reader = entry;\n    Named named = entry;\n    println("{} {}", reader.read(), named.label());\n}\n', "42 auto", None),
        ("concrete_generic_interfaces", '\nimport std::macro;\ntrait Count<T> { fn count() -> int64 ; }\n$macro COUNT<T>(method:ident) -> member {\n$implement Count<T>;\n$implement Count<String>;\nfn method() -> int64 { return 2; }\n}\nstruct Entry { $COUNT<int64>(count); }\nstruct Point {\n    int64 value;\n    $std::macro::Equal<Point>(leftEqual);\n}\nfn main() {\n    Entry entry;\n    Count<int64> number = entry;\n    Count<String> text = entry;\n    Point first;\n    Point second;\n    assert(first == second);\n    second.value = 1;\n    assert(first != second);\n    println("{} {}", number.count(), text.count());\n}\n', "2 2", None),
        ("constrained_inferred", constrained + """
fn main() { Record value; println("{}", read_count(value)); }
""", "42", None),
        ("constrained_explicit", constrained + """
fn main() { Record value; println("{}", read_count<Record>(value)); }
""", "42", None),
        ("missing_constraint", '\ntrait Count { fn count() -> int64 ; }\n$macro COUNT(name:ident) -> member {\n$implement Count;\nfn name() -> int64 { return 42; }\n}\nstruct Valid { $COUNT(count); }\nstruct Other { }; impl Other { fn count() -> int64 { return 42; } }\nfn read_count<T:Count>(T value) -> int64 { return value.count(); }\nfn main() { Other value; assert(read_count<Other>(value) == 42); }\n', None, "未实现接口"),
        ("missing_method", '\ntrait Read<T> { fn read() -> T ; }\n$macro AUTO<T>() -> member {\n$implement Read<T>;\n}\nstruct Entry { $AUTO<int64>(); }\nfn main() {}\n', None, "read"),
        ("non_interface", """
struct Ordinary { int64 value; }
$macro AUTO() -> member {
$implement Ordinary;
}
struct Entry { $AUTO(); }
fn main() {}
""", None, "$implement 需要已声明的接口类型"),
        ("interface_host", '\ntrait Named { fn label() -> String ; }\n$macro AUTO() -> member {\n$implement Named;\n}\ntrait Bad { $AUTO(); }\nfn main() {}\n', None, "$implement 需要结构体或枚举宿主"),
    )
    with tempfile.TemporaryDirectory(prefix="macro-implement-") as directory:
        for name, code, expected, diagnostic in cases:
            path = Path(directory) / (name + ".lep")
            path.write_text(code, encoding="utf-8")
            result = subprocess.run(
                [str(args.lepus), "run" if expected else "check", str(path)],
                capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=180,
            )
            if expected:
                assert result.returncode == 0 and expected in result.stdout.splitlines(), (name, result)
            else:
                assert result.returncode != 0 and diagnostic in result.stderr, (name, result)
            print(f"{name} 通过")
        folder = Path(directory)
        source = cases[0][1]
        uri = (folder / "macro_preview.lep").as_uri()
        server = Transport(args.lepus.resolve(), str(folder))
        server.query("initialize", {"rootUri": folder.as_uri()})
        try:
            server.send({"method": "textDocument/didOpen", "params": {"textDocument": {
                "uri": uri, "text": source, "version": 1,
            }}})
            for mode in ("one", "all"):
                result = server.query("lepus/expandMacro", {
                    "textDocument": {"uri": uri}, "mode": mode,
                    "position": position(source, source.index("$AUTO<T>") + 2),
                }, timeout=180)
                assert not result["diagnostics"], result
                nodes = [
                    node
                    for item in json.loads(result["text"])["expansions"]
                    for node in descendants(item["tree"])
                ]
                assert any(node["kind"] == "implements" and "Read" in node["type"] for node in nodes), result
        finally:
            server.close()


if __name__ == "__main__":
    main()
