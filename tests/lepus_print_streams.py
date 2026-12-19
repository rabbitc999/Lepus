"""仅通过 VM 核验标准错误流、文件格式化打印及写入失败。"""
from compiler_path import compiler_path
import argparse
import os
from pathlib import Path
import subprocess
from project_temp import tempfile
def main():
    """分别捕获 stdout、stderr 和文件字节，验证格式与资源错误互不混淆。"""
    parser = argparse.ArgumentParser()
    parser.add_argument('--lepus', type=Path, default=compiler_path())
    parser.add_argument('--vm', type=Path)
    options = parser.parse_args()
    compiler = options.lepus.resolve()
    with tempfile.TemporaryDirectory(prefix='lepus-print-streams-') as folder:
        work = Path(folder)
        sequence = 0

        def run(source, success=True):
            """在独立工作目录运行源码，并保留失败诊断。"""
            nonlocal sequence
            sequence += 1
            path = work / f'case_{sequence}.lep'
            path.write_text(source, encoding='utf-8')
            result = subprocess.run([str(compiler), 'run', str(path), '--out', str(work / f'out_{sequence}')],
                                    cwd=work, capture_output=True, encoding='utf-8', errors='replace',
                                    env=dict(os.environ, LEPUS_LANG='zh'), timeout=120)
            assert (result.returncode == 0) == success, (result.returncode, result.stdout, result.stderr)
            return result

        result = run('''fn main() {
            print("stdout");
            assert(eprint("err={2:x}:{1:2F}", 1.25, 255) == 0);
            std::core::eprintln(" 中文 {{}} {}", 7);
            String literal = "{unchanged}";
            eprint(literal);
            eprintln();
            println(" done");
        }''')
        assert result.stdout == 'stdout done\n', result.stdout
        assert result.stderr == 'err=ff:1.25 中文 {} 7\n{unchanged}\n', result.stderr
        if options.vm:
            prefix = work / 'standalone'
            emitted = subprocess.run([str(compiler), 'svmb', str(work / 'case_1.lep'), '--out', str(prefix)],
                                     cwd=work, capture_output=True, encoding='utf-8', timeout=120)
            assert emitted.returncode == 0, emitted.stdout + emitted.stderr
            standalone = subprocess.run([str(options.vm.resolve()), 'run', str(prefix.with_suffix('.svmb')),
                                         '--data', str(prefix.with_suffix('.data.bin')),
                                         '--layout', str(prefix.with_suffix('.layout'))],
                                        cwd=work, capture_output=True, encoding='utf-8', timeout=120)
            assert standalone.returncode == 0, standalone.stdout + standalone.stderr
            assert standalone.stdout.partition('\n\n;')[0] == result.stdout.rstrip('\n'), standalone.stdout
            assert standalone.stderr == result.stderr, standalone.stderr

        # 发行版裁剪后 std::io 的 FileStream/fileOpen/readAllText 等包装移除；
        # File opcode 及其 print/println 成员方法仍属 core，保留文件格式化写入验证。
        result = run('''fn main() {
            File stream = File::new("stream.txt", "wb");
            assert(stream.print("{}:{:x}", 12, 255) == 5);
            assert(stream.println(" {}", "中文") == 8);
            assert(stream.println() == 1);
            String literal = "{raw}";
            assert(stream.print(literal) == 5);
        }''')
        assert not result.stdout and not result.stderr, (result.stdout, result.stderr)
        assert (work / 'stream.txt').read_bytes() == '12:ff 中文\n\n{raw}'.encode('utf-8')

        result = run('''fn main() {
            File raw = File::new("raw.txt", "wb");
            assert(raw.print("{:X}", 255) == 2);
            assert(raw.println(" {}", 7) == 3);
            assert(raw.print("{{}}{}", 9) == 3);
            assert(raw.println() == 1);
        }''')
        assert not result.stdout and not result.stderr, (result.stdout, result.stderr)
        assert (work / 'raw.txt').read_bytes() == b'FF 7\n{}9\n'

        result = run('''fn eprint(int64 value) -> int64 { return value + 2; }
        fn filePrint(int64 value) -> int64 { return value + 4; }
        struct Printer { }; impl Printer { fn print(int64 value) -> int64 { return value + 3; } };
        fn main() { Printer item; assert(eprint(4) == 6); assert(item.print(4) == 7); assert(filePrint(4) == 8); }''')
        assert not result.stdout and not result.stderr
        result = run('''fn main() {
            let filePrint = fn(int64 value) { value + 4 };
            let filePrintln = fn(int64 value) { value + 5 };
            let eprintln = fn(int64 value) { value + 6 };
            assert(filePrint(1) == 5);
            assert(filePrintln(1) == 6);
            assert(eprintln(1) == 7);
        }''')
        assert not result.stdout and not result.stderr
        result = run('''fn main() {
            let filePrint = fn<T>(T value) { value };
            let eprint = fn<T>(T value) { value };
            assert(filePrint(5) == 5);
            assert(eprint("value") == "value");
        }''')
        assert not result.stdout and not result.stderr
        for source, reason in [
            ('fn main() { std::core::__std_eprint("private"); }', 'inline 函数'),
            ('fn main() { std::core::__std_eprintln("private"); }', 'inline 函数'),
            ('fn main() { eprintln("{}", 1, 2); }', '没有被占位符用到'),
            ('fn main() { File s = File::new("bad.txt", "wb"); s.print("{:bad}", 1); }', '格式仅支持'),
        ]:
            result = run(source, success=False)
            assert reason in result.stderr and not result.stdout, result.stderr
    print('VM 打印流：stdout/stderr 分离、格式化与 File 格式化写入通过。')


if __name__ == '__main__':
    main()
