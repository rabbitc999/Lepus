"""在真实原生产物 中验证卫生宏的分组、变长片段及调用来源。"""
from compiler_path import compiler_path
import argparse
import os
from pathlib import Path
import subprocess
from project_temp import tempfile
ROOT = Path(__file__).resolve().parents[1]


def main():
    """运行分组及来源回归，并核对错误来自编译器而非运行期。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--lepus", type=Path, default=compiler_path())
    parser.add_argument("--default", action="store_true", help="使用标准库运行全部案例；缺省检查独立原始语法路径")
    options = parser.parse_args()
    compiler = options.lepus.resolve()
    cases = [
        ("groups", '$macro ADD[a](b){c} -> {\na + b + c\n}\nfn main() { let __boom = $ADD[1](2){3} - 6; }', None),
        ("group_shape", '$macro A[a] -> {\na\n}\nfn main() { let __boom = $A(0); }', "参数组"),
        ("empty_groups", '$macro A[](){} -> {\n0\n}\nfn main() { let __boom = $A[](){}; }', None),
        ("variadic_empty", '$macro ADD(...xs) -> {\n$for (x in xs) {\nx;\n}\n0\n}\nfn main() { let __boom = $ADD(); }', None),
        ("for_hygiene", '$macro ADD(mut &total, ...xs) -> {\n$for (x in xs) {\nlet mut temp : int64 = x; total += temp;\n}\n}\nfn main() { let mut temp : int64 = 100; let mut total : int64 = 0; $ADD(total, 1, 2, 3); let __boom = total + temp - 106; }', None),
        ("for_match", '$macro ADD(mut &total, ...xs) -> {\n$for (x in xs) {\n$match (x) {\nexpr => {\ntotal += x;\n}\n_ => {\n}\n}\n}\n}\nfn main() { let mut total : int64 = 0; $ADD(total, 1, 2); let __boom = total - 3; }', None),
        ("variadic_not_last", '$macro A(...xs, y) -> {\n0\n}\nfn main() { return; }', "末尾"),
        ("for_non_variadic", '$macro A(xs) -> {\n$for (x in xs) {\nx;\n}\n}\nfn main() { $A(1); return; }', "变长"),
        ("source_line", '$macro LINE -> {\n$line\n}\nfn main() { let __boom = $LINE - 4; }', None),
        ("nested_line", '$macro LINE -> {\n$line\n}\n$macro OUTER -> {\n$LINE\n}\nfn main() { let __boom = $OUTER - 7; }', None),
        ("forward_line", '$macro ID(x) -> {\nx\n}\nfn main() { let __boom = $ID($line) - 4; }', None),
        ("stringify", '$macro STR(x) -> {\n$stringify(x)\n}\nfn main() { let mut s : String = $STR(1 /*keep*/ + 2); if (s == "1 /*keep*/ + 2") { return; } let __boom = 1; }', None),
        ("stringify_rest", '$macro STR(...xs) -> {\n$stringify(xs)\n}\nfn main() { let mut text : String = $STR(a, /*keep*/ b); if (text == "a, /*keep*/ b") { return; } let __boom = 1; }', None),
        ("stringify_empty_rest", '$macro STR(...xs) -> {\n$stringify(xs)\n}\nfn main() { let mut text : String = $STR(); if (text == "") { return; } let __boom = 1; }', None),
        ("concat", "let mut ab : int64 = 42; fn main() { let __boom = $concat(a, b) - 42; }", None),
        ("concat_reject", "fn main() { let __boom = $concat(a, +); }", "单个标识符"),
        ("source_module", 'module demo;\n$macro MODULE -> {\n$module\n}\nfn main() { let mut s : String = $MODULE; if (s == "demo") { return; } let __boom = 1; }', None),
        ("imported_macro", 'module lib;\nlet mut helper : int64 = 42;\n$macro VALUE -> {\nhelper\n}\nmodule app;\nimport lib;\nfn main() { let mut helper : int64 = 1; let __boom = $VALUE - 42; }', None),
        ("forward_rest", '$macro INNER(mut &out, ...xs) -> {\n$for (x in xs) {\nout += x;\n}\n}\n$macro OUTER(mut &out, ...xs) -> {\n$INNER(out, xs);\n}\nfn main() { let mut out : int64 = 0; $OUTER(out, 1, 2, 3); let __boom = out - 6; }', None),
        ("replace", "$replace ADD(a, b) a + b\nfn main() { let __boom = $ADD(40, 2) - 42; }", None),
        ("replace_string", "$replace URL() \"https://example\" // keep comment\nfn main() { let mut s : String = $URL(); if (s == \"https://example\") { return; } let __boom = 1; }", None),
        ("type_parameter", '$macro DECLARE(T, name, value) -> {\nlet mut name : T = value;\n}\nfn main() { $DECLARE(int32, value, (int32)42); let __boom = value - 42; }', None),
        ("variadic_call", '$macro ADD(...xs) -> {\nadd(xs)\n}\nfn add(int64 a, int64 b) -> int64 { return a + b; } fn main() { let __boom = $ADD(40, 2) - 42; }', None),
        ("variadic_tuple", '$macro PAIR(first, ...rest) -> {\n(first, rest)\n}\nfn main() { let pair = $PAIR(1 + 1, 2 + 2); let __boom = pair[0] * 10 + pair[1] - 24; }', None),
        ("empty_variadic_call", '$macro CALL(...xs) -> {\nzero(xs)\n}\nfn zero() -> int64 { return 0; } fn main() { let __boom = $CALL(); }', None),
        ("type_required", '$macro DECLARE(T, name) -> {\nlet mut name : T;\n}\nfn main() { $DECLARE(1 + 2, value); return; }', "类型位置"),
        ("type_iteration", '$macro ADD(mut &out, ...Types) -> {\n$for (T in Types) {\nlet mut temp : T = 1; out += temp;\n}\n}\nfn main() { let mut out : int64 = 0; $ADD(out, int32, int64); let __boom = out - 2; }', None),
        ("control_inside_block", '$macro ADD(...xs) -> {\n{ let mut total : int64 = 0;\n$for (x in xs) {\ntotal += x;\n}\nyield total; }\n}\nfn main() { let mut value : int64 = $ADD(40, 2); let __boom = value - 42; }', None),
        ("type_qualifier", '$macro CALL(T) -> {\nT::get()\n}\nstruct Box { }; impl Box { static fn get() -> int64 { return 42; } } fn main() { let __boom = $CALL(Box) - 42; }', None),
    ]
    work = ROOT / "tmp/macro-hygiene"
    work.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix="groups-", dir=work) as directory:
        for name, source, error in cases:
            if options.default and name == "imported_macro":
                (Path(directory) / "lib.lep").write_text('module lib;\nlet mut helper : int64 = 42;\n$macro VALUE -> {\nhelper\n}\n', encoding="utf-8")
                source = "module app;\nimport lib;\nfn main() { let mut helper : int64 = 1; let __boom = $VALUE - 42; }"
            if error is None:
                marker = "let __boom = "
                at = source.rfind(marker)
                end = source.index(";", at)
                source = source[:at] + "macroTestZero(" + source[at + len(marker):end] + ")" + source[end:]
                source += "\nfn macroTestZero(int64 value) -> int64 { if (value == 0) { return 0; } return 1 / (value - value); }\n"
            path = Path(directory) / (name + ".lep")
            path.write_text(source + "\n", encoding="utf-8")
            result = subprocess.run([str(compiler), "run" if options.default else "check", str(path), *([] if options.default else ["--raw"]), "--out", str(Path(directory) / name)],
                                    cwd=ROOT, env=dict(os.environ, LEPUS_LANG="zh"), capture_output=True,
                                    text=True, encoding="utf-8", errors="replace", timeout=90)
            if error is None:
                assert result.returncode == 0 and not result.stderr, (name, result.returncode, result.stdout, result.stderr)
            else:
                assert result.returncode != 0 and error in result.stderr, (name, result.returncode, result.stderr)
    print(f"宏参数组与来源 原生回归通过：{len(cases)} 项", flush=True)


if __name__ == "__main__":
    main()
