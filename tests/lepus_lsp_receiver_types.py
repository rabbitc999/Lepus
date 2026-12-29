"""验证真实 LSP 的接收者类型、let 悬停和同名类型隔离。"""
from compiler_path import compiler_path
from pathlib import Path
import sys
from project_temp import tempfile
ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
from lepus_lsp import inferred_type, ApiIndex
from lepus_native_lsp_parity import NativeServer


def main():
    """在未保存文档中查询实例补全，覆盖初始化来源及词法作用域。"""
    prelude = '''struct Leaf { Leaf(){} int64 value; fn read() -> int64 {return value;} };
struct Other { bool flag; }; impl Other { fn check() -> bool {return flag;} };
struct Wrapper { Leaf leaf; }; impl Wrapper { fn get() -> Leaf {Leaf result; return result;} };
struct Box<T> { T item; }; impl Box<T> { fn get() -> T {T result; return result;} };
fn makeLeaf() -> Leaf {Leaf result; return result;}
'''
    server = NativeServer(compiler_path())
    try:
        with tempfile.TemporaryDirectory(prefix='lepus-lsp-types-') as directory:
            folder = Path(directory)
            server.query('initialize', dict(rootUri=folder.as_uri()))
            uri = (folder/'main.lep').as_uri()

            def query(body, marker, method='completion', head=prelude):
                text = head + body
                server.documents[uri] = dict(text=text, version=1)
                cursor = text.rindex(marker) + len(marker)
                before = text[:cursor]
                position = dict(line=before.count('\n'), character=len(before.rsplit('\n',1)[-1].encode('utf-16-le'))//2)
                result = server.query('textDocument/'+method, dict(textDocument=dict(uri=uri),position=position))
                return result

            cases = [
                ('fn use(Leaf &const item) {item.', 'item.'),
                ('fn main() {Leaf item;item.', 'item.'),
                ('fn main() {let item=Leaf();item.', 'item.'),
                ('fn main() {let item=makeLeaf();item.', 'item.'),
                ('fn main() {Leaf original;let item=original;item.', 'item.'),
                ('fn main() {Wrapper holder;let item=holder.leaf;item.', 'item.'),
                ('fn main() {Wrapper holder;holder.leaf.', 'holder.leaf.'),
                ('fn main() {Wrapper holder;holder.get().', 'holder.get().'),
                ('fn main() {makeLeaf().', 'makeLeaf().'),
                ('fn main() {Box<Leaf> holder;holder.item.', 'holder.item.'),
                ('fn main() {Box<Leaf> holder;let item=holder.get();item.', 'item.'),
                ('fn main() {Leaf item;{Other item;item.check();}item.', 'item.'),
            ]
            for body,marker in cases:
                result = query(body,marker)
                labels = {r['label'] for r in result}
                assert labels == {'read','value','toString'}, (body,result)
            result = query('fn main() {Leaf item;{Other item;item.', 'item.')
            assert {r['label'] for r in result}=={'check','flag','toString'}, result
            assert query('fn main() {let item=missing();item.', 'item.')==[]
            for initializer, expected in [('makeLeaf()','Leaf'), ('42','int64'), ('1.25','float64'), ('true','bool'), ('"hello"','String')]:
                body=f'void main(){{let item={initializer};item;}}'
                hover=query(body,'item','hover')
                assert expected+' item' in hover['contents']['value'], (body,hover)
                hover=query(body,'let','hover')
                assert expected+' item' in hover['contents']['value'], (body,hover)
                # Python 参考实现共用同样的初始化类型约定。
                index=ApiIndex(); entries=index.scan(uri,prelude+body)
                entries=[*entries,*index.symbols[uri]]
                inferred=inferred_type(entries,'item',prelude+body,len(prelude)+body.rindex('item')+4)
                assert expected in inferred, (body,inferred)
            for module, method in [('a','onlyA'),('b','onlyB')]:
                (folder/f'{module}.lep').write_text(f'module {module};struct Same {{int64 {method}(){{return 0;}}}};',encoding='utf-8')
            head='import a;import b;\n'
            for module,method in [('a','onlyA'),('b','onlyB')]:
                result=query(f'void main(){{{module}::Same item;item.', 'item.',head=head)
                assert {r['label'] for r in result}=={method,'toString'},result
            result=query('fn main() {Same item;item.', 'item.',head=head)
            # 同名类型未确定时仅提供两者共有的通用 toString，不泄漏具体模块成员。
            assert {item['label'] for item in result}=={'toString'},result
            for declaration, methods in [
                ('List<int64> items;', {'iter', 'iterMut', 'intoIter'}),
                ('Set<int64> items;', {'iter', 'intoIter'}),
                ('Map<int64,String> items;', {'iter', 'intoIter'}),
                ('String items = "";', {'chars'}),
            ]:
                body = f'void main(){{{declaration} items.'
                result = query(body, 'items.', head='\n')
                entries = {item['label']: item for item in result}
                assert methods <= entries.keys(), (declaration, result)
                for method in methods:
                    assert entries[method]['detail'].endswith(f' {method}()'), entries[method]
                result = query(body, 'items.', head='')
                assert methods.isdisjoint(item['label'] for item in result), (declaration, result)
            result = query('fn main() {List<int64> items;items.iter().', 'items.iter().',
                           head='\n')
            entries = {item['label']: item for item in result}
            assert {'next', 'map', 'collect'} <= entries.keys(), result
            assert entries['collect']['detail'] == 'List<T> collect()', entries['collect']
            assert entries['map']['detail'].endswith(' map(U fn(T) callback)'), entries['map']
    finally:
        server.close()
    print('LSP 实例成员、let 具体类型、泛型字段与返回值、局部遮蔽及模块同名隔离全部通过。')


if __name__ == '__main__':
    main()
