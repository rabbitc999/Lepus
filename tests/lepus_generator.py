"""Focused checks for the C++ Lepus toolchain generator."""
from compiler_path import compiler_path

import argparse
import os
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import sys


ROOT = Path(__file__).resolve().parents[1]
VERSION = (ROOT / "VERSION").read_text(encoding="utf-8").strip()
EXPORTED_COMPILER = f"lepus-{VERSION}-llvm-external-windows-x64.exe" if os.name == "nt" else "lepus"
GENERATOR = compiler_path()
WORK = ROOT / "tmp" / "lepus-generator-tests"


def command(arguments, *, succeeds=True):
    """通过统一工具链生成或按清单清理工程。"""
    arguments = list(arguments)
    if arguments[1] != "clear":
        arguments.insert(1, "gen")
    result = subprocess.run(
        [str(item) for item in arguments], cwd=ROOT, text=True,
        encoding="utf-8", errors="replace", capture_output=True, check=False,
    )
    if (result.returncode == 0) != succeeds:
        raise AssertionError(
            f"command returned {result.returncode}: {' '.join(map(str, arguments))}\n"
            f"{result.stdout}\n{result.stderr}"
        )
    return result


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--reuse-build',action='store_true',help='复验失败后保留的独立构建，仅替换与新导出内容不同的受管理文件')
    parser.add_argument('--retain-compiler',type=Path,help='将验证过的独立编译器保留到仓库 build/ 下的指定文件')
    parser.add_argument('--evidence-dir',type=Path,help='把成功及失败的构建输出保留到仓库 tmp/ 下')
    parser.add_argument('--static-llvm-sdk',type=Path,help='使用匹配的 Windows 静态 LLVM SDK 构建并验收完整导出编译器')
    parser.add_argument('--dependency-dir',type=Path,help='复用依赖锁定清单逐文件校验的第三方源码缓存')
    options=parser.parse_args()
    exported_compiler = EXPORTED_COMPILER
    if options.static_llvm_sdk:
        assert os.name == 'nt', '静态 SDK 导出验收当前仅支持 Windows'
        options.static_llvm_sdk = options.static_llvm_sdk.resolve()
        assert (options.static_llvm_sdk / 'bin/g++.exe').is_file()
        exported_compiler = f'lepus-{VERSION}-llvm-static-windows-x64.exe'
    if options.retain_compiler:
        options.retain_compiler=options.retain_compiler.resolve()
        assert options.retain_compiler.is_relative_to((ROOT/'build').resolve())
    if options.evidence_dir:
        options.evidence_dir=options.evidence_dir.resolve()
        assert options.evidence_dir.is_relative_to((ROOT/'tmp').resolve())
        options.evidence_dir.mkdir(parents=True,exist_ok=True)
    os.environ.setdefault("LEPUS_LLVM_CLANG", str(ROOT / "build/dependencies/llvm/toolchain/bin/clang.exe") if os.name == "nt" else "clang")
    if not GENERATOR.exists():
        raise SystemExit(f"build lepus first: {GENERATOR}")
    assert WORK.resolve().is_relative_to((ROOT/'tmp').resolve())
    if options.reuse_build:
        assert (WORK/'compiler/.lepus-generator-manifest').is_file() and (WORK/'compiler/build').is_dir(), '需要失败后保留的完整工程和构建目录'
    else:
        shutil.rmtree(WORK, ignore_errors=True)
        WORK.mkdir(parents=True)
    try:
        command([GENERATOR, "compiler", "--out-dir", WORK / "removed-robot", "--module", "robot"], succeeds=False)
        assert not (WORK / "removed-robot").exists()
        command([GENERATOR, "compiler", "--out-dir", WORK / "removed-utils", "--module", "utils"], succeeds=False)
        assert not (WORK / "removed-utils").exists()
        compiler = WORK / "compiler"
        if options.reuse_build:
            updated=WORK/'updated-export'
            command([GENERATOR,'compiler','--out-dir',updated])
            manifest='.lepus-generator-manifest'
            previous=(compiler/manifest).read_text(encoding='utf-8').splitlines()
            current=(updated/manifest).read_text(encoding='utf-8').splitlines()
            assert previous==current, '复用只接受相同文件清单；清单变化需全新构建'
            changed=[]
            for relative in current[1:]+[manifest]:
                destination=compiler/relative
                assert destination.resolve().is_relative_to(compiler.resolve()), relative
                source=updated/relative
                assert source.resolve().is_relative_to(updated.resolve()), relative
                if not destination.is_file() or destination.read_bytes()!=source.read_bytes():
                    shutil.copy2(source,destination)
                    changed.append(relative)
            print('独立工程增量复验，已核对全部受管理文件，仅重新生成内容不同项：'+', '.join(changed),flush=True)
        else:
            command([GENERATOR, "compiler", "--out-dir", compiler])
        required = [
            "lepus_parser.cpp", "lepus_main.cpp", "lepus_incremental.hpp", "lepus_aot.hpp", "lepus_aot.cpp",
            "lepus_aot_debug.hpp", "lepus_aot_debug.cpp", "lepus_aot_llvm.hpp", "lepus_aot_llvm.cpp", "aot/linker_assets.txt",
            "aot/runtime.c", "aot/runtime_windows.ll", "aot/runtime_linux.ll",
            "lepus_interpolation.hpp", "lepus_analysis.hpp", "lepus_report.hpp",
            "lepus_borrow_checker.hpp", "lepus_borrow_flow.hpp", "lepus_resource_cleanup.hpp", "lepus_resource_cleanup.cpp", "semantics/resource_lifetime.cpp", "semantics/borrow_flow.cpp", "semantics/borrow_return_sources.cpp", "semantics/borrow_facts.cpp", "semantics/expression_effects.cpp",
            "semantics/reflection_metadata.cpp", "semantics/reflection_queries.cpp", "semantics/reflection_serialization.cpp",
            "lepus_package.hpp", "lepus_project.hpp", "lepus_cli.hpp", "lepus_i18n.hpp", "console/utf8.hpp",
            "runtime/event_service.cpp", "runtime/event_service.hpp", "runtime/execution_plan.hpp", "runtime/allocation_index.hpp",
            "runtime/data_capacity_index.hpp",
             "runtime/lepus_pool.c", "runtime/lepus_pool.h",
            "runtime/lepus_allocator.hpp", "lepus_runtime_allocator.hpp",
            "runtime/ast.cpp", "runtime/ast.hpp", "aot/backend_profile.cpp", "CMakeLists.txt", "std/core.lep",
            "abi/lepus_standard_internal.h", "abi/lepus_abi.h", "abi/abi_file.cpp",
            "abi/abi_big_number.cpp", "lztext/lztext.cpp",
            "tools/fetch_dependencies.py", "tools/dependencies.lock.json", "tools/cmake_dependencies.cmake",
            "LICENSE", "NOTICE", "licenses/miniz/LICENSE",
            "template/engine.hpp", "lepus_aot_ast.hpp", "lepus_aot_target.cpp",
            "runtime/artifact_binary.cpp", "semantics/associated_types.cpp", "semantics/borrow_call_effects.cpp", "semantics/lifetime_flow.cpp",
            ".lepus-generator-manifest",
        ]
        required += ["macro/metadata.hpp", "semantics/macro_metadata.cpp", "semantics/macro_type_metadata.cpp",
                     "semantics/macro_associated_metadata.cpp", "semantics/macro_control_flow.cpp", "semantics/editor_macro_effects.cpp", "semantics/operator_switch_ast.cpp", "semantics/json_model.cpp"]
        required += ["runtime/" + name for name in (ROOT / "source/ircode/aot_sources.txt").read_text().splitlines()]
        required += ["runtime/" + path.name for path in (ROOT / "source/ircode").glob("*.hpp") if path.name != "register_core.hpp"]
        required += ["runtime/aot_sources.txt", "toml/toml_source.cpp", "toml/toml_source.hpp"]
        required += ["runtime/bigfloat_math.hpp", "runtime/bigfloat_math_detail.hpp", "runtime/bigfloat_transcendental.cpp", "runtime/bigfloat_trigonometry.cpp", "std/cas.lep", "abi/abi_cas.cpp", "caspp/core_sources.txt"]
        required += ["caspp/" + name for name in (ROOT / "library/caspp/core_sources.txt").read_text().splitlines()]
        required += ["runtime/" + name for name in ["ast_type.cpp", "ast_node.cpp", "ast_data.cpp", "ast_storage_detail.hpp", "bigfloat_roots.cpp", "lepus_bigint.c", "lepus_bigint.h", "lepus_bigint_bits.c", "lepus_bigint_conversion.c", "lepus_bigint_division.c", "lepus_bigint_internal.h", "lepus_bigint_modular.c", "lepus_bigint_multiplication.c", "lepus_bigint_ntt.inc", "lepus_bigint_number_theory.c", "lepus_bigint_primality.c", "lepus_bigint_roots.c"]]
        required += ["runtime/" + name for name in ['lepus_bigfloat.h', 'lepus_bigfloat.c', 'lepus_bigfloat_internal.h', 'lepus_bigfloat_arithmetic.c', 'lepus_bigfloat_conversion.c', 'lepus_bigfloat_roots.c', 'lepus_bigfloat_math.h', 'lepus_bigfloat_math_internal.h', 'lepus_bigfloat_transcendental.c', 'lepus_bigfloat_logarithm.c', 'lepus_bigfloat_trigonometry.c', 'bigfloat_c_adapter.hpp']]
        required += ["runtime/" + name for name in ['lepus_bigint_schoolbook.c', 'lepus_bigint_toom.c']]
        required += ["runtime_c/" + name for name in ("lepus_memory.h", "lepus_memory.c", "lepus_buffer.h", "lepus_buffer.c", "lepus_json.h", "lepus_json.c", "lepus_json_internal.h", "lepus_toml.h", "lepus_toml.c")]
        required += ["abi/abi_json.c", "abi/abi_toml.c", "abi/abi_serialization.c", "licenses/yyjson/LICENSE", "licenses/tomlc17/LICENSE"]
        required += ["abi/lepus_net.c", "abi/lepus_net.h", "runtime/c_sequence.hpp", "runtime/c_index.hpp",
                     "runtime_c/lepus_sequence.c", "runtime_c/lepus_sequence.h", "runtime_c/lepus_index.c", "runtime_c/lepus_index.h"]
        assert not (compiler / "glue").exists(), "导出工程不能保留旧 glue 目录"
        required += ["abi/" + name for name in ("std_collection.cpp", "std_collection.hpp", "std_collection_bootstrap.cpp", "std_collection_state.hpp", "std_collection_storage.cpp", "std_collection_storage.hpp", "std_numeric_list_storage.hpp", "std_registry.cpp", "std_aot_modules.cpp", "std_aot_modules.hpp", "aot_bind_module.h", "aot_modules.inc")]
        missing = [name for name in required if not (compiler / name).is_file()]
        assert not (compiler / "sqlite").exists() and not (compiler / "miniz").exists() and not (compiler / "yyjson").exists() and not (compiler / "tomlc17").exists(), "在线依赖源码不能进入导出工程"
        if missing:
            raise AssertionError(f"compiler export is incomplete: {missing}")
        cmake = (compiler / "CMakeLists.txt").read_text(encoding="utf-8")
        for option in ("LEPUS_WITH_REFLECTION", "RUNTIME_WITH_REFLECTION"):
            if not any(line.startswith(f"option({option} ") and line.endswith(" ON)")
                       for line in cmake.splitlines()):
                raise AssertionError(f"exported compiler must enable {option} by default")
        if "lepus_host_records" not in cmake or "lepus_vm_core" not in cmake:
            raise AssertionError("exported compiler must separate VM and host records")
        if "std::regex" not in (compiler / "RESULT.md").read_text(encoding="utf-8"):
            raise AssertionError("compiler generator must use the requested std::regex lexer")
        if (compiler / "std/core.lep").read_bytes() != (ROOT / "source/std/core.lep").read_bytes():
            raise AssertionError("compiler core.lep does not match the referenced language library")
        assert not (compiler / "utils.lep").exists()
        assert not (compiler / "reflect.lep").exists()
        assert not (compiler / "semantics/reflection_calls.cpp").exists()
        # 导出后构建完整编译器并运行 checked BUILD/TOML，检查独立单元、相对 include 及静态库链接。
        build = compiler / "build"
        configure = ["cmake", "-S", str(compiler), "-B", str(build), "-DCMAKE_BUILD_TYPE=Release"]
        if os.name == "nt":
            configure += ["-G", "MinGW Makefiles"]
        build_environment = os.environ.copy()
        if options.static_llvm_sdk:
            configure += ['-DLEPUS_STATIC_LLVM=ON', '-DLEPUS_LLVM_SDK=' + options.static_llvm_sdk.as_posix()]
            build_environment['PATH'] = str(options.static_llvm_sdk / 'bin') + os.pathsep + build_environment.get('PATH', '')
        if options.dependency_dir:
            configure += ['-DLEPUS_DEPENDENCY_DIR=' + options.dependency_dir.resolve().as_posix()]
        for label, arguments in (("configure",configure), ("build",["cmake", "--build", str(build), "--target", "lepus", "-j4"])):
            result = subprocess.run(arguments, cwd=ROOT, env=build_environment, capture_output=True,
                                    text=True, encoding="utf-8", errors="replace", timeout=900)
            if options.evidence_dir:
                (options.evidence_dir/(label+'.log')).write_text(result.stdout+result.stderr,encoding='utf-8')
            assert result.returncode == 0, (arguments, result.stdout, result.stderr)
        dependency_file = build / "build.ninja" if (build / "build.ninja").exists() else build / "CMakeFiles/Makefile.cmake"
        assert "aot_sources.txt" in dependency_file.read_text(encoding="utf-8"), "核心清单修改必须触发 CMake 重新配置"
        probe = WORK / "export_probe.lep"
        probe.write_text('import std::toml;\n'
                         'trait CountFields{fn countFields() -> int64 ;}\n'
                         '$macro CountFields<T>(method:ident) -> member {\n$implement CountFields;\nfn method() -> int64 {int64 result=0;\n'
                         '$for (field in $fields<T>()) {\nresult+=1;\n}\nreturn result;}\n}\n'
                         'struct DerivedProbe{int64 number;String text;$CountFields<DerivedProbe>(countFields);}\n'
                         '$macro Example<T:res, U:b>(a,b) -> {\ncast<T>(a)+cast<T>(b)\n}\n'
                         '$macro TwiceValue(x:value) -> {\nx+x\n}\n'
                         '$macro TwiceExpr(x:expr) -> {\nx+x\n}\n'
                         'trait Source{type Item;fn get() -> Item ;}\n'
                         'struct Box<T> {type Item=T;T value;fn get() -> T {return self.value;}} impl Source for Box<T> {}\n'
                         '$macro Escape(body:block) -> stmt {\nloop{body;break;};\n}\n'
                         'int64 count=0;fn next() -> int64 {count+=1;return count;}\n'
                         'fn main() {\n'
                         '    DerivedProbe derived;CountFields contract=derived;assert(contract.countFields()==2);\n'
                         '    int32 inferred=$Example((int64)3,(int16)4);assert(inferred==7);\n'
                         '    int64 once=$TwiceValue(next());assert(once==2 && count==1);\n'
                         '    count=0;int64 twice=$TwiceExpr(next());assert(twice==3 && count==2);\n'
                         '    String text = "# exported\\nvalue = 42 # inline\\n";\n'
                         '    std::toml::TomlValue root = std::toml::parse(text).unwrap();\n'
                         '    assert(root.dump() == text);\n'
                         '    assert(($methods<Box<int64>>())[0].hasReceiver);\n'
                         '    assert(($interfaces<Box<int64>>())[0].associatedTypes[0].type.name=="int64");\n'
                         '    assert(($fields<Box<int64>>())[0].sourceLine>0);\n'
                         '    int64 visits=0;loop{visits+=1;$Escape({break;});visits+=100;break;}assert(visits==1);\n'
                         '    println("exported compiler BUILD/TOML OK");\n}\n', encoding="utf-8")
        result = subprocess.run([str(build / exported_compiler), "run", str(probe), "--quiet", "--out", str(WORK / "export_probe")],
                                cwd=ROOT, capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=90)
        assert result.returncode == 0 and result.stdout == "exported compiler BUILD/TOML OK\n" and not result.stderr, result
        aot_probe = WORK / "aot_probe.lep"
        aot_probe.write_text('fn main() {\n    println("exported BUILD entry OK");\n}\n', encoding="utf-8")
        aot_prefix = WORK / "aot_probe"
        result = subprocess.run([str(build / exported_compiler), "build", str(aot_probe), "--quiet", "--emit-llvm", "--out", str(aot_prefix)],
                                cwd=ROOT, capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=90)
        assert result.returncode == 0 and aot_prefix.with_suffix(".ll").is_file(), result

        for sample in ("cas", "math_generic", "string_methods", "opcode_value_semantics", "std_red_black_delete", "c_api_host"):
            # 全量红黑树混合负载以 BUILD 验证导出编译器；VM 全量另由运行时回归执行。
            native = sample == "std_red_black_delete"
            target = WORK / (sample + "-aot")
            arguments = [str(build / exported_compiler), "build" if native else "run",
                         str(ROOT / "example/samples" / (sample + ".lep"))]
            arguments += ["--out", str(target)]
            environment = dict(os.environ)
            if os.name == "nt":
                environment.setdefault("LEPUS_LLVM_CLANG", str(ROOT / "build/dependencies/llvm/toolchain/bin/clang.exe"))
            result = subprocess.run(arguments, cwd=WORK, env=environment, capture_output=True, text=True,
                                    encoding="utf-8", errors="replace", timeout=180)
            if native:
                assert result.returncode == 0 and not result.stderr, (sample, result)
                result = subprocess.run([str(target) + (".exe" if os.name == "nt" else "")], cwd=WORK,
                                        capture_output=True, text=True, encoding="utf-8", errors="replace", timeout=90)
            expected = (ROOT / "example/expected" / (sample + ".txt")).read_text(encoding="utf-8")
            assert result.returncode == 0 and result.stdout == expected and not result.stderr, (sample, result)
        for script in ('lepus_abi_contracts','lepus_native_marshal'):
            result=subprocess.run([sys.executable,str(ROOT/'tests'/(script+'.py')),'--lepus',str(build/exported_compiler)],
                                  cwd=ROOT,capture_output=True,text=True,encoding='utf-8',errors='replace',timeout=600)
            if options.evidence_dir:
                (options.evidence_dir/(script+'.log')).write_text(result.stdout+result.stderr,encoding='utf-8')
            assert result.returncode==0,(script,result.stdout,result.stderr)
        if options.retain_compiler:
            options.retain_compiler.parent.mkdir(parents=True,exist_ok=True)
            shutil.copy2(build/exported_compiler,options.retain_compiler)
            print('已保留验证过的独立编译器：'+str(options.retain_compiler),flush=True)
        shutil.rmtree(build)
        (compiler / "keep.txt").write_text("user\n", encoding="utf-8")
        cache = compiler / 'tmp/dependency_downloads'
        cache.mkdir(parents=True, exist_ok=True)
        (cache/'user-cache-proof.bin').write_bytes(b'user cache content\n')
        preserved = {path.relative_to(compiler).as_posix(): hashlib.sha256(path.read_bytes()).hexdigest()
                     for path in cache.rglob('*') if path.is_file()}
        command([GENERATOR, "clear", "--out-dir", compiler])
        remaining = sorted(
            path.relative_to(compiler).as_posix()
            for path in compiler.rglob("*") if path.is_file()
        )
        # clear 只删除生成清单内文件；构建产生的下载缓存和用户文件均保留。
        dependencies = json.loads((ROOT / "tools/dependencies.lock.json").read_text(encoding="utf-8"))['packages']
        expected_remaining = ["keep.txt", *preserved]
        for name, dependency in dependencies.items():
            relative = "tmp/dependency_downloads/" + name + "-" + dependency['version'] + ".zip"
            if relative in preserved:
                assert preserved[relative] == dependency['sha256']
        for relative, expected in preserved.items():
            assert hashlib.sha256((compiler / relative).read_bytes()).hexdigest() == expected
        if remaining != sorted(expected_remaining):
            raise AssertionError(f"compiler clear left unexpected files: {remaining}")

        unsafe = WORK / "unsafe"
        unsafe.mkdir()
        victim = WORK / "victim.txt"
        victim.write_text("keep\n", encoding="utf-8")
        (unsafe / ".lepus-generator-manifest").write_text(
            "# Lepus generator files v1\n../victim.txt\n", encoding="utf-8",
        )
        command([GENERATOR, "clear", "--out-dir", unsafe], succeeds=False)
        if victim.read_text(encoding="utf-8") != "keep\n":
            raise AssertionError("unsafe compiler manifest escaped the output directory")

        command([GENERATOR, "vm", "--out-dir", WORK / "removed-vm"], succeeds=False)
        assert not (WORK / "removed-vm").exists()
    finally:
        if sys.exc_info()[0] is None:
            shutil.rmtree(WORK, ignore_errors=True)
    print("Lepus generator checks passed")


if __name__ == "__main__":
    main()
