"""通过 VM 验证泛型闭包的类型推导、特化、捕获状态与结构体成员。"""
from compiler_path import compiler_path
import argparse
from pathlib import Path
import subprocess
from project_temp import tempfile
def main():
    """运行成功用例并要求非法的类型推导、特化与借用使用被编译器拒绝。"""
    parser = argparse.ArgumentParser()
    parser.add_argument('--lepus', type=Path, default=compiler_path())
    compiler = parser.parse_args().lepus.resolve()
    accepted = {
        'identity': ('''fn main() {
            let f = fn<T>(T x) { x };
            assert(f(3) == 3);
            assert(f("hello") == "hello");
            assert(f<int64>(4) == 4);

        }''', ''),
        'specialization': ('''fn main() {
            let f = fn<T, U>(T x, U y) { 1 };
            f<T, int64> = fn(T x, int64 y) { 2 };
            f<int64, int64> = fn(int64 x, int64 y) { 3 };
            assert(f(true, false) == 1);
            assert(f(true, 2) == 2);
            assert(f(1, 2) == 3);

        }''', ''),
        'shared_capture': ('''fn main() {
            let mut state : int64 = 0;
            let f = fn<T> copy[state](T x) {
                state += 1;
                return state;
            };
            f<int64> = fn(int64 x) {
                state += 10;
                return state;
            };
            assert(f(true) == 1);
            assert(f(2) == 11);
            assert(f("x") == 12);
            assert(state == 0);
            let g = f;
            assert(g(3) == 22);
            assert(f(false) == 13);

        }''', ''),
        'member': ('''struct S {
            let f = fn<T>(T x) { x };
            f<int64> = fn(int64 x) { x + 1 };
        };
        fn main() {
            let mut s : S;
            assert(s.f(2) == 3);
            assert(s.f<String>("member") == "member");
            let mut other : S = s;
            assert(other.f(true));

        }''', ''),
        'generic_parameter': ('''fn apply<F>(F f) -> int64 { return f(3); }
        struct Box<F> { F value; };
        fn boxed<F>(F f) -> int64 {
            let mut box : Box<F>;
            box.value = f;
            return box.value(5);
        }
        fn main() {
            let f = fn<T>(T x) { x + 1 };
            assert(apply(f) == 4);
            assert(boxed(f) == 6);
            let plain = fn (int64 x) -> int64 { x * 2 };
            assert(apply(plain) == 6);

        }''', ''),
        'borrow': ('''fn main() {
            let mut state : int64 = 1;
            let f = fn<T> mut[state](T x) {
                state += 1;
                return state;
            };
            assert(f(true) == 2);
            assert(f(3) == 3);
            assert(state == 3);

        }''', ''),
    }
    accepted.update({
        'full_resolves_overlap': ('''fn main() {
            let f = fn<T, U>(T x, U y) { 0 };
            f<T, int64> = fn(T x, int64 y) { 1 };
            f<int64, U> = fn(int64 x, U y) { 2 };
            f<int64, int64> = fn(int64 x, int64 y) { 3 };
            assert(f(1, 2) == 3);

        }''', ''),
        'member_capture': ('''let mut initial : int64 = 4;
        struct S {
            let f = fn<T> copy[initial](T x) {
                initial += 1;
                return initial;
            };
        };
        fn main() {
            let mut initial : int64 = 99;
            let mut first : S;
            let mut second : S;
            assert(first.f(1) == 5);
            assert(first.f(true) == 6);
            assert(second.f(1) == 5);
            assert(initial == 99);

        }''', ''),
        'void': ('''fn main() {
            let mut count : int64 = 0;
            let f = fn<T> mut[count](T x) { count += 1; };
            f(1);
            f(true);
            assert(count == 2);

        }''', ''),
        'generic_reference': ('''fn apply<F>(F &const f) -> int64 { return f(3); }
        fn main() {
            let mut offset : int64 = 2;
            let f = fn<T> copy[offset](T x) { x + offset };
            assert(apply(&f) == 5);

        }''', ''),
    })
    accepted.update({
        'outer_struct': ('''struct S<T> {
            let f = fn<U>(T value, U ignored) { value };
        };
        fn main() {
            let mut numbers : S<int64>;
            let mut text : S<String>;
            assert(numbers.f(7, true) == 7);
            assert(text.f("outer", 1) == "outer");

        }''', ''),
        'outer_function': ('''fn make<T>(T value) -> _ {
            let callback = fn<U> copy[value](U ignored) { value };
            return callback;
        }
        fn main() {
            let number = make(7);
            let text = make("outer");
            assert(number(true) == 7);
            assert(text(1) == "outer");

        }''', ''),
        'generic_explicit_call': ('''fn apply<F>(F operation) -> int64 { return operation<int64>(3); }
        fn main() {
            let f = fn<T>(T value) { value + 1 };
            assert(apply(f) == 4);

        }''', ''),
        'specialization_parameter_shadow': ('''fn main() {
            let mut state : int64 = 5;
            let f = fn<T> copy[state](T value) { state + 1 };
            f<int64> = fn(int64 state) { state + 2 };
            assert(f(true) == 6);
            assert(f(3) == 5);

        }''', ''),
    })
    accepted.update({
        'comments': ('''fn main() {
            let f = fn</* type */ T>(T x) {
                x // retain the return expression
            };
            assert(f(3) == 3);
            let g = f;
            assert(g<int64>(4) == 4);

        }''', ''),
        'default_type': ('''fn main() {
            let f = fn<T, U = int64>(T x) { cast<U>(x) };
            assert(f(3) == 3);

        }''', ''),
        'mutable_reference': ('''fn main() {
            let f = fn<T>(T &mut value) {
                value += 1;
                return value;
            };
            let mut value : int64 = 1;
            assert(f(&value) == 2);
            assert(value == 2);

        }''', ''),
    })
    accepted.update({
        'typed_struct': ('struct A<T> { T fn(T, int32) a; int32 fn(T, int32) b; };\nfn add(int32 x, int32 c) -> int32 { return x + c; }\nfn mul(int32 x, int32 c) -> int32 { return x * c; }\nfn main() { let mut x : A<int32>; x.a = add; x.b = mul; println("{} {}", x.a(3, 4), x.b(3, 4)); return; }', '7 12'),
        'typed_local': ('fn A<T>(int32 c) -> int32 { T fn(T, int32) a; int32 fn(T, int32) b; a = fn(T x, int32 y) { x + cast<T>(y) }; b = fn (T x, int32 y) -> int32 { cast<int32>(x) * y }; println("{} {}", a(cast<T>(3), c), b(cast<T>(3), c)); return 0; } fn main() { let mut c : int32 = 4; let __boom = A<int32>(c); }', '7 12'),
        'typed_enum_payload': ('enum A<T> { Pair(T fn(T, int32) a, int32 fn(T, int32) b) };\nfn add(int32 x, int32 c) -> int32 { return x + c; }\nfn mul(int32 x, int32 c) -> int32 { return x * c; }\nfn main() { let mut x : A<int32> = A<int32>::Pair(add, mul); match(x) { Pair(a, b) => { println("{} {}", a(3, 4), b(3, 4)); } } return; }', '7 12'),
        'typed_opcode': ('opcode A { new=std::core::__bootStringNew; drop=std::core::__bootStringDrop; copy=std::core::__bootStringCopy; int32 fn(int32, int32) a; int32 fn(int32, int32) b; };\nfn add(int32 x, int32 c) -> int32 { return x + c; }\nfn mul(int32 x, int32 c) -> int32 { return x * c; }\nfn main() { let mut x : A; x.a = add; x.b = mul; println("{} {}", x.a(3, 4), x.b(3, 4)); return; }', '7 12'),
        'typed_struct_capture': ('struct A<T> { T fn(T, int32) a; int32 fn(T, int32) b; };\nfn main() { let mut state : int32 = 10; let mut x : A<int32>; x.a = fn copy (int32 v, int32 c) -> int32 { state += c; return v + state; }; let copied = x; let mut v : int32 = 3; let mut four : int32 = 4; let mut one : int32 = 1; println("{} {} {}", x.a(v, four), copied.a(v, one), x.a(v, one)); return; }', '17 14 18'),
        'typed_opcode_capture': ('opcode A { new=std::core::__bootStringNew; drop=std::core::__bootStringDrop; copy=std::core::__bootStringCopy; int32 fn(int32, int32) a; int32 fn(int32, int32) b; };\nfn main() { let mut state : int32 = 10; let mut x : A = A::new(); x.a = fn copy (int32 v, int32 c) -> int32 { state += c; return v + state; }; let copied = x; let mut v : int32 = 3; let mut four : int32 = 4; let mut one : int32 = 1; println("{} {} {}", x.a(v, four), copied.a(v, one), x.a(v, one)); return; }', '17 14 18'),
    })
    rejected = {
        'duplicate': '''fn main() {
            let f = fn<T>(T x) { x };
            f<int64> = fn(int64 x) { x };
            f<int64> = fn(int64 x) { x + 1 };
        }''',
        'ambiguous': '''fn main() {
            let f = fn<T, U>(T x, U y) { 0 };
            f<T, int64> = fn(T x, int64 y) { 1 };
            f<int64, U> = fn(int64 x, U y) { 2 };
            f(1, 2);
        }''',
        'conflicting_inference': '''fn main() {
            let f = fn<T>(T x, T y) { x };
            f(1, true);
        }''',
        'missing_parameter': '''fn main() {
            let f = fn<T, U>(T x) { x };
            f(1);
        }''',
        'moved_source': '''fn main() {
            let mut text : String = "captured";
            let f = fn<T>(T x) { text.len() };
            let owner = fn move[text] () -> String { text };
            f(1);
        }''',
    }
    rejected['explicit_moved_source'] = rejected['moved_source'].replace('f(1);', 'f<int64>(1);')
    rejected['readonly_capture'] = '''fn main() {
        let mut state : int64 = 0;
        let f = fn<T>(T value) { state += 1; return state; };
        f(1);
    }'''
    rejected.update({
        'typed_enum_members': 'enum A<T> { Empty, Some(T item); T fn(T, int32) a; int32 fn(T, int32) b; };\nfn add(int32 x, int32 c) -> int32 { return x + c; }\nfn mul(int32 x, int32 c) -> int32 { return x * c; }\nfn main() { let mut x : A<int32> = A<int32>::Empty; x.a = add; x.b = mul; println("{} {}", x.a(3, 4), x.b(3, 4)); return; }',
        'typed_opcode_generic': 'opcode A<T> { new=std::core::__bootStringNew; drop=std::core::__bootStringDrop; copy=std::core::__bootStringCopy; T fn(T, int32) a; int32 fn(T, int32) b; };\nfn add(int32 x, int32 c) -> int32 { return x + c; }\nfn mul(int32 x, int32 c) -> int32 { return x * c; }\nfn main() { let mut x : A<int32>; x.a = add; x.b = mul; println("{} {}", x.a(3, 4), x.b(3, 4)); return; }',
    })
    with tempfile.TemporaryDirectory(prefix='lepus-generic-closures-') as directory:
        work = Path(directory)
        for name, (source, output) in accepted.items():
            path = work / f'{name}.lep'
            path.write_text(source, encoding='utf-8')
            result = subprocess.run([str(compiler), 'run', str(path), '--out', str(work / name)],
                                    capture_output=True, text=True, encoding='utf-8', errors='replace')
            assert result.returncode == 0, (name, result.stdout, result.stderr)
            assert result.stdout.strip() == output, (name, result.stdout)
        for name, source in rejected.items():
            path = work / f'{name}.lep'
            path.write_text(source, encoding='utf-8')
            result = subprocess.run([str(compiler), str(path), '--check'],
                                    capture_output=True, text=True, encoding='utf-8', errors='replace')
            assert result.returncode == 1, (name, result.stdout, result.stderr)
    print(f'泛型闭包：{len(accepted)} 个 VM 用例、{len(rejected)} 个拒绝用例通过。')


if __name__ == '__main__':
    main()
