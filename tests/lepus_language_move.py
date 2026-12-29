"""验证 `move` 运算符的资源所有权转移语义、别名清理与 const 引用 drop 限制。"""
from compiler_path import compiler_path
from pathlib import Path
import argparse
import os
import shutil
import subprocess
from project_temp import tempfile
ROOT = Path(__file__).resolve().parents[1]

def main():
    """检查 checked BUILD 的所有权转移与编译期错误。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--lepus', type=Path, default=compiler_path())
    compiler = parser.parse_args().lepus.resolve()
    if os.name == 'nt' and (not compiler.is_file()):
        compiler = compiler.with_suffix('.exe')
    env = dict(os.environ, LEPUS_LANG='zh')

    def run(*args, cwd=ROOT):
        return subprocess.run([str(arg) for arg in args], cwd=cwd, env=env, capture_output=True, encoding='utf-8', errors='replace', timeout=240)
    with tempfile.TemporaryDirectory(prefix='lepus-language-move-') as directory:
        work = Path(directory)
        standalone = work / ('Lepus.exe' if os.name == 'nt' else 'lepus')
        shutil.copy2(compiler, standalone)
        for backend in ('run',):
            output = work / (backend + ('.exe' if os.name == 'nt' else ''))
            invocation = compiler if backend == 'run' else standalone
            result = run(invocation, backend, ROOT / 'tests/fixtures/language_move.lep', 'out', output, cwd=ROOT if backend == 'run' else work)
            assert result.returncode == 0, (backend, result.stdout, result.stderr)
            assert (result.returncode, result.stdout, result.stderr) == (0, 'move ok\n', ''), result
        for backend in ('run',):
            output = work / ('file-' + backend + ('.exe' if os.name == 'nt' else ''))
            result = run(compiler, backend, ROOT / 'tests/fixtures/move_file.lep', 'out', output)
            assert result.returncode == 0, (backend, result.stdout, result.stderr)
            assert (result.returncode, result.stdout, result.stderr) == (0, 'file move ok\n', ''), result
            assert (ROOT / 'build/move-file.bin').read_bytes() == b'moved'
            assert (ROOT / 'build/move-stream.bin').read_bytes() == b'stream'
            assert (ROOT / 'build/move-closure-file.bin').read_bytes() == b'closure'
            assert (ROOT / 'build/move-closure-stream.bin').read_bytes() == b'owned'
        prefix = 'struct S  { int64 value; } impl Drop for S {}; impl S { fn drop() {} };'
        cases = {'const_drop': ('fn f(S &const p) {p.drop();}', '只读引用'), 'const_dereference': ('fn f(S &const p) {(*p).drop();}', '不能调用 drop'), 'const_field': ('struct B{S item;};fn f(B &const p) {p.item.drop();}', '不能调用 drop'), 'const_interface': ('fn f(Drop &const p) {p.drop();}', '不能调用 drop'), 'const_alias': ('fn f() {S s;S &const p=&s;p.drop();}', '只读引用'), 'const_value': ('fn f() {S original;const S s=original;s.drop();}', '不能调用 drop'), 'const_move': ('fn f(S &const p) {S s=move p;}', '只读引用'), 'literal_move': ('fn f() {S s=move 1;}', '必须是可写的变量'), 'const_move_method': ('struct B{S item; }; impl B {fn take() -> S {return move self.item;}};fn f(B &const p) {S s=p.take();}', '只读接收者'), 'borrow_escape': ('struct Borrowed{int64 &const value;};fn f() -> Borrowed {int64 local=1;Borrowed s;s.value=&local;return move s;}', 'LEP1204'), 'any_escape': ('fn f() -> Any {int64 local=1;Any box=&local;return move box;}', 'LEP1204'), 'any_global': ('Any global;fn f() {int64 local=1;Any box=&local;global=move box;}', 'LEP1204'), 'nested_any_escape': ('struct B{Any value;};fn f() -> B {int64 local=1;B box;box.value.set(&local);return move box;}', 'LEP1204'), 'redeclare_live': ('fn f() {S s;S s;}', '不能重复声明'), 'redeclare_live_string': ('fn f() {String a="1";String a="2";}', '不能重复声明'), 'redeclare_branch': ('fn f(bool flag) {S s;if(flag){S t=move s;}S s;}', '不能重复声明'), 'redeclare_field': ('struct B{S item;};fn f() {B b;S t=move b.item;B b;}', '不能重复声明'), 'redeclare_reset': ('fn f() {S s;S t=move s;s=t;S s;}', 'LEP1205'), 'redeclare_old_alias': ('fn f() {S s;S &mut p=&s;S t=move s;S s;int64 x=p.value;}', 'LEP1205'), 'scalar_read': ('fn f() {int64 a=1;int64 b=move a;int64 c=a;}', 'LEP1205'), 'scalar_repeat': ('fn f() {int64 a=1;int64 b=move a;int64 c=move a;}', 'LEP1205'), 'string_read': ('fn f() {String a="x";String b=move a;println(a);}', 'LEP1205')}
        cases['address_move'] = ('fn f() {S s;S t=move(&s);}', 'move 不接受取地址表达式')
        cases['nested_address_move'] = ('fn f() {S s;S t=move ((&s));}', 'move 不接受取地址表达式')
        for name, (body, expected) in cases.items():
            source = work / (name + '.lep')
            source.write_text(prefix + body + 'fn main() {}', encoding='utf-8')
            result = run(compiler, 'check', source, 'json')
            assert result.returncode != 0 and expected in result.stdout + result.stderr, (name, result)
        deref = work / 'deref.lep'
        deref.write_text(prefix + 'fn f() {S s;S &mut r=&s;S b=move *r;}fn main() {}', encoding='utf-8')
        result = run(compiler, 'check', deref, 'json')
        assert result.returncode != 0, result
        repeated = work / 'repeated.lep'
        repeated.write_text(prefix + 'fn main() {S s;S a=move s;S b=move s;}', encoding='utf-8')
        result = run(compiler, 'run', repeated, 'out', work / 'repeated')
        assert result.returncode != 0 and '源对象已经销毁' in result.stdout + result.stderr, result
        mutable = work / 'mutable.lep'
        mutable.write_text('fn bump(int64 value) -> int64 {return value+1;}int64 count=0;struct S { } impl Drop for S {}; impl S {fn drop() {count=count+1;}};fn main() {{S s;s.drop();}assert(count==1 && bump(3)==4);}', encoding='utf-8')
        result = run(compiler, 'run', mutable, 'out', work / 'mutable')
        assert (result.returncode, result.stdout, result.stderr) == (0, '', ''), result
        reserved = work / 'reserved.lep'
        reserved.write_text('int64 move(int64 value){return value;}fn main() {}', encoding='utf-8')
        result = run(compiler, 'check', reserved, 'json')
        assert result.returncode != 0, result
if __name__ == '__main__':
    main()
