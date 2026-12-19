"""验证借用控制流中的释放、移动、分支、循环及多诊断。"""
from compiler_path import compiler_path
import argparse
import json
import os
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]
WORK = ROOT / "tmp/borrow-flow-tests"
PREFIX = 'struct S {int64 value; } impl Drop for S {}; impl S {fn drop() {}};struct B{S left;S right;};fn identity(S &mut p) -> S &mut {return p;}struct View{S left;S right; }; impl View {fn leftRef() -> S &mut {return &self.left;}fn rightRef() -> S &mut {let mut r : S &mut=&self.right;return r;}fn from(S &mut p) -> S &mut {return p;}fn deadLeft() -> S &mut {if(false){return &self.left;}return &self.right;}fn earlyRight(bool flag) -> S &mut {if(flag){return &self.right;}let mut p : S &mut=&self.left;p=&self.right;return p;}fn shadowRight() -> S &mut {let mut p : S &mut=&self.right;{let mut p : S &mut=&self.left;}return p;}fn assignedRight() -> S &mut {let mut p : S &mut=&self.left;{p=&self.right;}return p;}fn fresh() -> S &mut {let mut p : S &mut = new S;return p;}};fn forwardFn(int64 fn() callback) -> fn () -> int64 {return callback;}struct FnHolder{int64 fn() callback;};struct RefHolder{S &mut ptr;};'


def main():
    """每个用例独立编译，保证诊断来自目标路径。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--lepus", type=Path, default=compiler_path())
    compiler = parser.parse_args().lepus.resolve()
    WORK.mkdir(parents=True, exist_ok=True)
    rejected = {
        "closure_field": "let mut s : S;let mut h : FnHolder;h.callback=fn () -> int64 {s.value};let copied=h;s.drop();let mut x : int64=copied.callback();",
        "closure_owned_field_reference": "let mut p : S &mut=new S;let mut h : RefHolder;h.ptr=&*p;let mut f=fn copy[h] () -> int64 {h.ptr.value};p.drop();let mut x : int64=f();",
        "closure_builtin_move": "let mut s : S;let mut f=fn () -> int64 {s.value};let g=move f;s.drop();let mut x : int64=g();",
        "closure_destructure": "let mut s : S;let mut f=fn () -> int64 {s.value};let(g,n)=(f,1);s.drop();let mut x : int64=g();",
        "closure_returned_argument": "let mut s : S;let mut f=fn () -> int64 {s.value};let g=forwardFn(f);s.drop();let mut x : int64=g();",
        "closure_argument_move": "let mut s : S;let mut f=fn (S taken) -> int64 {s.value};let mut x : int64=f(move s);",
        "closure_enum_return": "let mut s : S;let mut f=fn () -> int64 {s.value};let holder=Option<int64 fn()>::Value(f);let g=holder.unwrap();s.drop();let mut x : int64=g();",
        "closure_callee_deleted_by_argument": "let mut s : S;let mut f=fn (int64 ignored) -> int64 {s.value};let mut x : int64=f(loop{f.drop();yield 1;});",
        "closure_drop": "let mut s : S;let mut f=fn () -> int64 {s.value};s.drop();let mut x : int64=f();",
        "closure_move": "let mut s : S;let mut f=fn () -> int64 {s.value};let mut taken : S=move s;let mut x : int64=f();",
        "closure_free": "let mut p : S &mut=new S;let mut f=fn () -> int64 {p.value};p.drop();let mut x : int64=f();",
        "closure_copy": "let mut s : S;let mut f=fn () -> int64 {s.value};let g=f;s.drop();let mut x : int64=g();",
        "closure_assignment": "let mut s : S;let mut f=fn () -> int64 {s.value};let g=fn () -> int64 {1};g=f;s.drop();let mut x : int64=g();",
        "closure_tuple": "let mut s : S;let mut f=fn () -> int64 {s.value};let pair=(f,1);s.drop();let mut x : int64=pair[0]();",
        "closure_tuple_copy": "let mut s : S;let mut f=fn () -> int64 {s.value};let pair=(f,1);let copied=pair;s.drop();let mut x : int64=copied[0]();",
        "closure_owned_reference": "let mut p : S &mut=new S;let mut f=fn copy[p] () -> int64 {p.value};p.drop();let mut x : int64=f();",
        "closure_owned_nested": "let mut s : S;let mut f=fn () -> int64 {s.value};let g=fn copy[f] () -> int64 {f()};s.drop();let mut x : int64=g();",
        "closure_branch": "let mut s : S;let mut f=fn () -> int64 {s.value};if(flag){s.drop();}let mut x : int64=f();",
        "closure_loop": "let mut s : S;let mut f=fn () -> int64 {s.value};while(flag){let mut x : int64=f();s.drop();}",
        "named_break_moved_after": "let mut s : S;outer:loop{loop{let mut taken : S=move s;break outer;};}let mut x : int64=s.value;",
        "named_while_break_moved_after": "let mut s : S;outer:loop{while(true){let mut taken : S=move s;break outer;}}let mut x : int64=s.value;",
        "break_duplicate_move": 'let result=loop{let mut source : String="x";yield (source,source);};',
        "capture_float_write": "let mut a : float32=1;let mut f=fn move () -> float32 {a};a=2;",
        "capture_float_read": "let mut a : float32=1;let mut f=fn move () -> float32 {a};let mut x : float32=a;",
        "capture_reference_rebind": "let mut n : int64=1;let mut r : int64 &mut=&n;let mut f=fn move[r] () -> int64 {r};r=&n;",
        "numeric_move": "let mut a : int64=42;let mut b : int64=move a;a=0;std::core::assert(a==0 && b==42);",
        "reinitialize": "let mut a : S;let mut taken : S=move a;a=taken;let mut x : int64=a.value;",
        "method_field": "let mut v : View;let mut p : S &mut=v.leftRef();let mut taken : S=move v.left;let mut x : int64=p.value;",
        "method_parameter": "let mut v : View;let mut p : S &mut = new S;let mut q : S &mut=v.from(p);p.drop();let mut x : int64=q.value;",
        "method_heap": "let mut v : View &mut = new View;let mut p : S &mut=v.leftRef();v.drop();let mut x : int64=p.value;",
        "option_payload": "let mut p : S &mut = new S;let mut opt : Option<S &mut>=Option<S &mut>::Value(p);let mut q : S &mut=opt.unwrap();p.drop();let mut x : int64=q.value;",
        "array_alias": "let mut data : int64[]=new[2];let mut p : int64 &mut=&data[0];data.drop();let mut x : int64=*p;",
        "old_alias": "let mut p : S &mut = new S;let mut q : S &mut=p;p.drop();p = new nS;let mut x : int64=q.value;p.drop();",
        "returned_alias": "let mut p : S &mut = new S;let mut q : S &mut=identity(p);p.drop();let mut x : int64=q.value;",
        "direct_free": "let mut p : S &mut = new S;p.drop();let mut x : int64=p.value;",
        "alias_free": "let mut p : S &mut = new S;let mut q : S &mut=p;p.drop();let mut x : int64=q.value;",
        "branch_free": "let mut p : S &mut = new S;if(flag){p.drop();}let mut x : int64=p.value;",
        "loop_free": "let mut p : S &mut = new S;while(flag){let mut x : int64=p.value;p.drop();}",
        "do_free": 'let mut p : S &mut = new S;{ let mut lepusLoopFirst1 : bool = true; while (lepusLoopFirst1 || (flag)) { lepusLoopFirst1 = false;let mut x : int64=p.value;p.drop(); } }',
        "break_free": "let mut p : S &mut = new S;while(flag){p.drop();break;}let mut x : int64=p.value;",
        "continue_free": "let mut p : S &mut = new S;while(flag){p.drop();continue;}let mut x : int64=p.value;",
        "move_alias": "let mut s : S;let mut q : S &mut=&s;let mut taken : S=move s;let mut x : int64=q.value;",
        "move_branch": "let mut s : S;if(flag){let mut taken : S=move s;}let mut x : int64=s.value;",
        "drop_read": "let mut s : S;s.drop();let mut x : int64=s.value;",
        "write_freed": "let mut p : S &mut = new S;p.drop();p.value=1;",
    }
    accepted = {
        "closure_other_deleted_by_argument": "let mut s : S;let mut other=fn () -> int64 {1};let mut f=fn (int64 ignored) -> int64 {s.value};let mut x : int64=f(loop{other.drop();yield 1;});",
        "closure_owned_argument_move": "let mut s : S;let mut f=fn copy[s] (S taken) -> int64 {s.value};let mut x : int64=f(move s);",
        "closure_last_use": "let mut s : S;let mut f=fn () -> int64 {s.value};let mut x : int64=f();s.drop();",
        "closure_owned_copy": "let mut s : S;let mut f=fn copy[s] () -> int64 {s.value};s.drop();let mut x : int64=f();",
        "closure_owned_move": "let mut s : S;let mut f=fn move[s] () -> int64 {s.value};let mut x : int64=f();",
        "closure_replaced": "let mut s : S;let mut f=fn () -> int64 {s.value};f=fn () -> int64 {1};s.drop();let mut x : int64=f();",
        "closure_dead_branch": "let mut s : S;let mut f=fn () -> int64 {s.value};if(false){s.drop();}let mut x : int64=f();",
        "named_break_skips_read": "let mut s : S;outer:loop{loop{let mut taken : S=move s;break outer;};let mut x : int64=s.value;}",
        "named_while_break_skips_read": "let mut s : S;outer:loop{while(true){let mut taken : S=move s;break outer;}let mut x : int64=s.value;}",
        "break_external_copy": "let mut source : S;let mut value : S=loop{yield (source);};let mut x : int64=source.value;",
        "break_value_loop_escape": "let mut value : S={loop{let mut source : S;while(true){yield (source);}let mut x : int64=source.value;};};",
        "break_destructure_reentry": '{\n    let mut i : int64=0;\n    while (i<3) {\nlet mut value : String=loop{let(text,n)=("x",1);yield (text);};\n        i++;\n    }\n}',
        "capture_float_redeclare": "let mut a : float32=1;let mut f=fn move () -> float32 {a};let mut a : float32=2;std::core::assert(f()==1 && a==2);",
        "capture_new_type": "let mut a : float32=1;let mut f=fn move () -> float32 {a};let mut a : int64=2;std::core::assert(f()==1 && a==2);",
        "method_scoped_shadow": "let mut v : View;let mut p : S &mut=v.shadowRight();let mut taken : S=move v.left;let mut x : int64=p.value;",
        "method_scoped_assignment": "let mut v : View;let mut p : S &mut=v.assignedRight();let mut taken : S=move v.left;let mut x : int64=p.value;",
        "method_dead_return": "let mut v : View;let mut p : S &mut=v.deadLeft();let mut taken : S=move v.left;let mut x : int64=p.value;",
        "method_early_return": "let mut v : View;let mut p : S &mut=v.earlyRight(flag);let mut taken : S=move v.left;let mut x : int64=p.value;",
        "method_disjoint": "let mut v : View;let mut p : S &mut=v.rightRef();let mut taken : S=move v.left;let mut x : int64=p.value;",
        "method_fresh_loop": "let mut v : View;while(flag){let mut p : S &mut=v.fresh();p.value=1;p.drop();}",
        "double_delete": "let mut p : S &mut = new S;p.drop();p.drop();",
        "double_drop": "let mut s : S;s.drop();s.drop();",
        "last_use": "let mut p : S &mut = new S;let mut q : S &mut=p;q.value=1;let mut x : int64=q.value;p.drop();",
        "independent": "let mut p : S &mut = new S;let mut q : S &mut = new S;p.drop();q.value=1;q.drop();",
        "branch_return": "let mut p : S &mut = new S;if(flag){p.drop();return;}let mut x : int64=p.value;p.drop();",
        "branch_rebind": "let mut a : S;let mut b : S;let mut q : S &mut=&a;if(flag){q=&b;}else{q=&b;}let mut taken : S=move a;let mut x : int64=q.value;",
        "dead_loop": "let mut p : S &mut = new S;while(false){p.drop();}let mut x : int64=p.value;p.drop();",
        "dead_if": "let mut p : S &mut = new S;if(false){p.drop();}let mut x : int64=p.value;p.drop();",
        "short_circuit": "let mut s : S;let mut taken : S=move s;let mut value : bool=false && s.value==0;",
        "moved_heap_delete": "let mut p : S &mut = new S;let mut taken : S=move p;p.drop();",
        "redeclare": "let mut a : S;let mut taken : S=move a;let mut a : S;let mut x : int64=a.value;",
        "redeclare_both_branches": "let mut a : S;if(flag){let mut taken : S=move a;}else{let mut taken : S=move a;}let mut a : S;let mut x : int64=a.value;",
        "redeclare_return": "let mut a : S;if(flag){return;}else{let mut taken : S=move a;}let mut a : S;let mut x : int64=a.value;",
        "redeclare_alias_move": "let mut a : S;let mut p : S &mut=&a;let mut taken : S=move p;let mut a : S;let mut x : int64=a.value;",
        "redeclare_scalar": "let mut a : int64=42;let mut b : int64=move a;let mut a : int64=7;",
        "shadow": "let mut a : S;let mut taken : S=move a;{let mut a : S;let mut x : int64=a.value;}",
        "array_loop": "while(flag){let mut data : int64[]=new[2];data[0]=1;data.drop();}",
        "heap_loop": "while(flag){let mut p : S &mut = new S;p.value=1;p.drop();}",
        "heap_reallocate": "let mut p : S &mut = new S;p.drop();p = new nS;p.value=1;p.drop();",
        "fresh_loop": "while(flag){let mut s : S;let mut taken : S=move s;}",
        "disjoint_field": "let mut b : B;let mut taken : S=move b.left;let mut x : int64=b.right.value;",
    }
    env = dict(os.environ, LEPUS_LANG="zh")
    for reject, cases in ((True, rejected), (False, accepted)):
        for name, body in cases.items():
            path = WORK / (name + ".lep")
            path.write_text(PREFIX + "fn test(bool flag) {" + body + "}fn main() {}\n", encoding="utf-8")
            result = subprocess.run([str(compiler), "--diagnostics=json", str(path)], cwd=ROOT,
                                    env=env, capture_output=True, encoding="utf-8", timeout=120)
            assert bool(result.returncode) == reject, (name, result.returncode, result.stdout, result.stderr)
            payload = json.loads(result.stdout)
            if reject:
                assert any(d["code"] == "LEP1205" for d in payload["diagnostics"]), (name, payload)
            else:
                assert not payload["diagnostics"], (name, payload)
    path = WORK / "multiple.lep"
    path.write_text(PREFIX + "fn test() {\nlet mut p : S &mut = new nS;p.drop();\nlet mut a : int64=p.value;\nlet mut b : int64=p.value;\n}fn main() {}\n", encoding="utf-8")
    result = subprocess.run([str(compiler), "--diagnostics=json", str(path)], cwd=ROOT, env=env,
                            capture_output=True, encoding="utf-8", timeout=120)
    diagnostics = json.loads(result.stdout)["diagnostics"]
    assert result.returncode and len(diagnostics) == 2, (result, diagnostics)
    assert {item["span"]["line"] for item in diagnostics} == {3, 4}, diagnostics
    for storage, expected in (("local", ["LEP1214"]), ("globalValue", [])):
        path = WORK / f"static_replay_{storage}.lep"
        path.write_text(
            "@StaticSource(slot)\nfn install(int64 &const slot) {}\n"
            "fn identity<T>(T value) -> T { return value; }\n"
            "let mut globalValue : int64 = 1;\n"
            f"fn main() {{ let mut local : int64 = 1; install(&{storage}); assert(identity(local) == 1); }}\n",
            encoding="utf-8",
        )
        result = subprocess.run([str(compiler), "--diagnostics=json", str(path)], cwd=ROOT, env=env,
                                capture_output=True, encoding="utf-8", timeout=120)
        assert bool(result.returncode) == bool(expected), (storage, result)
        diagnostics = json.loads(result.stdout)["diagnostics"]
        assert [item["code"] for item in diagnostics] == expected, result.stdout
    path = WORK / "static_two_sites.lep"
    path.write_text(
        "@StaticSource(slot)\nfn install(int64 &const slot) {}\n"
        "fn main() {\n    let mut local : int64 = 1;\n    install(&local);\n    install(&local);\n}\n",
        encoding="utf-8",
    )
    result = subprocess.run([str(compiler), "--diagnostics=json", str(path)], cwd=ROOT, env=env,
                            capture_output=True, encoding="utf-8", timeout=120)
    diagnostics = json.loads(result.stdout)["diagnostics"]
    assert result.returncode and [(item["code"], item["span"]["line"]) for item in diagnostics] == [
        ("LEP1214", 5), ("LEP1214", 6)
    ], diagnostics
    method_prefix = (
        'struct Payload { int64 value; } impl Drop for Payload {}; impl Payload { fn drop() {} } '
        "struct Selector { }; impl Selector { static fn first(Payload &const a, Payload &const b) -> Payload &const { return a; } }\n"
    )
    method_cases = (
        ("static_local_escape", "fn bad(Payload &const outer) -> Payload &const {let mut local : Payload;return Selector::first(&local,outer);} fn main() {}", ["LEP1204"]),
        ("static_unused_local", "fn good(Payload &const outer) -> Payload &const {let mut local : Payload;return Selector::first(outer,&local);} fn main() {}", []),
        ("static_moved_source", "fn main() {let mut x : Payload;let mut y : Payload;Payload &const ref=Selector::first(&x,&y);let mut moved : Payload=move x;assert(ref.value==0);}", ["LEP1205"]),
        ("static_moved_unused", "fn main() {let mut x : Payload;let mut y : Payload;Payload &const ref=Selector::first(&x,&y);let mut moved : Payload=move y;assert(ref.value==0);}", []),
    )
    for name, body, expected in method_cases:
        path = WORK / f"{name}.lep"
        path.write_text(method_prefix + body + "\n", encoding="utf-8")
        result = subprocess.run([str(compiler), "--diagnostics=json", str(path)], cwd=ROOT, env=env,
                                capture_output=True, encoding="utf-8", timeout=120)
        assert bool(result.returncode) == bool(expected), (name, result)
        diagnostics = json.loads(result.stdout)["diagnostics"]
        assert [item["code"] for item in diagnostics] == expected, (name, diagnostics)
    print(f"借用控制流：{len(rejected)} 项拒绝、{len(accepted)} 项允许、多诊断通过")


if __name__ == "__main__":
    main()
