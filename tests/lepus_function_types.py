"""验证匿名 fn 类型、旧词法删除、组合语法及原生执行。"""
from compiler_path import compiler_path
from pathlib import Path
import argparse
import os
import subprocess
ROOT = Path(__file__).resolve().parents[1]
WORK = ROOT / 'build/lepus-function-types'
EXE = '.exe' if os.name == 'nt' else ''

def execute(*args, environment=None):
    """执行工具并捕获输出，固定中文诊断便于回归比较。"""
    env = dict(os.environ, LEPUS_LANG='zh')
    env.update(environment or {})
    return subprocess.run([str(x) for x in args], cwd=ROOT, env=env, capture_output=True, encoding='utf-8', errors='replace', timeout=240)

def main():
    """验证声明、嵌套签名、泛型推导、引用及不兼容代码的拒绝。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--lepus', type=Path, default=compiler_path())
    sdk = ROOT / 'build/dependencies/llvm/static-sdk'
    static = os.name == 'nt' and (sdk / 'bin/g++.exe').is_file()
    parser.add_argument('--build-root', type=Path, default=ROOT / ('build/llvm-static-gcc16' if static else 'build'))
    parser.add_argument('--cxx')
    parser.add_argument('--sysroot', type=Path)
    args = parser.parse_args()
    compiler = args.lepus.resolve()
    WORK.mkdir(parents=True, exist_ok=True)
    unit = WORK / ('unit' + EXE)
    build = args.build_root.resolve()
    use_sdk = static and build == (ROOT / 'build/llvm-static-gcc16').resolve()
    cxx = args.cxx or (str(sdk / 'bin/g++.exe') if use_sdk else 'g++')
    if Path(cxx).resolve().parent == (sdk / 'bin').resolve():
        args.sysroot = args.sysroot or sdk
    libraries = [build / path for path in ('lepus-frontend/libparser.a',
                 'lepus-runtime/libast.a', 'lepus-ircode-aot-core/libstackvm.a',
                 'lepus-host-records/librecords.a', 'lepus-runtime/libpreprocess.a')]
    system = ['-static', '-lwinhttp'] if os.name == 'nt' else []
    result = execute(cxx, *(['--sysroot=' + args.sysroot.resolve().as_posix()] if args.sysroot else []),
                     '-std=c++17', '-O3', '-pthread', '-ffunction-sections', '-fdata-sections',
                     '-DLEPUS_CUSTOM_ALLOCATOR=1', '-DLEPUS_WITH_REFLECTION=1', '-DRUNTIME_WITH_REFLECTION=1',
                     '-DRUNTIME_BUILD_ONLY=1',
                     '-I' + str(ROOT), '-I' + str(ROOT / 'source'), '-I' + str(ROOT / 'library'),
                     '-I' + str(ROOT / 'source/preprocess'), ROOT / 'tests/lepus_function_types_test.cpp',
                     '-Wl,--gc-sections', '-Wl,--start-group', *libraries, '-Wl,--end-group', *system, '-o', unit,
                     environment={'PATH': str(Path(cxx).resolve().parent) + os.pathsep + os.environ.get('PATH', '')})
    assert result.returncode == 0, result.stderr
    result = execute(unit)
    assert result.returncode == 0 and result.stdout == 'function type unit tests OK\n' and (not result.stderr), result
    source = WORK / 'combinations.lep'
    source.write_text('\n\nstruct Holder<T> { T value; };\nstruct Handler { int64 fn(int64) callback; };\nstruct CallbackFactoryHolder<T> { (T fn(T)) fn(T fn(T),T) factory; };\nenum Action { Empty, Run(int64 fn(int64) callback); };\nfn add(int64 value) -> int64 { return value + 1; }\nfn fptr(int64 value) -> int64 { return value + 2; }\nstruct fptrdef { int64 value; };\nfn apply(int64 fn(int64) callback, int64 value) -> int64 { return callback(value); }\nfn applyGeneric<T>(T fn(T) callback, T value) -> T { return callback(value); }\nfn identity<T>(T value) -> T { return value; }\nfn chooseCallback<T>(T fn(T) callback,T value) -> T fn(T) { callback(value);return callback; }\nfn invokeFactory<T>((T fn(T)) fn(T fn(T),T) factory,T fn(T) callback,T value) -> T {\n    T fn(T) selected=factory(callback,value);return selected(value);\n}\nfn decorate(String value) -> String { return value+"!"; }\nfn borrowCallback((int64 fn(int64)) &const operation,int64 value) -> int64 {return operation(value);}\nfn makeGeneric<T>(T &mut bias) -> T fn(T) { return fn(T value) { value + bias }; }\nfn make(int64 &mut bias) -> int64 fn(int64) { return fn(int64 value) { value + bias }; }\nfn nested(int64 fn(int64 fn(int64), int64) callback) -> int64 { return callback(add, 7); }\nfn borrow(int64 &const value) -> int64 &const { return value; }\nfn sum(int64... values) -> int64 { int64 total=0; for(int64 x in values){total=total+x;} return total; }\nfn numbers() -> int64[] {int64 values[]=new[2];values[0]=7;values[1]=8;return values;}\nfn main() {\n    let composeCallbacks = fn (int64 fn(int64) a, int64 fn(int64) b) -> (int64 fn(int64)) {\n        fn copy (int64 x) -> int64 { a(b(x)) }\n    };\n    let composed = composeCallbacks(add, fptr);\n    assert(composed(5) == 8);\n    let composedCopy = composed;\n    assert(composedCopy(7) == 10);\n    let inferredComposition = composeCallbacks(fn(x){x*5},fn(x){x-1});\n    assert(inferredComposition(5) == 20);\n    (int64 fn(int64)) fn(int64 fn(int64),int64) nestedFactory=chooseCallback<int64>;\n    assert(nestedFactory(add,41)(9)==10);\n    assert(invokeFactory<int64>(nestedFactory,add,9)==10);\n    assert(invokeFactory(nestedFactory,add,9)==10);\n    let inferredCallback=chooseCallback(add,9);assert(inferredCallback(9)==10);\n    CallbackFactoryHolder<int64> factoryHolder;factoryHolder.factory=chooseCallback<int64>;\n    assert(factoryHolder.factory(add,41)(9)==10);\n    Holder<(int64 fn(int64)) fn(int64 fn(int64),int64)> compoundHolder;\n    compoundHolder.value=nestedFactory;assert(compoundHolder.value(add,41)(9)==10);\n    (String fn(String)) fn(String fn(String),String) textFactory=chooseCallback<String>;\n    assert(invokeFactory(textFactory,decorate,"ok")=="ok!");\n    (int64[]) fn() factory=numbers;let returnedArray=factory();assert(returnedArray[0]==7&&returnedArray[1]==8);\n    int64 bias10=10,bias20=20,bias30=30,bias40=40,bias50=50,bias60=60,bias70=70,bias80=80,bias85=85,bias90=90,bias95=95;\n    int64 fn(int64,int64) combine=fn (int64 left,int64 right) -> int64 {left+right};\n    assert(combine(2,3)==5);\n    void fn() noOperation=fn () -> void {};noOperation();\n    int64 fn(int64) callback = add;\n    assert(callback(4)==5 && apply(callback,5)==6);\n    assert(nested(apply)==8 && applyGeneric(fn(x){x+3},4)==7);\n    let higher=fn(int64 fn(int64) operation,int64 x){operation(x)};\n    assert(higher(add,8)==9);\n    let captured=make(&bias10); assert(captured(3)==13);\n    let inferred=identity(captured); assert(inferred(3)==13);\n    let specialized=makeGeneric<int64>(&bias20); assert(specialized(2)==22);\n    Handler handler; handler.callback=captured; assert(handler.callback(5)==15);\n    int64 fn(int64) table[2]; table[0]=add;table[1]=captured;\n    assert(table[0](1)==2 && table[1](1)==11);\n    int64 fn(int64) dynamic[]=new[2]; dynamic[0]=make(&bias90);dynamic[1]=add;\n    assert(dynamic[0](2)==92 && dynamic[1](2)==3);\n    Holder<int64 fn(int64)> box; box.value=make(&bias30); assert(box.value(2)==32);\n    List<int64 fn(int64)> callbacks; callbacks.push(make(&bias40)); callbacks.push(add);\n    assert(callbacks[0](2)==42 && callbacks[1](2)==3);\n    Map<int64,int64 fn(int64)> dispatch; dispatch.put(1,make(&bias50));\n    assert(dispatch[1](2)==52 && make(&bias60)(3)==63);\n    bool skipped=false && make(&bias70)(2)==72; assert(!skipped);\n    Option<int64 fn(int64)> optional=Option<int64 fn(int64)>::Value(captured);\n    let extracted=optional.unwrap(); assert(extracted(4)==14);\n    Action action=Action::Run(captured); Action copy=action;\n    match(copy){Action::Run(operation)=>{assert(operation(8)==18);} Action::Empty=>{assert(false);}}\n    (int64 fn(int64),String) pair=(captured,"ok");\n    let first=pair[0]; assert(first(6)==16 && pair[1]=="ok");\n    int64 value=9;\n    int64 & fn(int64 &) reader=borrow;\n    int64 &const read=reader(&value); assert(read==9);\n    (int64 fn(int64)) &mut writable=&callback;\n    (int64 fn(int64)) & readonly=&callback;\n    writable=make(&bias80); assert(callback(3)==83 && readonly(4)==84);\n    int64 fn(int64) snapshot=readonly;\n    writable=add; assert(callback(3)==4 && snapshot(3)==83);\n    assert(borrowCallback(&callback,5)==6);\n    writable=make(&bias85);\n    List<(int64 fn(int64)) &const> borrowedFunctions; borrowedFunctions.push(&callback);\n    assert(borrowedFunctions[0](5)==90 && callback(1)==86);\n    (int64 fn(int64)) &mut arrayReference=&table[0];arrayReference=make(&bias95);\n    assert(table[0](2)==97);\n    int64 fn(int64...) variadic=sum; assert(variadic(1,2,3)==6);\n    fptrdef ordinary; ordinary.value=12; int64 fptrdef=3;\n    assert(fptr(2)==4 && ordinary.value==12 && fptrdef==3);\n    assert(__typeTag(String fn(String))==__typeTag(std::core::String fn(std::core::String)));\n    assert(__typeTag(int64 fn(int64))==__typeTag(int64 fn(int64)));\n    assert(std::core::intIter(1,4).map(captured).fold(0,fn(acc,x){acc+x})==36);\n    std::core::println("function types OK"); return;\n}\n', encoding='utf-8')
    expected = 'function types OK\n'
    for backend in ('run',):
        target = WORK / (backend + EXE)
        result = execute(compiler, backend, source, '--out', target)
        assert result.returncode == 0, (backend, result.stderr)
        assert result.returncode == 0 and result.stdout == expected and (not result.stderr), result
    for name, text in {'legacy-function': 'fn main() {fn(int64)->int64 f;}', 'legacy-typed-lambda': 'fn main() {let f=fn(int64 x)->int64{x+1};let __boom = f(1);}', 'legacy-inferred-lambda': 'fn main() {let f=fn(x)->let{x+1};let __boom = f(1);}', 'legacy-nested-function': 'struct Box<T>{T value;};Box<fn(int64)->int64> value;fn main() {}'}.items():
        legacy = WORK / (name + '.lep')
        legacy.write_text(text, encoding='utf-8')
        result = execute(compiler, '--check', legacy)
        assert result.returncode != 0, (name, result)
    errors = {'composition_parameter_escape': 'fn bad() {let combine=fn (int64 fn(int64) a,int64 fn(int64) b) -> (int64 fn(int64)) {fn (int64 x) -> int64 {a(b(x))}};}', 'nested_factory_signature': 'fn add(int64 x) -> int64 {return x+1;}fn choose(int64 fn(int64) callback,int64 value) -> int64 fn(int64) {return callback;}(float64 fn(float64)) fn(int64 fn(int64),int64) bad=choose;', 'old_declaration': 'fptr callback(int64 value) -> int64;', 'old_alias': 'fptrdef Callback(int64 value) -> int64;', 'named_parameter': 'int64 fn(int64 value) callback;', 'missing_arrow': 'fn(int64) int64 callback;', 'missing_return': 'callback fn(int64);', 'variadic_not_last': 'int64 fn(int64..., int64) callback;', 'signature_mismatch': 'fn add(int64 x) -> int64 {return x;} int64 fn(float64) callback=add;', 'parameter_signature': 'fn add(int64 x) -> int64 {return x;} fn apply(int64 fn(float64) callback) -> int64 {return 0;} fn bad() -> int64 {return apply(add);}', 'return_signature': 'fn add(int64 x) -> int64 {return x;} fn bad() -> int64 fn(float64) {return add;}', 'field_signature': 'fn add(int64 x) -> int64 {return x;} struct S{int64 fn(float64) callback;}; fn bad() {S s;s.callback=add;}', 'variadic_signature': 'fn add(int64 x) -> int64 {return x;} int64 fn(int64...) callback=add;', 'readonly_function_reference': 'fn add(int64 x) -> int64 {return x;} fn bad() {int64 fn(int64) callback=add;(int64 fn(int64)) &const ref=&callback;ref=add;}', 'function_reference_escape': 'fn add(int64 x) -> int64 {return x;} fn bad() -> (int64 fn(int64)) &const {int64 fn(int64) callback=add;return &callback;}', 'function_reference_uninitialized': 'fn bad() {(int64 fn(int64)) &mut reference;}', 'wrong_argument': 'fn add(int64 x) -> int64 {return x;} fn bad() -> int64 {int64 fn(int64) callback=add;return callback(true);}', 'const_to_mut': 'fn borrow(int64 &const x) -> int64 &const {return x;} int64 &mut fn(int64 &mut) callback=borrow;'}
    for name, code in errors.items():
        invalid = WORK / (name + '.lep')
        invalid.write_text(code + '\nfn main() {return;}\n', encoding='utf-8')
        result = execute(compiler, '--check', invalid)
        assert result.returncode != 0 and result.stderr, (name, result)
if __name__ == '__main__':
    main()
