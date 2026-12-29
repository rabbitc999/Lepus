"""验证 unsafe 权限隔离、原始槽位状态和资源所有权，覆盖 VM 与 LLVM BUILD。"""
from compiler_path import compiler_path
from project_temp import tempfile
from pathlib import Path
import argparse
import os
import subprocess

ROOT = Path(__file__).resolve().parents[1]

RESOURCE = 'import std::memory;\nint64 closed = 0;\nstruct Owned {\n    String text;\n    int64 id; } impl Closeable for Owned {}; impl Owned {\n    fn close() { closed = closed + 1; self.id = 0; }\n};\nfn main() {\n    std::core::RawStorage<Owned> slots = std::core::RawStorage<Owned>::allocate(20);\n    assert(closed == 0);\n    Owned value;\n    value.id = 7; value.text = "resource";\n    unsafe {\n        std::core::initAt<Owned>(slots.pointer(0), move(value));\n        assert(closed == 0);\n        std::core::relocateNonOverlapping<Owned>(slots.pointer(10), slots.pointer(0), 1);\n        assert(closed == 0);\n        Owned moved = std::core::takeAt<Owned>(slots.pointer(10));\n        assert(moved.text == "resource" && moved.id == 7 && closed == 0);\n        std::core::initAt<Owned>(slots.pointer(3), move(moved));\n        assert(closed == 0);\n    }\n    slots.close();\n    assert(closed == 1);\n    println("raw resource OK");\n}\n'


def main():
    """对静态拒绝检查诊断，对运行时失败检查槽位错误并保留日志。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--lepus', type=Path, default=compiler_path())
    parser.add_argument('--aot', action='store_true')
    parser.add_argument('--case', action='append', default=[], help='按名称选择个例，可重复指定')
    args = parser.parse_args()
    compiler = args.lepus.resolve()
    work = Path(tempfile.mkdtemp(prefix='unsafe-storage-'))
    env = dict(os.environ)
    env.setdefault('LEPUS_LLVM_CLANG', str(ROOT / 'build/dependencies/llvm/toolchain/bin/clang.exe') if os.name == 'nt' else 'clang')

    def invoke(command, label):
        """保存原始诊断及状态。"""
        result = subprocess.run(list(map(str, command)), cwd=ROOT, env=env,
                                capture_output=True, text=True, encoding='utf-8', timeout=600)
        (work / (label + '.log')).write_text(f'exit={result.returncode}\n' + result.stdout + result.stderr, encoding='utf-8')
        return result

    negatives = {
        'call': 'unsafe fn raw() -> int64 {return 7;}fn main() {println("{}",raw());}',
        'function_value': 'unsafe fn raw() -> int64 {return 7;}fn main() {unsafe{int64 fn() f=raw;}}',
        'closure': 'unsafe fn raw() -> int64 {return 7;}fn main() {unsafe{let f=fn () -> int64 {return raw();};}}',
        'layout': 'fn main() {println("{}",__rawSize(int64));}',
        'integer_pointer': 'fn main() {int64 &mut p=(int64 &mut)16;}',
        'native_call': 'import std::memory;\nfn main() {std::core::__rawStorage(4,0u,0,0,0,1);}',
        'bare_dereference': 'import std::memory;\nfn main() {std::core::BarePtr<int64> p;std::core::dereference<int64>(p);}',
        'bare_cast': 'fn main() {BarePtr<int64> p;BarePtr<uint8> q=p.castTo<uint8>();}',
        'bare_copy': 'import std::memory;\nfn main() {std::core::BarePtr<uint8> p;std::core::memcpy<uint8,uint8>(p,p,0);}',
        'bare_set': 'import std::memory;\nfn main() {std::core::BarePtr<uint8> p;std::core::memset<uint8>(p,(uint8)0,0);}',
        'reference_copy': 'fn main() {int64 x=0;int64 y=1;std::core::memcpy(&x,&y,8);}',
        'legacy_abi': 'abi "none.dll" {fn f(int32 x) -> int32 ;}fn main() {}',
        'abi_mode': '@Native("invalid","none.dll","f")fn f(int32 x) -> int32 ;fn main() {}',
        'empty_export': '@Export("")fn f(int32 x) -> int32 {return x;}fn main() {}',
        'duplicate_export': '@Export("same")fn f(int32 x) -> int32 {return x;}@Export("same")fn g(int32 x) -> int32 {return x;}fn main() {}',
    }
    for name, source in negatives.items():
        if args.case and name not in args.case:
            continue
        path = work / (name + '.lep')
        path.write_text(source, encoding='utf-8')
        result = invoke([compiler, 'check', path], name)
        assert result.returncode != 0 and result.returncode not in (-1073741819, 3221225477), (name, result)
        assert result.stdout or result.stderr, name
    positive = [('resource', RESOURCE, 'raw resource OK\n'),
                ('raw_storage', (ROOT / 'example/samples/raw_storage.lep').read_text(encoding='utf-8'), 'raw storage OK\n'),
                ('raw_pointer', (ROOT / 'example/samples/raw_pointer.lep').read_text(encoding='utf-8'), 'raw pointer OK\n'),
                ('raw_containers', (ROOT / 'tests/fixtures/unsafe_storage/raw_containers.lep').read_text(encoding='utf-8') + '\n' + (ROOT / 'tests/fixtures/unsafe_storage/raw_containers_check.lep').read_text(encoding='utf-8'), 'raw containers OK\n'),
                ('raw_resources', (ROOT / 'tests/fixtures/unsafe_storage/raw_containers.lep').read_text(encoding='utf-8') + '\n' + (ROOT / 'tests/fixtures/unsafe_storage/raw_resources_check.lep').read_text(encoding='utf-8'), 'raw resource containers OK\n'),
                ('string', (ROOT / 'tests/fixtures/unsafe_storage/bootstrap_string.lep').read_text(encoding='utf-8') + '\n' + (ROOT / 'tests/fixtures/unsafe_storage/bootstrap_string_check.lep').read_text(encoding='utf-8'), 'bootstrap String OK\n'),
                ('string_assignment_regression', 'fn main() {String text="aaa";String needle="b";int64 sum=0;int64 i=0;while(i<32){sum=sum+text.indexOf(needle);i=i+1;}assert(sum==0-32);println("String assignment OK");}', 'String assignment OK\n')]
    failures = {
        'uninitialized': 'std::core::readAt<int64>(slots.pointer(0));',
        'double_init': 'std::core::initAt<int64>(slots.pointer(0),1);std::core::initAt<int64>(slots.pointer(0),2);',
        'double_take': 'std::core::initAt<int64>(slots.pointer(0),1);std::core::takeAt<int64>(slots.pointer(0));std::core::takeAt<int64>(slots.pointer(0));',
        'bounds': 'std::core::readAt<int64>(slots.pointer(2));',
        'overlap': 'std::core::initAt<int64>(slots.pointer(0),1);std::core::relocateNonOverlapping<int64>(slots.pointer(0),slots.pointer(0),1);',
        'stale': 'std::core::RawPtr<int64> p=slots.pointer(0);slots.close();std::core::readAt<int64>(p);',
        'byte_overlap': 'std::core::BarePtr<int64> p=std::core::barePointer<int64>(slots.pointer(0));std::core::memcpy<int64,int64>(p,p,1);',
        'byte_partial_overlap': 'std::core::BarePtr<int64> p=std::core::barePointer<int64>(slots.pointer(0));std::core::memcpy<int64,int64>(p+1,p,9);',
        'byte_bounds': 'std::core::BarePtr<int64> p=std::core::barePointer<int64>(slots.pointer(0));std::core::memset<int64>(p,(uint8)0,17);',
        'byte_negative': 'std::core::BarePtr<int64> p;std::core::memset<int64>(p,(uint8)0,0-1);',
        'byte_source_bounds': 'std::core::BarePtr<int64> p=std::core::barePointer<int64>(slots.pointer(0));std::core::RawStorage<int64> fresh=std::core::RawStorage<int64>::allocate(4);std::core::memcpy<int64,int64>(std::core::barePointer<int64>(fresh.pointer(0)),p,17);',
        'byte_stale': 'std::core::BarePtr<int64> p=std::core::barePointer<int64>(slots.pointer(0));slots.close();std::core::memset<int64>(p,(uint8)0,1);',
        'byte_stale_after_allocation': 'let p=barePointer(slots.pointer(0)).castTo<uint8>()+1;slots.close();let fresh=RawStorage<int64>::allocate(2);memset(p,(uint8)0,1);fresh.close();',
        'deref_stale_after_allocation': 'let p=barePointer(slots.pointer(0));slots.close();let fresh=RawStorage<int64>::allocate(2);int64 &mut value=dereference(p);*value=1;fresh.close();',
        'deref_one_past': 'let p=barePointer(slots.pointer(2));int64 &mut value=dereference(p);*value=1;',
        'distance_other_allocation': 'let fresh=RawStorage<int64>::allocate(2);println("{}",barePointer(slots.pointer(0))-barePointer(fresh.pointer(0)));',
    }
    scoped_conflict = '''RawStorage<int64> slots;
fn conflict(int64 &mut value) {
    unsafe { takeAt(slots.pointer(0)); }
}
fn main() {
    slots = RawStorage<int64>::allocate(1);
    int64 index = 0;
    unsafe { initAt(slots.pointer(0), 42); withBorrowAt(slots.pointer(index), conflict); }
    slots.close();
}
'''
    source_failures = {'scoped_borrow_conflict': scoped_conflict}
    known = set(negatives) | set(failures) | set(source_failures) | {name for name, _, _ in positive}
    assert set(args.case) <= known, set(args.case) - known
    for backend in (['run', 'build'] if args.aot else ['run']):
        for name, source, expected in positive:
            if args.case and name not in args.case:
                continue
            path = work / (name + '.lep')
            path.write_text(source, encoding='utf-8')
            target = work / (name + '-' + backend)
            result = invoke([compiler, backend, path, '--quiet', '--out', target], name + '-' + backend + '-build')
            assert result.returncode == 0, (name, backend, result)
            if backend == 'build':
                result = invoke([str(target) + ('.exe' if os.name == 'nt' else '')], name + '-aot-run')
            assert result.returncode == 0 and result.stdout == expected and not result.stderr, (name, backend, result)
        wrapped = {name: 'import std::memory;\nfn main() {std::core::RawStorage<int64> slots=std::core::RawStorage<int64>::allocate(2);unsafe{' + operation + '}}' for name, operation in failures.items()}
        for name, source in (wrapped | source_failures).items():
            if args.case and name not in args.case:
                continue
            path = work / ('failure-' + name + '.lep')
            path.write_text(source, encoding='utf-8')
            target = work / ('failure-' + name + '-' + backend)
            result = invoke([compiler, backend, path, '--quiet', '--out', target], 'failure-' + name + '-' + backend + '-build')
            if backend == 'build':
                assert result.returncode == 0, result
                result = invoke([str(target) + ('.exe' if os.name == 'nt' else '')], 'failure-' + name + '-aot-run')
            assert result.returncode != 0 and any(message in result.stderr for message in ('原始', '裸指针', 'assert', 'memcpy')), (name, backend, result)
    print('unsafe storage checks passed; logs:', work)


if __name__ == '__main__':
    main()
