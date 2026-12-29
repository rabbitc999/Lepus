"""验证不可复制资源的 Result 交接、借用和 VM 行为。"""
from compiler_path import compiler_path
import argparse
from pathlib import Path
import subprocess
from project_temp import tempfile
def main():
    """在临时目录中检查资源成功、错误分支与复制拒绝诊断。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--lepus', default=compiler_path())
    options = parser.parse_args()
    compiler = str(Path(options.lepus).resolve())
    with tempfile.TemporaryDirectory(prefix='lepus-opcode-resource-') as directory:
        root = Path(directory)
        source = root / 'resource.lep'
        data = (root / 'roundtrip.txt').as_posix()
        # 发行版裁剪移除了 std::io 的 FileStream/fileWrite/readAllText 与 std::process 的
        # 读写包装；File/Process opcode 及其 print/println 成员仍在 core。本测试保留
        # 不可复制资源在数组、字段、Result、Option 中的交接与借用语义验证。
        source.write_text('fn failOwned(File owned) -> Result<int64,File> {\n    return Result<int64,File>::Fail(move owned);\n}\nfn propagateOwned(File owned) -> Result<int64,File> {\n    int64 value = failOwned(move owned)?;\n    return Result<int64,File>::Ok(value);\n}\nstruct FileOwner { File handle; File other; };\nfn main() {\n    String base = "' + data + '";\n    {\n        File handles[1];\n        File original = File::new(base + ".array-a", "w");\n        handles[0] = move original;\n        assert(handles[0].print("first") == 5);\n        handles[0] = File::new(base + ".array-b", "w");\n        assert(handles[0].print("second") == 6);\n        Process processes[1];\n        Process process = Process::new("echo array-process");\n        processes[0] = move process;\n    }\n    {\n        FileOwner owner;\n        owner.other = File::new(base + ".field-other", "w");\n        assert(owner.other.print("other") == 5);\n        owner.handle = File::new(base + ".field-a", "w");\n        assert(owner.handle.print("first") == 5);\n        owner.handle = File::new(base + ".field-b", "w");\n        assert(owner.handle.print("second") == 6);\n    }\n    File failure = File::new(base + ".error", "w");\n    File errorOwner = propagateOwned(move failure).takeError();\n    assert(errorOwner.print("error") == 5);\n    File optional = File::new(base + ".option", "w");\n    Option<File> pending = Option<File>::Value(move optional);\n    File optionOwner = pending.take();\n    assert(optionOwner.print("option") == 6);\n    Process process = Process::new("echo opaque-process");\n    println("resource ownership OK");\n    return;\n}\n', encoding='utf-8')

        def run(command):
            """保留原始诊断，并在运行失败时停止测试。"""
            result = subprocess.run(command, capture_output=True, encoding='utf-8', errors='replace', timeout=300)
            assert result.returncode == 0 and '提示：程序结束时' not in result.stderr, result.stdout + result.stderr
            return result.stdout

        def vm(path):
            """让每个 VM 用例使用独立产物，允许与其他专项并行运行。"""
            return run([compiler, 'run', str(path), 'out', str(root / (path.stem + '.vm'))])
        assert 'resource ownership OK' in vm(source)
        # 原 move_opcode / opcode_number_temporaries / opcode_members 三个 fixture 依赖
        # 已删的大数内建类型与反射能力，随裁剪移除；保留不依赖它们的借用载荷用例。
        borrowed = Path(__file__).resolve().parent / 'fixtures/take_borrowed_payload.lep'
        assert 'borrowed take ok' in vm(borrowed)
        for expression in ['File value = File::new("unused","r"); File copy = value;', 'Process first; Process second = first;']:
            source.write_text('fn main() { ' + expression + ' return; }', encoding='utf-8')
            result = subprocess.run([compiler, '--check', str(source)], capture_output=True, encoding='utf-8', errors='replace', timeout=60)
            assert result.returncode != 0 and '复制' in result.stdout + result.stderr, result.stdout + result.stderr
    print('opcode resources: ownership transfer, borrowed calls and copy rejection passed')
if __name__ == '__main__':
    main()
