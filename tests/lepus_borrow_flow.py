"""验证借用控制流中的释放、移动、分支、循环及多诊断。"""
from compiler_path import compiler_path
import argparse
import json
import os
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]
WORK = ROOT / "tmp/borrow-flow-tests"
PREFIX = "struct S:Drop{int64 value;void drop(){}};struct B{S left;S right;};S mut& identity(S mut& p){return p;}struct View{S left;S right;S mut& leftRef(){return &self.left;}S mut& rightRef(){S mut& r=&self.right;return r;}S mut& from(S mut& p){return p;}S mut& deadLeft(){if(false){return &self.left;}return &self.right;}S mut& earlyRight(bool flag){if(flag){return &self.right;}S mut& p=&self.left;p=&self.right;return p;}S mut& shadowRight(){S mut& p=&self.right;{S mut& p=&self.left;}return p;}S mut& assignedRight(){S mut& p=&self.left;{p=&self.right;}return p;}S mut& fresh(){S mut& p = new S;return p;}};int64 fn() forwardFn(int64 fn() callback){return callback;}struct FnHolder{int64 fn() callback;};struct RefHolder{S mut& ptr;};"


def main():
    """每个用例独立编译，保证诊断来自目标路径。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--lepus", type=Path, default=compiler_path())
    compiler = parser.parse_args().lepus.resolve()
    WORK.mkdir(parents=True, exist_ok=True)
    rejected = {
        "closure_field": "S s;FnHolder h;h.callback=int64 fn(){s.value};let copied=h;s.drop();int64 x=copied.callback();",
        "closure_owned_field_reference": "S mut& p=new S;RefHolder h;h.ptr=&*p;let f=int64 fn copy[h](){h.ptr.value};p.drop();int64 x=f();",
        "closure_builtin_move": "S s;let f=int64 fn(){s.value};let g=move f;s.drop();int64 x=g();",
        "closure_destructure": "S s;let f=int64 fn(){s.value};let(g,n)=(f,1);s.drop();int64 x=g();",
        "closure_returned_argument": "S s;let f=int64 fn(){s.value};let g=forwardFn(f);s.drop();int64 x=g();",
        "closure_argument_move": "S s;let f=int64 fn(S taken){s.value};int64 x=f(move s);",
        "closure_enum_return": "S s;let f=int64 fn(){s.value};let holder=Option<int64 fn()>::Value(f);let g=holder.unwrap();s.drop();int64 x=g();",
        "closure_callee_deleted_by_argument": "S s;let f=int64 fn(int64 ignored){s.value};int64 x=f(loop{f.drop();yield 1;});",
        "closure_drop": "S s;let f=int64 fn(){s.value};s.drop();int64 x=f();",
        "closure_move": "S s;let f=int64 fn(){s.value};S taken=move s;int64 x=f();",
        "closure_free": "S mut& p=new S;let f=int64 fn(){p.value};p.drop();int64 x=f();",
        "closure_copy": "S s;let f=int64 fn(){s.value};let g=f;s.drop();int64 x=g();",
        "closure_assignment": "S s;let f=int64 fn(){s.value};let g=int64 fn(){1};g=f;s.drop();int64 x=g();",
        "closure_tuple": "S s;let f=int64 fn(){s.value};let pair=(f,1);s.drop();int64 x=pair[0]();",
        "closure_tuple_copy": "S s;let f=int64 fn(){s.value};let pair=(f,1);let copied=pair;s.drop();int64 x=copied[0]();",
        "closure_owned_reference": "S mut& p=new S;let f=int64 fn copy[p](){p.value};p.drop();int64 x=f();",
        "closure_owned_nested": "S s;let f=int64 fn(){s.value};let g=int64 fn copy[f](){f()};s.drop();int64 x=g();",
        "closure_branch": "S s;let f=int64 fn(){s.value};if(flag){s.drop();}int64 x=f();",
        "closure_loop": "S s;let f=int64 fn(){s.value};while(flag){int64 x=f();s.drop();}",
        "named_break_moved_after": "S s;outer:loop{loop{S taken=move s;break outer;};}int64 x=s.value;",
        "named_while_break_moved_after": "S s;outer:loop{while(true){S taken=move s;break outer;}}int64 x=s.value;",
        "break_duplicate_move": 'let result=loop{String source="x";yield (source,source);};',
        "capture_float_write": "float32 a=1;let f=float32 fn move(){a};a=2;",
        "capture_float_read": "float32 a=1;let f=float32 fn move(){a};float32 x=a;",
        "capture_reference_rebind": "int64 n=1;int64 mut& r=&n;let f=int64 fn move[r](){r};r=&n;",
        "numeric_move": "int64 a=42;int64 b=move a;a=0;std::core::assert(a==0 && b==42);",
        "reinitialize": "S a;S taken=move a;a=taken;int64 x=a.value;",
        "method_field": "View v;S mut& p=v.leftRef();S taken=move v.left;int64 x=p.value;",
        "method_parameter": "View v;S mut& p = new S;S mut& q=v.from(p);p.drop();int64 x=q.value;",
        "method_heap": "View mut& v = new View;S mut& p=v.leftRef();v.drop();int64 x=p.value;",
        "option_payload": "S mut& p = new S;Option<S mut&> opt=Option<S mut&>::Value(p);S mut& q=opt.unwrap();p.drop();int64 x=q.value;",
        "array_alias": "int64 data[]=new[2];int64 mut& p=&data[0];data.drop();int64 x=*p;",
        "old_alias": "S mut& p = new S;S mut& q=p;p.drop();p = new nS;int64 x=q.value;p.drop();",
        "returned_alias": "S mut& p = new S;S mut& q=identity(p);p.drop();int64 x=q.value;",
        "direct_free": "S mut& p = new S;p.drop();int64 x=p.value;",
        "alias_free": "S mut& p = new S;S mut& q=p;p.drop();int64 x=q.value;",
        "branch_free": "S mut& p = new S;if(flag){p.drop();}int64 x=p.value;",
        "loop_free": "S mut& p = new S;while(flag){int64 x=p.value;p.drop();}",
        "do_free": 'S mut& p = new S;{ bool lepusLoopFirst1 = true; while (lepusLoopFirst1 || (flag)) { lepusLoopFirst1 = false;int64 x=p.value;p.drop(); } }',
        "break_free": "S mut& p = new S;while(flag){p.drop();break;}int64 x=p.value;",
        "continue_free": "S mut& p = new S;while(flag){p.drop();continue;}int64 x=p.value;",
        "move_alias": "S s;S mut& q=&s;S taken=move s;int64 x=q.value;",
        "move_branch": "S s;if(flag){S taken=move s;}int64 x=s.value;",
        "drop_read": "S s;s.drop();int64 x=s.value;",
        "write_freed": "S mut& p = new S;p.drop();p.value=1;",
    }
    accepted = {
        "closure_other_deleted_by_argument": "S s;let other=int64 fn(){1};let f=int64 fn(int64 ignored){s.value};int64 x=f(loop{other.drop();yield 1;});",
        "closure_owned_argument_move": "S s;let f=int64 fn copy[s](S taken){s.value};int64 x=f(move s);",
        "closure_last_use": "S s;let f=int64 fn(){s.value};int64 x=f();s.drop();",
        "closure_owned_copy": "S s;let f=int64 fn copy[s](){s.value};s.drop();int64 x=f();",
        "closure_owned_move": "S s;let f=int64 fn move[s](){s.value};int64 x=f();",
        "closure_replaced": "S s;let f=int64 fn(){s.value};f=int64 fn(){1};s.drop();int64 x=f();",
        "closure_dead_branch": "S s;let f=int64 fn(){s.value};if(false){s.drop();}int64 x=f();",
        "named_break_skips_read": "S s;outer:loop{loop{S taken=move s;break outer;};int64 x=s.value;}",
        "named_while_break_skips_read": "S s;outer:loop{while(true){S taken=move s;break outer;}int64 x=s.value;}",
        "break_external_copy": "S source;S value=loop{yield (source);};int64 x=source.value;",
        "break_value_loop_escape": "S value={loop{S source;while(true){yield (source);}int64 x=source.value;};};",
        "break_destructure_reentry": '{\n    int64 i=0;\n    while (i<3) {\nString value=loop{let(text,n)=("x",1);yield (text);};\n        i++;\n    }\n}',
        "capture_float_redeclare": "float32 a=1;let f=float32 fn move(){a};float32 a=2;std::core::assert(f()==1 && a==2);",
        "capture_new_type": "float32 a=1;let f=float32 fn move(){a};int64 a=2;std::core::assert(f()==1 && a==2);",
        "method_scoped_shadow": "View v;S mut& p=v.shadowRight();S taken=move v.left;int64 x=p.value;",
        "method_scoped_assignment": "View v;S mut& p=v.assignedRight();S taken=move v.left;int64 x=p.value;",
        "method_dead_return": "View v;S mut& p=v.deadLeft();S taken=move v.left;int64 x=p.value;",
        "method_early_return": "View v;S mut& p=v.earlyRight(flag);S taken=move v.left;int64 x=p.value;",
        "method_disjoint": "View v;S mut& p=v.rightRef();S taken=move v.left;int64 x=p.value;",
        "method_fresh_loop": "View v;while(flag){S mut& p=v.fresh();p.value=1;p.drop();}",
        "double_delete": "S mut& p = new S;p.drop();p.drop();",
        "double_drop": "S s;s.drop();s.drop();",
        "last_use": "S mut& p = new S;S mut& q=p;q.value=1;int64 x=q.value;p.drop();",
        "independent": "S mut& p = new S;S mut& q = new S;p.drop();q.value=1;q.drop();",
        "branch_return": "S mut& p = new S;if(flag){p.drop();return;}int64 x=p.value;p.drop();",
        "branch_rebind": "S a;S b;S mut& q=&a;if(flag){q=&b;}else{q=&b;}S taken=move a;int64 x=q.value;",
        "dead_loop": "S mut& p = new S;while(false){p.drop();}int64 x=p.value;p.drop();",
        "dead_if": "S mut& p = new S;if(false){p.drop();}int64 x=p.value;p.drop();",
        "short_circuit": "S s;S taken=move s;bool value=false && s.value==0;",
        "moved_heap_delete": "S mut& p = new S;S taken=move p;p.drop();",
        "redeclare": "S a;S taken=move a;S a;int64 x=a.value;",
        "redeclare_both_branches": "S a;if(flag){S taken=move a;}else{S taken=move a;}S a;int64 x=a.value;",
        "redeclare_return": "S a;if(flag){return;}else{S taken=move a;}S a;int64 x=a.value;",
        "redeclare_alias_move": "S a;S mut& p=&a;S taken=move p;S a;int64 x=a.value;",
        "redeclare_scalar": "int64 a=42;int64 b=move a;int64 a=7;",
        "shadow": "S a;S taken=move a;{S a;int64 x=a.value;}",
        "array_loop": "while(flag){int64 data[]=new[2];data[0]=1;data.drop();}",
        "heap_loop": "while(flag){S mut& p = new S;p.value=1;p.drop();}",
        "heap_reallocate": "S mut& p = new S;p.drop();p = new nS;p.value=1;p.drop();",
        "fresh_loop": "while(flag){S s;S taken=move s;}",
        "disjoint_field": "B b;S taken=move b.left;int64 x=b.right.value;",
    }
    env = dict(os.environ, LEPUS_LANG="zh")
    for reject, cases in ((True, rejected), (False, accepted)):
        for name, body in cases.items():
            path = WORK / (name + ".lep")
            path.write_text(PREFIX + "void test(bool flag){" + body + "}void main(){}\n", encoding="utf-8")
            result = subprocess.run([str(compiler), "--diagnostics=json", str(path)], cwd=ROOT,
                                    env=env, capture_output=True, encoding="utf-8", timeout=120)
            assert bool(result.returncode) == reject, (name, result.returncode, result.stdout, result.stderr)
            payload = json.loads(result.stdout)
            if reject:
                assert any(d["code"] == "LEP1205" for d in payload["diagnostics"]), (name, payload)
            else:
                assert not payload["diagnostics"], (name, payload)
    path = WORK / "multiple.lep"
    path.write_text(PREFIX + "void test(){\nS mut& p = new nS;p.drop();\nint64 a=p.value;\nint64 b=p.value;\n}void main(){}\n", encoding="utf-8")
    result = subprocess.run([str(compiler), "--diagnostics=json", str(path)], cwd=ROOT, env=env,
                            capture_output=True, encoding="utf-8", timeout=120)
    diagnostics = json.loads(result.stdout)["diagnostics"]
    assert result.returncode and len(diagnostics) == 2, (result, diagnostics)
    assert {item["span"]["line"] for item in diagnostics} == {3, 4}, diagnostics
    for storage, expected in (("local", ["LEP1214"]), ("globalValue", [])):
        path = WORK / f"static_replay_{storage}.lep"
        path.write_text(
            "@StaticSource(slot)\nvoid install(int64 const& slot) {}\n"
            "T identity<T>(T value) { return value; }\n"
            "int64 globalValue = 1;\n"
            f"void main() {{ int64 local = 1; install(&{storage}); assert(identity(local) == 1); }}\n",
            encoding="utf-8",
        )
        result = subprocess.run([str(compiler), "--diagnostics=json", str(path)], cwd=ROOT, env=env,
                                capture_output=True, encoding="utf-8", timeout=120)
        assert bool(result.returncode) == bool(expected), (storage, result)
        diagnostics = json.loads(result.stdout)["diagnostics"]
        assert [item["code"] for item in diagnostics] == expected, result.stdout
    path = WORK / "static_two_sites.lep"
    path.write_text(
        "@StaticSource(slot)\nvoid install(int64 const& slot) {}\n"
        "void main() {\n    int64 local = 1;\n    install(&local);\n    install(&local);\n}\n",
        encoding="utf-8",
    )
    result = subprocess.run([str(compiler), "--diagnostics=json", str(path)], cwd=ROOT, env=env,
                            capture_output=True, encoding="utf-8", timeout=120)
    diagnostics = json.loads(result.stdout)["diagnostics"]
    assert result.returncode and [(item["code"], item["span"]["line"]) for item in diagnostics] == [
        ("LEP1214", 5), ("LEP1214", 6)
    ], diagnostics
    method_prefix = (
        "struct Payload:Drop { int64 value; void drop(){} } "
        "struct Selector { static Payload const& first(Payload const& a, Payload const& b) { return a; } }\n"
    )
    method_cases = (
        ("static_local_escape", "Payload const& bad(Payload const& outer){Payload local;return Selector::first(&local,outer);} void main(){}", ["LEP1204"]),
        ("static_unused_local", "Payload const& good(Payload const& outer){Payload local;return Selector::first(outer,&local);} void main(){}", []),
        ("static_moved_source", "void main(){Payload x;Payload y;Payload const& ref=Selector::first(&x,&y);Payload moved=move x;assert(ref.value==0);}", ["LEP1205"]),
        ("static_moved_unused", "void main(){Payload x;Payload y;Payload const& ref=Selector::first(&x,&y);Payload moved=move y;assert(ref.value==0);}", []),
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
