#!/usr/bin/env python3
"""Lepus 语法迁移：把旧写法迁移到后置声明语法。

本脚本只处理词法层面的类型修饰词顺序，跳过字符串 / 字符字面量：
  * `T &mut`  -> `T &mut`
  * `T &const`-> `T &const`
  * `T *mut`  -> `T *mut`
  * `T[] &mut`-> `T[] &mut`（方括号等后缀保持在类型侧，仅交换修饰词顺序）

用法：
    python tools/migrate_syntax.py --apply [路径...]   实际改写
    python tools/migrate_syntax.py [--check] [路径...] 只报告不改写（默认）

默认扫描 example/ 与 source/std/ 下全部 .lep。
"""
from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

# 旧：`mut&` / `const&` / `mut*`；新：`&mut` / `&const` / `*mut`。
# 用单词边界确保 mut/const 是独立标识符，不误伤变量名。
RE_MUT_REF = re.compile(r'\bmut\s*&')
RE_CONST_REF = re.compile(r'\bconst\s*&')
RE_MUT_PTR = re.compile(r'\bmut\s*\*')


def mask_literals(text: str) -> tuple[str, list[tuple[int, int]]]:
    """把字符串 / 字符字面量内容替换为等长占位，返回可安全正则替换的文本和区间表。

    注释不屏蔽：类型修饰词在注释里也应同步更新，保持一致。
    逐字符扫描，处理转义；未闭合的引号按到行尾处理，避免吞掉后续代码。
    """
    out = list(text)
    spans: list[tuple[int, int]] = []
    i = 0
    n = len(text)
    while i < n:
        ch = text[i]
        if ch in ('"', "'"):
            quote = ch
            start = i
            i += 1
            while i < n:
                if text[i] == '\\':
                    i += 2
                    continue
                if text[i] == quote:
                    i += 1
                    break
                if text[i] == '\n':
                    break
                i += 1
            spans.append((start, i))
            for j in range(start, i):
                if out[j] != '\n':
                    out[j] = '\x00'
        else:
            i += 1
    return ''.join(out), spans


def migrate(text: str) -> tuple[str, int]:
    masked, _ = mask_literals(text)
    new_masked = masked
    new_masked = RE_MUT_REF.sub('&mut', new_masked)
    new_masked = RE_CONST_REF.sub('&const', new_masked)
    new_masked = RE_MUT_PTR.sub('*mut', new_masked)
    if new_masked == masked:
        return text, 0
    # 把屏蔽区的原文填回去（区间在替换后可能位移，故用未替换的原文按 token 位置回填不可行）。
    # 改用逐 token 对齐：因替换均缩短文本，无法按下标回填。改为直接在原文上用带字面量感知的扫描替换。
    return apply_to_original(text), 1


def apply_to_original(text: str) -> str:
    """在原文上逐段替换：字面量段原样保留，代码段执行三条正则。"""
    result: list[str] = []
    last = 0
    n = len(text)
    i = 0
    while i < n:
        ch = text[i]
        if ch in ('"', "'"):
            quote = ch
            start = i
            i += 1
            while i < n:
                if text[i] == '\\':
                    i += 2
                    continue
                if text[i] == quote:
                    i += 1
                    break
                if text[i] == '\n':
                    break
                i += 1
            # [last, start) 是代码段，做替换
            result.append(transform_code(text[last:start]))
            result.append(text[start:i])
            last = i
        else:
            i += 1
    result.append(transform_code(text[last:]))
    return ''.join(result)


def transform_code(code: str) -> str:
    code = RE_MUT_REF.sub('&mut', code)
    code = RE_CONST_REF.sub('&const', code)
    code = RE_MUT_PTR.sub('*mut', code)
    return code


def count_changes(text: str) -> int:
    masked, _ = mask_literals(text)
    return (len(RE_MUT_REF.findall(masked)) + len(RE_CONST_REF.findall(masked)) +
            len(RE_MUT_PTR.findall(masked)))


RE_CPP_MUT_REF = re.compile(r'\bmut\s*&')
RE_CPP_CONST_REF = re.compile(r'\bconst\s*&')
RE_CPP_MUT_PTR = re.compile(r'\bmut\s*\*')


def migrate_cpp(text: str) -> str:
    """C++ 源文件全局替换：其中的 &mut/&const/*mut 只会作为 Lepus 语法文本出现
    （内嵌模板 R"LEPUS(...)"、类型规范化文本、诊断文案、注释），不会组成 C++ 标识符，
    因此直接全局替换。注意 `TypeKey` 的前缀记法 `&const T` 不在本脚本处理范围。"""
    text = RE_CPP_MUT_REF.sub('&mut', text)
    text = RE_CPP_CONST_REF.sub('&const', text)
    text = RE_CPP_MUT_PTR.sub('*mut', text)
    return text


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument('--apply', action='store_true', help='实际写回文件')
    parser.add_argument('--cpp', action='store_true', help='C++ 源文件全局替换模式')
    parser.add_argument('paths', nargs='*', help='待迁移的文件或目录')
    args = parser.parse_args()

    paths: list[Path] = []
    patterns = ('*.cpp', '*.hpp', '*.inc') if args.cpp else ('*.lep',)
    for raw in args.paths:
        p = Path(raw)
        if p.is_dir():
            for pat in patterns:
                paths.extend(p.rglob(pat))
        elif p.is_file():
            paths.append(p)
    if not args.paths:
        roots = ('source', 'tools') if args.cpp else ('example', 'source/std')
        for root in roots:
            for pat in patterns:
                paths.extend(Path(root).rglob(pat))

    changed = 0
    total = 0
    for p in sorted(set(paths)):
        text = p.read_text(encoding='utf-8')
        if args.cpp:
            n = (len(RE_CPP_MUT_REF.findall(text)) + len(RE_CPP_CONST_REF.findall(text)) +
                 len(RE_CPP_MUT_PTR.findall(text)))
            new_text = migrate_cpp(text)
        else:
            n = count_changes(text)
            new_text = apply_to_original(text)
        if not n:
            continue
        total += n
        changed += 1
        if args.apply:
            p.write_text(new_text, encoding='utf-8')
        print(f"{'APPLY' if args.apply else 'CHECK'} {n:3d}  {p}")
    print(f"--- {changed} 文件，{total} 处替换 ---")
    return 0


if __name__ == '__main__':
    sys.exit(main())
