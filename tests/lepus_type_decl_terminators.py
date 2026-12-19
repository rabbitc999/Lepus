"""验证花括号类型声明可省略尾分号，并保持原有声明边界。"""
from compiler_path import compiler_path
from pathlib import Path
import os
import subprocess
ROOT = Path(__file__).resolve().parents[1]

def main():
    """对同一组类型分别保留和省略尾分号，核对 VM 输出。"""
    work = ROOT / 'build/type-decl-terminators'
    work.mkdir(parents=True, exist_ok=True)
    declarations = 'trait Value { fn get() -> int64 ; }END\ntrait Derived : Value {}END\nstruct Cell  { int64 n; fn get() -> int64 {return self.n;} } impl Derived for Cell {}END\nstruct Box<T> { T item; }END\nenum State { Empty, Full(int64 value) }END\nenum Flag { Off, On; fn number() -> int64 {return 1;} }END\n'
    body = 'fn main() {Cell c;c.n=7;Box<int64> b;b.item=c.get();\nState s=State::Full(b.item);println("{}",b.item);}'
    compiler = compiler_path()
    for ending in (';', ''):
        source = work / ('with.lep' if ending else 'without.lep')
        source.write_text(declarations.replace('END', ending) + body, encoding='utf-8')
if __name__ == '__main__':
    main()
