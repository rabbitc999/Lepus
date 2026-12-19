"""从权威文法、语言参考、书稿与 AI SKILL 生成内嵌手册数据。"""
import argparse
import json
from pathlib import Path
import re
from embedded_asset_cache import AssetCache

ROOT = Path(__file__).resolve().parents[1]
OUTPUT = ROOT / 'tools/lepus_manual.json'


def generate():
    """收集实际 Markdown 与关键字对应章节，不在运行时访问源码目录。"""
    book = []
    for path in sorted((ROOT / 'doc/book').glob('*.md')):
        text = path.read_text(encoding='utf-8')
        identifier = path.stem.split('-')[0] if '-' in path.stem else 'index'
        book.append(dict(id=identifier, title=text.splitlines()[0].lstrip('# '),
                         path=path.relative_to(ROOT).as_posix(), content=text))
    english_book = []
    for path in sorted((ROOT / 'doc/book/en').glob('*.md')):
        text = path.read_text(encoding='utf-8')
        identifier = path.stem.split('-')[0] if '-' in path.stem else 'index'
        english_book.append(dict(id=identifier, title=text.splitlines()[0].lstrip('# '),
                                 path=path.relative_to(ROOT).as_posix(), content=text))
    assert {chapter['id'] for chapter in english_book} == {chapter['id'] for chapter in book}, '中英文书稿章节编号必须对应'
    assert len(english_book) == len(book) == len({chapter['id'] for chapter in book}), '每个书稿章节编号只能出现一次'
    reference = (ROOT / 'doc/04-language-reference.md').read_text(encoding='utf-8')
    sections = re.split(r'(?=^## )', reference, flags=re.M)
    groups = {
        '2.': 'int8 int16 int32 int64 uint8 uint16 uint32 uint64 float32 float64 bool char void true false',
        '3.': 'let const static type', '4.': 'return new move export @Export', '5.': 'cast',
        '5.': 'cast OperatorDerive OperatorRight @OperatorDerive @OperatorRight', '6.': 'struct', '7.': 'enum match _', '8.': 'trait interface',
        '10.': 'if elif else while do for loop continue in',
        '12.': 'module import inline', '13.': 'mut cell arc weak atom rwlock',
        '16.': '@Native opcode @MoveOnly unsafe null __rawSize __rawAlign', 'fn 捕获': 'fn copy move',
        '返回控制表达式': 'return', '具名函数声明': 'fn mut copy move', '生命周期契约': '@Borrow @StaticSource',
        '运算符推导开关': '@OperatorDerive @OperatorRight', '按值形参的传参约定': '@MoveOnly @CopyOnly',
        'for-in 整数': 'for let in', '带值退出': 'break yield',
        '按标签退出循环': 'break', '块表达式': 'break',
    }
    token_source = (ROOT / 'source/lepus_token.gram').read_text(encoding='utf-8')
    grammar = (ROOT / 'source/lepus.gram').read_text(encoding='utf-8')
    productions = re.findall(r'^\w+\s*:=.*?\s;(?=\s*(?:/\*|\w+\s*:=|$))', grammar, re.M | re.S)
    keywords = {}
    for token, word in re.findall(r'^%(?:token|define)\s+(\w+)\s+"([@#]?[A-Za-z_][A-Za-z_0-9]*)"', token_source, re.M):
        if word.startswith('__lepus_') or word == '__typeTag':
            continue
        selected = [section for prefix, names in groups.items() if word in names.split()
                    for section in sections if section.startswith('## ' + prefix)]
        source = 'doc/04-language-reference.md'
        if token.startswith('MACRO_'):
            source = 'doc/25-literals-operators-macros.md'
            selected = [(ROOT / source).read_text(encoding='utf-8')]
        if word in ('defer', 'scope', 'drop'):
            source = 'doc/book/09-资源与作用域.md'
            selected = [(ROOT / source).read_text(encoding='utf-8')]
        if word == 'impl':
            source = 'doc/book/25-与C互操作.md'
            selected = [(ROOT / source).read_text(encoding='utf-8')]
        if word == '@annotation':
            source = 'doc/book/23-注解与反射.md'
            selected = [(ROOT / source).read_text(encoding='utf-8')]
        assert selected, f'关键字缺少明确的文档映射：{word}'
        if word in ('return', 'fn', 'copy', 'move', 'mut'):
            selected.append((ROOT / 'doc/29-declaration-sugars.md').read_text(encoding='utf-8'))
        if word in ('uint8', 'uint16', 'uint32', 'uint64', 'float32', 'float64'):
            chapter = (ROOT / 'doc/book/03-变量与类型.md').read_text(encoding='utf-8')
            selected.extend(part for part in re.split(r'(?=^## )', chapter, flags=re.M) if '1.0f' in part and '1u' in part)
        syntax = '\n\n'.join(part.strip() for part in productions if re.search(r'\b' + re.escape(token) + r'\b', part))
        keywords[word] = dict(name=word, token=token, syntax=syntax,
                              documentation='\n\n'.join(selected), source=source)
    naming = next(section for section in sections if section.startswith('## 关闭当前文件的命名检查'))
    keywords['#NoNamingCheck'] = dict(name='#NoNamingCheck', token='#NoNamingCheck',
                                      syntax='#NoNamingCheck', documentation=naming.strip(),
                                      source='doc/04-language-reference.md')
    macro_source = 'doc/25-literals-operators-macros.md'
    macro_sections = re.split(r'(?=^## )', (ROOT / macro_source).read_text(encoding='utf-8'), flags=re.M)
    macro_start = next(index for index, section in enumerate(macro_sections) if section.startswith('## 编译期卫生'))
    keywords['macro'] = dict(name='macro', token='$macro', syntax='$macro NAME<T:arg>[..Attrs](arg, ..Args){Body} -> stmt {\n    ...\n}',
                             documentation='\n\n'.join(macro_sections[macro_start:]), source=macro_source)
    assert 'break' in keywords and 'struct' in keywords and len(book) >= 25
    images = [dict(path='images/' + path.name, hex=path.read_bytes().hex())
              for path in sorted((ROOT / 'doc/book/images').glob('*')) if path.is_file()]
    api_pages = {path.name: path.read_text(encoding='utf-8') for path in sorted((ROOT / 'doc/library').glob('*.md'))}
    return json.dumps(dict(schemaVersion=1, sourceLanguage='zh', apiPages=api_pages, book=book, bookEn=english_book, images=images, keywords=keywords,
                           skill=(ROOT / 'skills/lepus-programming/SKILL.md').read_text(encoding='utf-8')),
                      ensure_ascii=False, indent=2) + '\n'


def ensure_generated(check=False):
    """先核对文档、图片和生成脚本摘要，缓存命中时直接使用已有手册。"""
    inputs = {path.relative_to(ROOT).as_posix(): path for pattern in (
        'doc/book/*.md', 'doc/book/en/*.md', 'doc/book/images/*', 'doc/library/*.md',
        'doc/04-language-reference.md', 'doc/25-literals-operators-macros.md',
        'doc/29-declaration-sugars.md', 'skills/lepus-programming/SKILL.md',
        'source/lepus.gram', 'source/lepus_token.gram', 'tools/embed_manual.py',
    ) for path in ROOT.glob(pattern) if path.is_file()}
    cache = AssetCache('manual', inputs)
    if cache.valid([OUTPUT]):
        print('内嵌手册 SHA256 相同，跳过生成。')
        return
    text = generate()
    if check:
        assert OUTPUT.read_text(encoding='utf-8') == text, '内嵌书稿、关键字或 SKILL 数据需要重新生成'
    elif not OUTPUT.exists() or OUTPUT.read_text(encoding='utf-8') != text:
        OUTPUT.write_text(text, encoding='utf-8')
    cache.save([OUTPUT])


def main():
    """生成数据或检查已生成数据是否与文档一致。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true')
    options = parser.parse_args()
    ensure_generated(options.check)
    print('内嵌书稿、关键字与 SKILL 数据同步。')


if __name__ == '__main__':
    main()
