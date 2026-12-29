"""通过 checked BUILD 验证表达式临时值、严格释放和分支上的自动清理。"""
from compiler_path import compiler_path
import argparse
import os
from pathlib import Path
import subprocess
from project_temp import tempfile
def main():
    """检查可静态识别的重复销毁，以及跨调用释放的运行时兜底。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--lepus', type=Path, default=compiler_path())
    compiler = parser.parse_args().lepus.resolve()
    with tempfile.TemporaryDirectory(prefix='lepus-release-') as directory:
        work = Path(directory)
        sequence = 0

        def run(source, success=True, diagnostic=None):
            """执行独立源码并检查退出状态、泄漏与指定诊断。"""
            nonlocal sequence
            sequence += 1
            path = work / f'case_{sequence}.lep'
            path.write_text(source, encoding='utf-8')
            result = subprocess.run([str(compiler), 'run', str(path), '--out', str(work / f'out_{sequence}')],
                                    cwd=work, capture_output=True, encoding='utf-8', errors='replace',
                                    env=dict(os.environ, LEPUS_LANG='zh'), timeout=120)
            assert (result.returncode == 0) == success, (sequence, source, result)
            if success:
                assert not result.stderr, (sequence, result.stderr)
            if diagnostic:
                assert diagnostic in result.stderr, (sequence, result.stderr)
            return result

        run('''fn make(int64 &mut bias) -> fn (int64) -> int64 {
            return fn(int64 value) { value + bias };
        }
        fn main() {
            let mut bias : int64 = 85;
            int64 fn(int64) callback = make(&bias);
            List<(int64 fn(int64)) &const> references;
            references.push(&callback);
            assert(references[0](5) == 90);
            assert(callback(6) == 91);
        }''')
        run('''fn main() {
            let mut owner : String = "hello";
            List<String &const> references;
            references.push(&owner);
            assert(references[0] == "hello");
            assert(owner == "hello");
        }''')
        result = run('''fn main() {
            let mut a : String = "text";
            let mut i : int64 = 0;
            while (i < 50) {
                println("{}", a + "\\n");
                println("{1}:{1}", a + "!");
                let mut b : String = format("{}", a + "?");
                assert(b == "text?");
                i++;
            }
        }''')
        assert result.stdout == ('text\n\ntext!:text!\n' * 50), result.stdout
        for allocation, disposal in [
                ('int64 &mut value = new int64;', 'value.drop();'),
                ('let mut value : int64[] = new[4];', 'value.drop();'),
                ('List<int64> value = [];', 'value.drop();'),
                ('String value = \"owned\";', 'value.drop();')]:
            run('fn main() { ' + allocation + disposal + disposal + ' }')
        for helper, allocation, argument in [
                ('fn dispose(int64 &mut value) { value.drop(); }', 'int64 &mut value = new int64;', 'value'),
                ('struct Item { int64 number; }; fn dispose(Item &mut value) { value.drop(); }', 'Item &mut value = new Item;', 'value'),
                ('fn dispose(String[] &mut value) { value.drop(); }', 'let mut value : String[] = new[2]; value[0] = "owned";', '&value')]:
            run(helper + '\nfn main() { ' + allocation + f'dispose({argument}); dispose({argument});' + ' }', False, 'LEP1205')
        for condition in ('true', 'false'):
            run('''fn release(bool condition) {
                let mut value : List<int64> = [];
                if (condition) { value.drop(); }
            }
            fn main() { release(''' + condition + '''); }''')
        for condition in ('true', 'false'):
            run('''struct Nested { String title; };
            struct Owned { Nested nested; List<String> names; };
            fn release(bool condition) {
                let mut value : Owned &mut = new Owned;
                value.nested.title = "owned";
                value.names.push("first");
                if (condition) { value.drop(); }
            }
            fn main() { release(''' + condition + '''); }''')
            run('''fn release(bool condition) {
                let mut value : String &mut = new String;
                value = "owned";
                if (condition) { value.drop(); }
            }
            fn main() { release(''' + condition + '''); }''')
        run('''struct Owned { String text; };
            fn main() {
                let mut value : Owned &mut = new Owned;
                value.text = "first";
                value.drop();
                value = new Owned;
                value.text = "second";
                assert(value.text == "second");
                value.drop();
            }''')
        for condition in ('true', 'false'):
            run('fn release(bool condition) { let mut values : int64[] = new[2]; if (condition) { values.drop(); } values.drop(); values = new[3]; values[2] = 7; assert(values[2] == 7); values.drop(); } fn main() { release(' + condition + '); }')
        run('let mut calls : int64 = 0; struct Counter { }; impl Counter { fn drop() -> int64 { calls++; return calls; } }; fn main() { let mut value : Counter; assert(value.drop() == 1); assert(value.drop() == 2); }')
        run('let mut calls : int64 = 0; fn index() -> int64 { calls++; return 0; } struct Holder { List<int64> values; }; fn main() { let mut owner : Holder; owner.values.push(1); owner.values.drop(); owner.values = [2]; assert(owner.values[0] == 2); List<int64> values[1]; values[index()].drop(); assert(calls == 1); values[0] = [3]; }')
        run('fn main() { let mut values : int64[] = new[2]; values.drop(); println("{}", values[0]); }', False, 'LEP1205')
        run('let mut closes : int64 = 0; let mut drops : int64 = 0; struct CloseOnly  { } impl Closeable for CloseOnly {}; impl CloseOnly { fn close() { closes++; } }; struct Resource  { } impl Closeable for Resource {} impl Drop for Resource {}; impl Resource { fn close() { closes++; } fn drop() { drops++; } }; struct Parent  { CloseOnly child; } impl Drop for Parent {}; impl Parent { fn drop() { drops++; } }; fn closeValue(bool condition) { let mut value : CloseOnly; if (condition) { value.close(); } value.drop(); } fn dropValue(bool condition) { let mut value : Resource; if (condition) { value.close(); } value.drop(); value.drop(); } fn main() { closeValue(true); closeValue(false); dropValue(true); dropValue(false); { let mut value : Parent; value.drop(); } assert(closes == 5 && drops == 3); }')
        run('fn main() { let mut p : int64 &mut = new int64; delete p; }', False)
        run('fn main() { let mut p : int64 &mut = new int64; drop p; }', False)
        run('struct Resource  { } impl Closeable for Resource {}; impl Resource { fn close() {} }; struct Owner { Resource child; }; fn dispose(Owner &const owner) { owner.child.drop(); } fn main() {}', False)
        run('struct Item  { int64 value; } impl Drop for Item {}; impl Item { fn drop() {} }; fn main() { let mut source : Item &mut = new Item; source.value = 7; let mut result : Item = move(source); source.drop(); assert(result.value == 7); }')
        run('fn main() { let mut source : int64 &mut = new int64; let take = fn move[source]() { source }; source.drop(); }', False, 'LEP1205')
        run('fn main() { std::core::sweep(); }', False)
        print(f'[通过] {sequence} 项临时字符串、重复释放、跨调用检查和分支清理回归', flush=True)


if __name__ == '__main__':
    main()
