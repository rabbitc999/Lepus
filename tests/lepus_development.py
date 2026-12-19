"""P1/P2 编译器与开发工具集成回归：真实编译、锁文件失效和 stdio LSP 协议。"""
from compiler_path import compiler_path
from pathlib import Path
import argparse
import json
import os
import subprocess
import sys
from project_temp import tempfile
ROOT = Path(__file__).resolve().parents[1]
DEFAULT = compiler_path()

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--lepus', type=Path, default=DEFAULT)
    args = parser.parse_args()
    compiler = args.lepus.resolve()
    os.environ.setdefault('LEPUS_PYTHON', sys.executable)
    work = ROOT / 'build/lepus-development'
    work.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='suite-', dir=work) as temporary:
        directory = Path(temporary)

        def run(*arguments, expected=0, cwd=directory, **kwargs):
            result = subprocess.run([str(compiler), *map(str, arguments)], cwd=cwd, capture_output=True, text=True, encoding='utf-8', errors='replace', timeout=180, **kwargs)
            assert result.returncode == expected, (arguments, result.returncode, result.stdout, result.stderr)
            return result
        source = directory / 'check.lep'
        source.write_text('fn main() { while(true) {} }\n', encoding='utf-8')
        report = json.loads(run('--check', '--diagnostics=json', source, '--out', directory / 'absent').stdout)
        assert report == {'schemaVersion': 1, 'diagnostics': []}
        assert not list(directory.glob('absent*')), '检查模式生成了产物'
        source.write_text('fn main() {\n const int64 n=3; n=4; return;\n}\n', encoding='utf-8')
        error = json.loads(run('--diagnostics=json', source, expected=1).stdout)['diagnostics'][0]
        assert error['code'] == 'LEP1203' and Path(error['span']['file']).resolve() == source.resolve()
        source.write_text('fn main() { int64 x = ; }\n', encoding='utf-8')
        syntax = json.loads(run('--diagnostics=json', source, expected=1).stdout)['diagnostics'][0]
        assert syntax['code'] == 'LEP1001' and syntax['span']['column'] > 1
        for body in ('fn main() {int64 a[(int64)(false && 3)+1];}', 'fn main() {int64 a[(int64)(false < true)+1];}', 'const int64 n=1; fn main() {int64 a[(int64)(false && (bool)&n)+1];}', 'fn side() -> bool {return true;} fn main() {int64 a[(int64)(false && side())+1];}', 'fn main() {const int64 n=3;{const int64 n=n;int64 a[n];}}'):
            source.write_text(body, encoding='utf-8')
            run('--check', source, expected=1)
        for name in ('constant_expressions', 'destructuring_guards', 'generic_inherited_constraint'):
            file = ROOT / f'example/samples/{name}.lep'
            result = run('run', file, '--out', directory / name)
            expected = (ROOT / f'example/expected/{name}.txt').read_text(encoding='utf-8')
            assert result.stdout == expected, (name, result.stdout, result.stderr)
            if name == 'destructuring_guards':
                assert result.stderr.count('[LEP1601]') == 1, result.stderr
            else:
                assert not result.stderr, result.stderr
        source.write_text('fn main() {std::core::println("{} {}",1);}', encoding='utf-8')
        formatting_error = json.loads(run('--diagnostics=json', source, expected=1).stdout)['diagnostics'][0]
        assert formatting_error['code'] == 'LEP1400', formatting_error
        cli_project = directory / 'cli-project'
        cli_project.mkdir()
        (cli_project / 'lepus.toml').write_text('[lepus]\nrun="run"\n', encoding='utf-8')
        cli_source = cli_project / 'main.lep'
        cli_source.write_text('fn main() {std::core::println("executed");}', encoding='utf-8')
        cli_prefix = directory / 'cli-arguments'
        result = run('--out', cli_prefix, cli_source, '--', '--check')
        assert result.stdout == 'executed\n' and cli_prefix.with_suffix('.ll').exists(), result
        print('[通过] 检查模式、JSON 诊断、格式检查、程序参数边界与三个功能样例', flush=True)
        source.write_text('fn main() {\nstd::core::println("{}", "{ literal }"); // } comment\nif (true) {\nreturn;\n}\nreturn;\n}\n', encoding='utf-8')
        run('fmt', source, '--check', expected=1)
        run('fmt', source, '--write')
        run('fmt', source, '--check')
        formatted = source.read_text(encoding='utf-8')
        assert '    std::core::println("{}", "{ literal }"); // } comment' in formatted
        assert '        return;' in formatted
        run('run', source, '--out', directory / 'formatted')
        tests = directory / 'tests'
        tests.mkdir()
        (tests / 'test_pass.lep').write_text('fn main() { std::core::println("ok"); }', encoding='utf-8')
        (tests / 'test_pass.expected').write_text('ok\n', encoding='utf-8')
        (tests / 'skip_test.lep').write_text('invalid code', encoding='utf-8')
        (tests / 'skip_test.test.toml').write_text('skip = "fixture"\n', encoding='utf-8')
        summary = json.loads(run('test', tests, '--json').stdout)['summary']
        assert summary == {'passed': 1, 'failed': 0, 'skipped': 1}, summary
        summary = json.loads(run('test', tests, '--json', '--filter', 'test_pass').stdout)['summary']
        assert summary == {'passed': 1, 'failed': 0, 'skipped': 0}
        (tests / 'test_fail.lep').write_text('fn main() { std::core::assert(false); }', encoding='utf-8')
        summary = json.loads(run('test', tests, '--json', expected=1).stdout)['summary']
        assert summary['failed'] == 1
        (tests / 'timeout_test.lep').write_text('fn main() {while(true){}}', encoding='utf-8')
        summary = json.loads(run('test', tests, '--filter', 'timeout_test', '--timeout', '0.2', '--json', expected=1).stdout)
        assert summary['summary']['failed'] == 1 and 'timed out' in summary['tests'][0]['message'], summary
        print('[通过] 格式化幂等、测试发现、过滤、跳过、超时与失败退出', flush=True)
        library = directory / 'lib'
        app = directory / 'app'
        library.mkdir()
        app.mkdir()
        (library / 'lepus.toml').write_text('[package]\nname="lib"\nversion="0.1.0"\n', encoding='utf-8')
        (library / 'values.lep').write_text('module values;\nfn answer() -> int64 { return 42; }\n', encoding='utf-8')
        (app / 'lepus.toml').write_text('[package]\nname="app"\nversion="0.1.0"\ncompiler=">=0.7.0"\n[dependencies]\nvalues="path:../lib"\n', encoding='utf-8')
        app_source = app / 'main.lep'
        app_source.write_text('import values;\nfn main() {std::core::assert(values::answer()==42);return;}\n', encoding='utf-8')
        run('--check', app_source, expected=1)
        run('deps', 'lock', '--offline', '--project', app)
        lock = (app / 'lepus.lock').read_bytes()
        run('deps', 'lock', '--offline', '--project', app)
        assert (app / 'lepus.lock').read_bytes() == lock, '锁文件不确定'
        run('deps', 'check', '--offline', '--project', app)
        run('--check', app_source)
        (library / 'values.lep').write_text('module values;\nfn answer() -> int64 { return 43; }\n', encoding='utf-8')
        run('deps', 'check', '--offline', '--project', app, expected=1)
        error = json.loads(run('--diagnostics=json', app_source, expected=1).stdout)['diagnostics'][0]
        assert error['code'] == 'LEP1101' and 'dependency changed' in error['message']
        run('deps', 'lock', '--offline', '--project', app)
        cache_prefix = directory / 'cached'
        run('build', app_source, '--emit-llvm', '--incremental', '--out', cache_prefix)
        cached = run('build', app_source, '--emit-llvm', '--incremental', '--out', cache_prefix)
        assert '2 个模块复用，0 个模块重新预处理' in cached.stderr, cached.stderr
        (library / 'values.lep').write_text('module values;\nfn answer() -> int64 { return 42; }\n', encoding='utf-8')
        run('deps', 'lock', '--offline', '--project', app)
        rebuilt = run('build', app_source, '--emit-llvm', '--incremental', '--out', cache_prefix)
        assert '增量缓存命中' not in rebuilt.stderr, rebuilt.stderr
        print('[通过] 离线路径依赖、锁定确定性、内容失效与增量重建', flush=True)
        git_library = directory / 'git-library'
        git_library.mkdir()
        (git_library / 'lepus.toml').write_text('[package]\nname="gitlib"\nversion="0.1.0"\n', encoding='utf-8')
        (git_library / 'gitvalue.lep').write_text('module gitvalue;\nfn answer() -> int64 {return 7;}\n', encoding='utf-8')

        def git(*items):
            result = subprocess.run(['git', '-C', str(git_library), *items], capture_output=True, text=True, encoding='utf-8', errors='replace')
            assert result.returncode == 0, (items, result.stderr)
            return result.stdout.strip()
        git('init')
        git('add', '.')
        git('-c', 'user.name=MC测试', '-c', 'user.email=lepus-tests@example.invalid', 'commit', '-m', '创建依赖测试夹具')
        commit = git('rev-parse', 'HEAD')
        git_app = directory / 'git-app'
        git_app.mkdir()
        (git_app / 'lepus.toml').write_text('[package]\nname="gitapp"\nversion="0.1.0"\n[dependencies]\ngitlib="git+' + git_library.as_uri() + '#' + commit + '"\n', encoding='utf-8')
        git_source = git_app / 'main.lep'
        git_source.write_text('import gitvalue;\nfn main() {return;}\n', encoding='utf-8')
        run('deps', 'lock', '--offline', '--project', git_app, expected=1)
        run('deps', 'lock', '--project', git_app)
        run('deps', 'check', '--offline', '--project', git_app)
        run('--check', git_source)
        print('[通过] 固定 Git 提交、本地下载及离线缓存', flush=True)
        source.write_text('fn main() { }\n', encoding='utf-8')
        uri = source.as_uri()
        messages = [{'id': 1, 'method': 'initialize', 'params': {}}, {'method': 'textDocument/didOpen', 'params': {'textDocument': {'uri': uri, 'version': 1, 'languageId': 'lepus', 'text': 'fn main() {\n int64 value=3;\n std::core::println("{}", value);\n}\n'}}}, {'id': 2, 'method': 'textDocument/completion', 'params': {'textDocument': {'uri': uri}, 'position': {'line': 2, 'character': 26}}}, {'id': 3, 'method': 'textDocument/definition', 'params': {'textDocument': {'uri': uri}, 'position': {'line': 2, 'character': 27}}}, {'id': 5, 'method': 'textDocument/hover', 'params': {'textDocument': {'uri': uri}, 'position': {'line': 2, 'character': 27}}}, {'id': 6, 'method': 'textDocument/formatting', 'params': {'textDocument': {'uri': uri}, 'options': {'tabSize': 4, 'insertSpaces': True}}}, {'id': 7, 'method': 'textDocument/documentSymbol', 'params': {'textDocument': {'uri': uri}}}, {'method': 'textDocument/didChange', 'params': {'textDocument': {'uri': uri, 'version': 2}, 'contentChanges': [{'text': 'fn main() { int64 value = ; }'}]}}, {'id': 4, 'method': 'shutdown', 'params': {}}, {'method': 'exit', 'params': {}}]
        from native_lsp_transport import Transport
        transport = Transport(compiler, cwd=directory)
        responses = []
        for message in messages:
            if message['method'] in ('shutdown', 'exit'):
                continue
            transport.send(message)
            if 'id' in message:
                response = transport.response(message['id'], timeout=120)
                assert 'error' not in response, response
                responses.append(response)
            elif message['method'] in ('textDocument/didOpen', 'textDocument/didChange'):
                version = 1 if message['method'].endswith('didOpen') else 2
                transport.diagnostic(uri, version=version, timeout=120)
        responses.extend(transport.notifications)
        transport.close()
        replies = {r['id']: r['result'] for r in responses if 'id' in r}
        assert any((item['label'] == 'value' for item in replies[2]))
        assert replies[3]['range']['start']['line'] == 1, replies[3]
        assert 'int64 value' in replies[5]['contents']['value'], replies[5]
        assert '    int64 value=3;' in replies[6][0]['newText']
        assert [s['name'] for s in replies[7]] == ['main', 'value']
        diagnostics = [r['params'] for r in responses if r.get('method') == 'textDocument/publishDiagnostics']
        assert diagnostics[0]['diagnostics'] == []
        assert diagnostics[-1]['version'] == 2 and diagnostics[-1]['diagnostics'][0]['code'] == 'LEP1001'
        assert source.read_text(encoding='utf-8') == 'fn main() { }\n'
        print('[通过] LSP 初始化、未保存诊断、补全、定义与关闭协议', flush=True)
    print('P1/P2 开发工具集成回归全部通过')
if __name__ == '__main__':
    main()
