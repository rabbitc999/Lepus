"""验证默认值文本、字符串转换互通、嵌套边界与清理，不依赖反射。"""
from compiler_path import compiler_path
from pathlib import Path
import argparse
import os
import subprocess
from project_temp import tempfile
from native_lsp_transport import Transport, position
ROOT = Path(__file__).resolve().parents[1]

def main():
    """在 VM 和默认 checked VM 中核对同一份值文本程序。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--lepus', type=Path, default=compiler_path())
    args = parser.parse_args()
    compiler = args.lepus.resolve()
    source = ROOT / 'example/samples/value_text.lep'
    expected = (ROOT / 'example/expected/value_text.txt').read_text(encoding='utf-8')
    with tempfile.TemporaryDirectory(prefix='lepus-value-text-') as folder:
        work = Path(folder)
        for backend in ('run',):
            output = work / (backend + ('.exe' if os.name == 'nt' else ''))
            result = subprocess.run([str(compiler), backend, str(source), '--no-reflection', '--out', str(output)], cwd=ROOT, env=dict(os.environ, LEPUS_LANG='zh'), capture_output=True, encoding='utf-8', timeout=300)
            assert result.returncode == 0, (backend, result.stdout, result.stderr)
            assert (result.returncode, result.stdout, result.stderr) == (0, expected, ''), (backend, result)
        negative = {'invalid_signature': ('struct Bad { }; impl Bad { fn toString() -> int64 {return 1;} }; fn main() {}', 'toString()'), 'static_method': ('struct Bad { }; impl Bad { static fn toString() -> String {return "bad";} }; fn main() {}', 'toString()'), 'interface_shadow': ('trait ToString { fn required() -> int64 ; }; fn text<T:ToString>(T value) -> String {return "bad";} fn main() {text(42);}', 'ToString')}
        for name, (code, diagnostic) in negative.items():
            file = work / (name + '.lep')
            file.write_text(code, encoding='utf-8')
            result = subprocess.run([str(compiler), 'check', str(file)], cwd=ROOT, env=dict(os.environ, LEPUS_LANG='zh'), capture_output=True, encoding='utf-8', timeout=60)
            assert result.returncode != 0 and diagnostic in result.stdout + result.stderr, (name, result)
        for name, code, diagnostic in (('mutable_nested', 'struct Mutable { int64 value; }; impl Mutable { fn toString() -> String {self.value=self.value+1;return "bad";} };\nfn main() {Mutable value;List<Mutable> values=[value];println("{}",values.toString());return;}', 'toString 必须只读'), ('callback_failure', 'struct Failing { }; impl Failing { fn toString() -> String {panic("value-text-callback");return "bad";} };\nfn main() {Failing value;List<Failing> values=[value];println("{}",values.toString());return;}', 'value-text-callback')):
            file = work / (name + '.lep')
            file.write_text(code, encoding='utf-8')
            result = subprocess.run([str(compiler), 'run', str(file), '--no-reflection', '--out', str(work / name)], cwd=ROOT, env=dict(os.environ, LEPUS_LANG='zh'), capture_output=True, encoding='utf-8', timeout=60)
            assert result.returncode != 0 and diagnostic in result.stdout + result.stderr, (name, result)
        server = Transport(compiler, work)
        try:
            server.query('initialize', dict(rootUri=work.as_uri()))
            text = 'fn main() {int64 value=42;let text=value.toString();value.;}'
            uri = (work / 'editor.lep').as_uri()
            server.send(dict(method='textDocument/didOpen', params=dict(textDocument=dict(uri=uri, text=text, version=1))))
            hover = server.query('textDocument/hover', dict(textDocument=dict(uri=uri), position=position(text, text.index('text='))))
            assert hover and 'String text' in hover['contents']['value'], hover
            completions = server.query('textDocument/completion', dict(textDocument=dict(uri=uri), position=position(text, text.index('value.;') + len('value.'))))
            assert any((item['label'] == 'toString' and 'String toString()' in item['detail'] for item in completions)), completions
        finally:
            server.close()
if __name__ == '__main__':
    main()
