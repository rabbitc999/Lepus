"""检查 Copy<T> 的签名、泛型约束和不可复制资源边界。"""
from pathlib import Path
import argparse
import os
import subprocess
from compiler_path import compiler_path
from project_temp import tempfile

ROOT = Path(__file__).resolve().parents[1]
REJECTED = {
    'missing_method': 'struct Missing {int64 value;} impl Copy<Missing> for Missing {}; fn main() {Missing value;}',
    'wrong_result': 'struct Wrong { } impl Copy<Wrong> for Wrong {}; impl Wrong {fn copy() -> int64 {return 0;}}; fn main() {Wrong value;}',
    'noncopyable': 'struct Resource { } impl Closeable for Resource {} impl Copy<Resource> for Resource {}; impl Resource {fn close() {} fn copy() -> Resource {return self;}}; fn main() {Resource value;Resource duplicate=value.copy();}',
    'missing_constraint': 'struct Plain{int64 value;}; fn duplicate<T:Copy<T>>(T &const value) -> T {return value.copy();} fn main() {Plain value;Plain other=duplicate(&value);}',
    'closeable_fresh_copy': 'struct Resource { } impl Closeable for Resource {} impl Copy<Resource> for Resource {}; impl Resource {fn close() {} fn copy() -> Resource {Resource fresh;return fresh;}}; fn main() {}',
    'closeable_inherited_copy': 'trait Duplicable:Copy<Resource>{}; struct Resource { } impl Closeable for Resource {} impl Duplicable for Resource {}; impl Resource {fn close() {} fn copy() -> Resource {Resource fresh;return fresh;}}; fn main() {}',
    'opcode_copy': '@MoveOnly opcode Unique{new=__std_bint_from_int;drop=__std_bint_drop;}; impl Unique : Copy<Unique> = externalCopy; fn main() {}',
    'opcode_inherited_copy': '@MoveOnly opcode Unique{new=__std_bint_from_int;drop=__std_bint_drop;}; trait Duplicable:Copy<Unique>{}; impl Unique:Duplicable=externalCopy; fn main() {}',
}


def main():
    """复制接口不会为资源绕过现有语义检查，也不按方法名字隐式满足约束。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--lepus', type=Path, default=compiler_path())
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix='copy-interface-') as directory:
        for name, source in REJECTED.items():
            path = Path(directory) / (name + '.lep')
            path.write_text(source + '\n', encoding='utf-8')
            result = subprocess.run([str(args.lepus.resolve()), 'check', str(path)], cwd=ROOT,
                                    env=dict(os.environ, LEPUS_LANG='zh'), capture_output=True,
                                    text=True, encoding='utf-8', timeout=120)
            assert result.returncode != 0, (name, '非法复制实现被接受')
            assert 'Syntax error' not in result.stderr and '语法错误' not in result.stderr, (
                name, result.stdout, result.stderr)
            if name in ('noncopyable', 'closeable_fresh_copy', 'closeable_inherited_copy', 'opcode_copy', 'opcode_inherited_copy'):
                assert 'Copy<T> 与 @MoveOnly 不能同时使用' in result.stdout + result.stderr, (
                    name, result.stdout, result.stderr)
            print(name + ': 语义拒绝通过', flush=True)


if __name__ == '__main__':
    main()
