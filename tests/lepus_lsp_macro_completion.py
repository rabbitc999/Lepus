"""验证默认 program 模块和外部宏的专用补全，不混入普通符号。"""
from compiler_path import compiler_path
import argparse
from pathlib import Path
from project_temp import tempfile
from native_lsp_transport import Transport, position

ROOT = Path(__file__).resolve().parents[1]


def main():
    """在实际 LSP 连接中检查未保存文档、导入宏和限定宏名称。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--lepus", type=Path, default=compiler_path())
    compiler = parser.parse_args().lepus.resolve()
    with tempfile.TemporaryDirectory(prefix="lepus-macro-completion-") as directory:
        folder = Path(directory)
        (folder / "helpers.lep").write_text(
            'module helpers;\n$macro external -> {\n42\n}\nfn ordinary() -> int64 { return 1; }\n', encoding="utf-8")
        server = Transport(compiler, directory)
        server.query("initialize", {"rootUri": folder.as_uri()})
        try:
            for index, suffix in enumerate(["$", "$ext", "$helpers::"]):
                text = 'import helpers;\n$macro local -> {\n1\n}\nfn main() { int64 variable = 0; ' + suffix
                uri = (folder / ("case" + str(index) + ".lep")).as_uri()
                server.send({"method": "textDocument/didOpen", "params": {"textDocument": {"uri": uri, "text": text, "version": 1}}})
                response = server.query("textDocument/completion", {"textDocument": {"uri": uri}, "position": position(text, len(text))})
                items = response.get("items", []) if isinstance(response, dict) else response
                assert items, (suffix, response)
                assert all(item["label"].startswith("$") for item in items), (suffix, items)
                assert any(item["label"].endswith("external") for item in items), (suffix, items)
                assert not any(item["label"] in {"variable", "ordinary", "main", "int64"} for item in items), items
                assert all(not item.get("insertText", "").startswith("$$") for item in items), items
                if suffix == "$":
                    for builtin in ["$variants", "$methods", "$interfaces"]:
                        assert any(item["label"].startswith(builtin) for item in items), (builtin, items)
            text = "import std::macro;\nfn main() { $std::macro::"
            uri = (folder / 'standard-macro-qualified.lep').as_uri()
            server.send({"method": "textDocument/didOpen", "params": {"textDocument": {"uri": uri, "text": text, "version": 1}}})
            response = server.query("textDocument/completion", {"textDocument": {"uri": uri}, "position": position(text, len(text))})
            items = response.get("items", []) if isinstance(response, dict) else response
            for name in ('MIN', 'MAX', 'CLAMP'):
                assert any(item['label'] == '$' + name for item in items), (name, items)
            text = '$macro Update(mut &target, &source) -> {\ntarget=source;\n}\nfn main() { $'
            uri = (folder / 'reference-parameters.lep').as_uri()
            server.send({"method": "textDocument/didOpen", "params": {"textDocument": {"uri": uri, "text": text, "version": 1}}})
            response = server.query("textDocument/completion", {"textDocument": {"uri": uri}, "position": position(text, len(text))})
            items = response.get("items", []) if isinstance(response, dict) else response
            update = next(item for item in items if item['label'].endswith('Update'))
            inserted = update.get('insertText', update.get('textEdit', {}).get('newText', ''))
            assert inserted and '&' not in inserted and 'mut ' not in inserted, update
            text = '$macro Categories(a:value,b:expr) -> {\na+b\n}\nfn main() { $'
            uri = (folder / 'category-parameters.lep').as_uri()
            server.send({"method": "textDocument/didOpen", "params": {"textDocument": {"uri": uri, "text": text, "version": 1}}})
            response = server.query("textDocument/completion", {"textDocument": {"uri": uri}, "position": position(text, len(text))})
            items = response.get("items", []) if isinstance(response, dict) else response
            category = next(item for item in items if item['label'].endswith('Categories'))
            inserted = category.get('insertText', category.get('textEdit', {}).get('newText', ''))
            assert inserted and ':value' not in inserted and ':expr' not in inserted and ': value' not in inserted and ': expr' not in inserted, category
            text = '$macro Declare(name:ident) -> item {\nfn name() -> int64 {return 42;}\n}\n$'
            uri = (folder / 'result-category.lep').as_uri()
            server.send({"method": "textDocument/didOpen", "params": {"textDocument": {"uri": uri, "text": text, "version": 1}}})
            response = server.query("textDocument/completion", {"textDocument": {"uri": uri}, "position": position(text, len(text))})
            items = response.get("items", []) if isinstance(response, dict) else response
            declaration = next(item for item in items if item['label'].endswith('Declare'))
            assert '-> item' in str(declaration), declaration
            text = '$macro Patterns(...ps:pattern) -> stmt {\n}\nfn main() { $'
            uri = (folder / 'pattern-variadic.lep').as_uri()
            server.send({"method": "textDocument/didOpen", "params": {"textDocument": {"uri": uri, "text": text, "version": 1}}})
            response = server.query("textDocument/completion", {"textDocument": {"uri": uri}, "position": position(text, len(text))})
            items = response.get("items", []) if isinstance(response, dict) else response
            item = next(item for item in items if item['label'].endswith('Patterns'))
            assert 'pattern' in str(item), item
            inserted = item.get('insertText', item.get('textEdit', {}).get('newText', ''))
            assert ':pattern' not in inserted and ': pattern' not in inserted, item
            text = '%define REMOVED_SYMBOL 1\n$macro alive -> {\n2\n}\nfn main() {}\n'
            uri = (folder / 'removed-percent.lep').as_uri()
            server.send({"method": "textDocument/didOpen", "params": {"textDocument": {"uri": uri, "text": text, "version": 1}}})
            symbols = server.query("textDocument/documentSymbol", {"textDocument": {"uri": uri}})
            assert 'alive' in str(symbols) and 'REMOVED_SYMBOL' not in str(symbols), symbols
        finally:
            server.close()
    print("LSP 宏补全：外部模块、$ 前缀与限定名称通过")


if __name__ == "__main__":
    main()
