# Any、显式泛型与通用数据工具

<!-- LANGUAGE NAVIGATION -->
[English](en/23-any-generics-data.md) · **简体中文**
<!-- END LANGUAGE NAVIGATION -->

[返回文档目录](README.md) · [Any、显式泛型与通用数据工具](23-any-generics-data.md)

编译器与运行时资产必须匹配；修改类型契约后需重新编译源码、生成宿主胶水并重建缓存。

## 集合存储与遍历顺序

公开 API 仍为 `List<T>`、`Set<T>` 和 `Map<K,V>`，类型参数、字面量及值语义保持一致。
`List<T>` 采用 ArrayList，按下标和插入位置保存元素，复制时产生独立的拥有值。
`Map` 与 `Set` 根据键协议选择存储：内建标量键具有内建哈希；自定义键实现 `Hash<T>` 时
使用 HashMap / HashSet，哈希相同仍通过 `Equal<bool,T>` 判断是否为同一个键。
自定义键只有 `Equal<bool,T>` 而没有 `Hash<T>` 时自动使用 ArrayMap / ArraySet，按数组线性查找。
不具有 Hash 的复合 Set 元素同样使用数组存储，沿用其已有的值或身份比较规则。

Map、Set 不保证键排序、插入顺序或删除前后的遍历顺序；`keyAt`、`valAt`、`at`、for-in
与默认 `toString()` 使用当前存储的遍历位置。一次未修改的 Map 中，相同位置的 `keyAt`
和 `valAt` 对应同一个条目。需要固定展示顺序时，应先收集到 List 并显式排序。
复制、清空、字段默认初始化与消费式迭代保留键策略；元素借用期间仍禁止移动或删除列表元素。
实现与回归见 [集合存储样例](../example/samples/collection_storage.lep)。

## Any 与类型判断

公开类型 `Object` 改为 `Any`，核心模块自动加载，通常直接写 `Any`。装箱的复制、析构、引用和 trait 转换继续沿用值语义与借用检查；更名不允许把局部对象地址保存到更长寿命的盒子。

`nameof` 与盒子的 `.name()` 不属于应用 API。运行时内部标签只在一次编译及其匹配运行时内有意义，不应写入文件、网络协议或数据库。

```lepus
fn main() {
    let mut value : Any;
    assert(value.isEmpty());
    value.set((int64)7);
    assert(isType<int64>(&value));
    let mut number : Option<int64> = tryGet<int64>(&value);
    assert(number.unwrap() == 7);
    assert(!tryGet<String>(&value).isValue());
    println("Any: {}", number.unwrap());
}
```

`isType<T>` 判断保存的精确类型，不隐式进行数值转换。`tryGet<T>` 返回拥有值的副本；只读／可写引用使用对应的借用接口，引用不能超过盒子和原始对象的寿命。trait 借用可以接受实现该 trait 的目标，遵守现有接收者可变性规则。已知提取一定成功时仍可使用 `getValue`／`getReference`；不匹配会报告运行错误。

## Any 目标转换与异构容器

目标明确为 `Any` 时，编译器自动装箱具体值。这条规则统一用于函数实参与返回值、显式 `Any` 泛型实参、泛型字段、枚举载荷，以及容器的元素／键／值；无须先声明一个 `Any` 中转变量。已有 `Any` 值按值复制，不会再嵌套装箱。用户声明的直接 `ImplicitConvert<Any>` 优先于默认装箱。

```lepus
fn identity<T>(T value) -> T { return value; }
fn main() {
    let mut values : List<Any> = [1, "two", true];
    values.push(1.5);
    let mut value : Any = identity<Any>("generic");
    let mut record : Map<String, Any> = {"count": 3, "name": "Lepus"};
    let mut unique : Set<Any>;
    let mut key : Any = "key";
    unique.add(key);
    unique.add(key);
    assert(unique.len() == 1);
    assert(isType<String>(&value));
    value.clear();
    assert(value.isEmpty());
}
```

`List<Any>`、`Set<Any>`、`Map<Any, V>`、`Map<K, Any>` 和 `Map<Any, Any>` 均可显式声明；容器字面量仍由目标类型确定种类。普通 `List<int64>` 不会因此接收字符串，省略泛型实参也不会自动推导成 `Any`。返回块／if／match 的各分支仍先确定一致的具体结果类型，再对整个结果装箱；不能用返回类型 `Any` 绕过分支一致性检查。

`Any.clear()` 需要可写接收者，释放当前拥有的载荷、恢复空状态，之后仍可 `set` 或重新赋值。装箱保留精确源类型，`int32` 与 `int64`、整数与浮点不会因装箱被合并；提取使用 `isType<T>`、`tryGet<T>` 或借用 trait。临时值只求值一次，字符串和容器保存拥有值副本，清理沿用完整表达式及作用域规则，没有 GC。

**Any 键按身份比较。** `Any` 复制保留身份，所以向 `Set` 重复插入同一个盒子会去重，`Map` 用它的副本可以取回原条目。两次独立装箱同一个整数或字符串产生不同身份；`map.put("key", value)` 自动装箱的键不能靠另一次独立装箱的 `"key"` 查找。需要按字符串内容查询时优先写 `Map<String, Any>`；需要异构键时保存 `Any key` 并用它查询。

装箱不延长借用寿命。现有多槽结构体／枚举／数组按地址装箱，局部值和临时值不能借装箱逃出作用域；显式引用也受来源与逃逸检查约束。不能把 `void` 或不支持复制的宿主资源强行装箱。

## trait 引用直接绑定

```lepus
trait Readable { fn read() -> int64 ; };
struct Counter {
    int64 value;
}
impl Readable for Counter {
    fn read() -> int64 { return self.value; }
}
fn consume(Readable &const view) -> int64 { return view.read(); }
fn main() {
    let mut counter : Counter;
    counter.value = 7;
    Readable &const view = &counter;
    println("{} {}", view.read(), consume(&counter));
}
```

声明初始化、赋值、实参和返回值的目标为 trait 引用时，可直接接收实现该 trait 的具体类型引用，不需要 `Any.set`／`getReference` 中转。编译器直接生成已有的“地址＋具体类型号”trait 视图，沿用运行时方法分派。只读来源只能绑定只读视图，可写来源可绑定只读或可写视图；trait 值仍不能任意强转或访问具体字段。

视图借用原对象。复制视图只复制 trait 句柄，不复制具体对象；原对象必须活得更久，局部对象的 trait 视图不能从函数返回，也不能保存到更外层作用域。没有实现 trait 的类型在编译期报错；同名方法并不代替显式的 trait 实现。

## 泛型参数必须明确

省略类型实参不再自动补成 Any。允许函数类型推导，也允许模板声明显式给出默认类型。

```lepus
struct MyBox<T> { T value; };
struct ExplicitDefault<T = Any> { T value; };
fn main() {
    let mut number : MyBox<int64>;
    number.value = 7;
    let mut dynamic : MyBox<Any>;
    dynamic.value.set("explicit");
    let mut chosen : ExplicitDefault<>;
    chosen.value.set(true);
}
```

例如 `Pair<int64>` 不能再省略第二个类型参数，应写成 `Pair<int64, String>` 或确实需要类型擦除时写成 `Pair<int64, Any>`。

类型实参按调用位置的模块查找，默认类型与约束按模板定义位置查找；引用、元组、函数及嵌套容器保留组成类型的来源。可重定义名称与核心类型同名时，标准库自己的实参仍绑定标准类型，例如用户声明 String 后，`MyBox<String>` 使用用户类型，`MyBox<std::core::String>` 使用标准字符串。导入产生歧义时使用限定名，Any 仍是保留名。完整例子见[泛型教程](book/18-泛型.md)。

## 堆装箱 `Box<T>`

`std::core::Box<T>` 独占堆上的一个值。用 `Box<T>::newBox(value)` 创建。Box 本身只能移动。`get()` 返回盒内可复制值的副本，`take()` 消耗盒并移出原值。`close()` 或离开作用域会释放存储并清理仍在盒中的值。默认构造的盒为空，可用 `isEmpty()` 判断。对空盒调用 `get()` 或 `take()` 会触发断言。

递归枚举可用 `Box<Node>` 作为子节点载荷。可以直接把 `Box<Node>::newBox(...)` 的返回值传给变体构造器，每个载荷都会接管自己的盒。传入已有的盒变量时用 `move` 转移所有权。

```lepus
let number = Box<int64>::newBox(42);
assert(number.get() == 42);
let mut value : int64 = number.take();
```

