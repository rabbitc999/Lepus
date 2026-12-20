# std::core — 核心库

<!-- LANGUAGE NAVIGATION -->
[English（中文原文）](std-core.md) · **简体中文**
<!-- END LANGUAGE NAVIGATION -->

[返回库目录](README.md) · [全部符号](symbols.md)

## 引入

```lepus
// std::core 自动加载
```

## 公共约定与错误边界

自动加载，无需 import。错误输出包装和浮点去尾零由 Lepus 实现；LLVM 构建的标准流直连运行时与 libc，显式执行步数限制保留宿主回退。标准库失败返回统一为 Result<T, Error>，具体错误实现 Error.toString()；文本诊断使用 MessageError，保留原始消息。String 提供字节查找、切片、替换、修剪、填充、连接、分割、ASCII 大小写与分类，以及严格 UTF-8 码点操作；普通方法返回独立值，字节索引与码点索引明确区分，详情见字符串方法文档。Option/Result 通过 match 或 isValue/isOk 分支处理；unwrap/expect 在失败分支触发 panic。浮点转整数向零截断，范围检查见各重载；字节编码默认小端。拥有值按值复制，引用的生命周期不得超过来源。惰性迭代器已并入本模块，无需 import：Iter<T> 的 next 消费游标，peek 缓存下一项而不丢弃；转换器惰性执行，collect/fold/count 等终结操作消费输入。sizeHint 返回下界和可选上界。iter/iterMut 引用源容器，intoIter 拥有值；借用有效性由借用检查器约束。repeat/cycle 可无限，须 take 等限制后才能收集。chars 当前按字节推进，不能把它当 Unicode 字素迭代器。 Box<T> 独占堆上的一个值，由 Box<T>::newBox(value) 装箱。get 复制值，take 消耗盒并移出值；两者在空盒上触发断言。close 和作用域退出清理剩余值。List.pop 空列表报错，列表/集合/映射的按位置访问需有效下标。Set/Map 的 has/contains 返回 int64 的 0/1；List 的同名接口返回 bool。Any.getReference/getOptional 的 const/mut 由接收上下文决定，返回引用受盒子寿命限制。内存内建接受有效存储引用，字节计数不是元素数量。$assert(condition) 和 $assert(condition,message) 为宏调用，自动添加调用点行号，宏体自带分号。

## 参考代码

完整程序：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

```powershell
lepus run example/samples/std_core.lep
```

<details>
<summary>展开完整参考代码</summary>

```lepus
import std::core;

fn main() {
    List<String> words;
    words.push("std::core");
    Map<int64, String> names;
    names.put(1, words[0]);
    println("{} {}", names[1], (if (true) { 7 } else { 9 }));
}
```

</details>

<details>
<summary>示例输出</summary>

```text
std::core 7
```

</details>

## 点调用与自由函数对应

迭代器已并入 `std::core`，无需 import。`Iter` 的适配器点调用由编译器转为同名自由函数，接收者作为第一个参数。例如 `cursor.map(mapper)` 等价于 `map(cursor,mapper)`。下表中的方法同样适用各函数条目的参数、返回值与边界。

| 点调用 | 对应入口 |
| --- | --- |
| `cursor.map(...)` | `map(cursor,...)` |
| `cursor.filter(...)` | `filter(cursor,...)` |
| `cursor.filterMap(...)` | `filterMap(cursor,...)` |
| `cursor.mapWhile(...)` | `mapWhile(cursor,...)` |
| `cursor.takeWhile(...)` | `takeWhile(cursor,...)` |
| `cursor.skipWhile(...)` | `skipWhile(cursor,...)` |
| `cursor.findMap(...)` | `findMap(cursor,...)` |
| `cursor.fold(...)` | `fold(cursor,...)` |
| `cursor.tryFold(...)` | `tryFold(cursor,...)` |
| `cursor.scan(...)` | `scan(cursor,...)` |
| `cursor.take(...)` | `take(cursor,...)` |
| `cursor.skip(...)` | `skip(cursor,...)` |
| `cursor.zip(...)` | `zip(cursor,...)` |
| `cursor.cycle(...)` | `cycle(cursor,...)` |
| `cursor.chain(...)` | `chain(cursor,...)` |
| `cursor.rev(...)` | `rev(cursor,...)` |
| `cursor.enumerate(...)` | `enumerate(cursor,...)` |
| `cursor.peekingTakeWhile(...)` | `peekingTakeWhile(cursor,...)` |
| `cursor.stepBy(...)` | `stepBy(cursor,...)` |
| `cursor.fuse(...)` | `fuse(cursor,...)` |
| `cursor.inspect(...)` | `inspect(cursor,...)` |
| `cursor.sameItems(...)` | `sameItems(cursor,...)` |
| `cursor.collect(...)` | `collect(cursor,...)` |
| `list.iter()` / `list.iterMut()` | `listIter(&list)` / `listIterMut(&list)` |
| `list.intoIter()` | `listIntoIter(&list)`，移动元素，源容器清空 |
| `set.iter()` / `map.iter()` | `setIter(&set)` / `mapIter(&map)`，借用快照，来源容器保持不变 |
| `set.intoIter()` / `map.intoIter()` | `setIntoIter(&set)` / `mapIntoIter(&map)`，移动元素，源容器清空 |
| `text.chars()` / `range.intoIter()` | `chars(text)` / `fromRange(range)` |

## 宏定义

<a id="symbol-0"></a>

### `assert`

```lepus
$macro assert(condition) -> {
```

系统断言宏：`$assert(condition)` / `$assert(condition, message)` 把**调用点**的行号 喂给上面带 `int64 line` 的重载。`$line` 在宏展开的位置取值，所以拿到的是调用处那一 行；限定名 `std::core::assert` 不会被这个同名宏吃掉（`.name` / `::name` 不当宏调用）。 宏体保存完整语句；调用处也写分号，与其他语句宏保持一致。 定义放在文件末尾：它上面那几行是 `assert` 函数自己的**定义**，不能被动到。

<a id="symbol-1"></a>

### `assert`

```lepus
$macro assert(condition, message) -> {
```

检查条件；失败时报告消息和宏调用处的源码行。

## 类型、枚举、常量与字段

公开字段按源码原样列出；句柄和游标字段用于包装器状态，通常通过方法操作。枚举的括号表示变体载荷。

| 所属类型 | 声明 | 说明 |
| --- | --- | --- |
| 模块 | <a id="symbol-2"></a>`opcode String` | 拥有 UTF-8 文本的 opcode 值，复制产生独立可写缓冲。 |
| 模块 | <a id="symbol-3"></a>`trait Debug` | 开发时的结构化显示协议；输出格式不保证跨版本稳定。 |
| 模块 | <a id="symbol-4"></a>`trait Error` | 标准库错误的统一接口；诊断文本保留具体失败原因。 |
| 模块 | <a id="symbol-5"></a>`struct MessageError` | 只有文本诊断时使用的标准错误对象，消息按值独立拥有。 |
| MessageError | <a id="symbol-6"></a>`String message` | 供用户阅读的错误原因。 |
| 模块 | <a id="symbol-7"></a>`@MoveOnly opcode File` | 不可复制的文件 opcode，作用域退出释放文件资源。 |
| 模块 | <a id="symbol-8"></a>`@MoveOnly opcode Process` | 不可复制的进程 opcode，操作由宿主胶水提供。 |
| 模块 | <a id="symbol-9"></a>`enum TryBranch<T, R>` | 传播分支：Continue 产生成功值，Break 携带失败载荷退出当前函数。 |
| TryBranch | `Continue(T value), Break(R residual)` | 传播分支：Continue 产生成功值，Break 携带失败载荷退出当前函数。 变体及载荷见声明。 |
| 模块 | <a id="symbol-10"></a>`struct ErrorResidual<E>` | Result 的错误传播载荷，保留错误类型身份。 |
| ErrorResidual | <a id="symbol-11"></a>`E error` | 最近操作的错误说明。 |
| 模块 | <a id="symbol-12"></a>`enum NoneResidual` | Option 无值分支的传播载荷。 |
| NoneResidual | `None` | Option 无值分支的传播载荷。 变体及载荷见声明。 |
| 模块 | <a id="symbol-13"></a>`trait Try<T, R>` | 只读拆分传播值的显式编译期协议。 |
| 模块 | <a id="symbol-14"></a>`trait TryMove<T, R>` | 移动拥有值后拆分传播值的显式编译期协议。 |
| 模块 | <a id="symbol-15"></a>`trait FromResidual<F, R>` | 以静态方法从传播载荷构造函数返回值的编译期协议。 |
| 模块 | <a id="symbol-16"></a>`enum Option<T>` | 可选值：Value(T) 表示存在，None 表示缺失。 |
| Option | `Value(T value), None` | 可选值：Value(T) 表示存在，None 表示缺失。 变体及载荷见声明。 |
| 模块 | <a id="symbol-17"></a>`enum Result<T, E>` | 操作结果：Ok(T) 表示成功，Fail(E) 保存错误。 |
| Result | `Ok(T value), Fail(E error)` | 操作结果：Ok(T) 表示成功，Fail(E) 保存错误。 变体及载荷见声明。 |
| 模块 | <a id="symbol-alias-StdResult"></a>`type alias StdResult<T> = Result<T, Error>` | 将失败载荷固定为 Error 的透明别名，展开为 Result<T, Error>。 |
| 模块 | <a id="symbol-18"></a>`trait NextValue<T>` | 自定义区间的有状态前进协议。
@note nextValue 从接收者的游标状态产生下一项并推进状态；到达终点后返回 None。 |
| 模块 | <a id="symbol-19"></a>`struct Pair<K, V>` | 包含 first 和 second 的两个值，分别使用 K 与 V 类型。 |
| Pair | <a id="symbol-20"></a>`K first` | 第一项，类型为 K。 |
| Pair | <a id="symbol-21"></a>`V second` | 第二项，类型为 V。 |
| 模块 | <a id="symbol-22"></a>`struct RawPtr<T>` | 有元素类型及分配身份的原始指针；复制指针不复制元素，也不延长存储寿命。 |
| RawPtr | <a id="symbol-23"></a>`uint64 storage` | 对应原始存储的分配身份，不延长存储寿命。 |
| RawPtr | <a id="symbol-24"></a>`int64 index` | 当前元素序号，从 0 开始。 |
| 模块 | <a id="symbol-25"></a>`struct BarePtr<T>` | 保存逻辑地址及可追踪的分配身份，不记录元素类型或初始化状态。 |
| BarePtr | <a id="symbol-26"></a>`int64 address` | 运行时逻辑字节地址；不是可传给宿主 C 函数的机器地址。 |
| BarePtr | <a id="symbol-27"></a>`uint64 storage` | 来源原始存储的身份，零表示没有可追踪的来源。 |
| 模块 | <a id="symbol-28"></a>`struct RawStorage<T>` | 独占原始容量；备用槽位不默认构造 T，关闭时仅清理已初始化元素。 |
| RawStorage | <a id="symbol-29"></a>`uint64 handle` | 宿主资源句柄；应通过所属类型的方法操作。 |
| 模块 | <a id="symbol-30"></a>`struct Box<T>` | 独占堆上的一个值。默认构造为空，移动时转移所有权，离开作用域时自动释放。 |
| 模块 | <a id="symbol-31"></a>`trait IterNext<T>` | 有状态迭代器接口；每次 next 消费一个元素。 |
| 模块 | <a id="symbol-32"></a>`struct Iter<T>` | 持有惰性游标状态，按 Lepus 值语义复制时获得独立游标。 |
| Iter | <a id="symbol-33"></a>`Any state` | 以 Any 持有的具体迭代游标状态。 |
| Iter | <a id="symbol-34"></a>`bool buffered` | 是否已缓存 peek 取得的下一项。 |
| Iter | <a id="symbol-35"></a>`Option<T> pending` | 等待消费的元素或队列。 |
| 模块 | <a id="symbol-36"></a>`struct IteratorValueState<T,S : Iterator<T>>` | 将语言 Iterator 值保存为独立的惰性游标。 |
| IteratorValueState | <a id="symbol-37"></a>`S source` | 被适配的源游标或连续存储。 |
| IteratorValueState | <a id="symbol-38"></a>`int64 position` | 下一项在源存储中的位置。 |
| 模块 | <a id="symbol-39"></a>`struct IterListState<T>` | 列表值迭代状态，保留未消费的元素。 |
| IterListState | <a id="symbol-40"></a>`List<T> values` | 按声明顺序保存的元素存储。 |
| IterListState | <a id="symbol-41"></a>`int64 position` | 下一项在源存储中的位置。 |
| 模块 | <a id="symbol-42"></a>`struct IterRangeState` | 创建半开整数区间的惰性迭代器。 |
| IterRangeState | <a id="symbol-43"></a>`int64 current` | 当前迭代位置或正在消费的游标。 |
| IterRangeState | <a id="symbol-44"></a>`int64 stop` | 区间结束边界。 |
| IterRangeState | <a id="symbol-45"></a>`int64 step` | 每次推进的步长。 |
| IterRangeState | <a id="symbol-46"></a>`bool done` | 游标是否已经结束。 |
| 模块 | <a id="symbol-47"></a>`struct IterMapState<T,U>` | IterMapState 的惰性状态，仅在 next 时执行回调或消费来源。 |
| IterMapState | <a id="symbol-48"></a>`Iter<T> source` | 被适配的源游标或连续存储。 |
| IterMapState | <a id="symbol-49"></a>`U fn(T) callback` | 宿主事件发生时执行的回调。 |
| 模块 | <a id="symbol-50"></a>`struct IterFilterState<T>` | IterFilterState 的惰性状态，仅在 next 时执行回调或消费来源。 |
| IterFilterState | <a id="symbol-51"></a>`Iter<T> source` | 被适配的源游标或连续存储。 |
| IterFilterState | <a id="symbol-52"></a>`bool fn(T) predicate` | 用于筛选或判断停止条件的回调。 |
| 模块 | <a id="symbol-53"></a>`struct IterFilterMapState<T,U>` | IterFilterMapState 的惰性状态，仅在 next 时执行回调或消费来源。 |
| IterFilterMapState | <a id="symbol-54"></a>`Iter<T> source` | 被适配的源游标或连续存储。 |
| IterFilterMapState | <a id="symbol-55"></a>`Option<U> fn(T) callback` | 宿主事件发生时执行的回调。 |
| 模块 | <a id="symbol-56"></a>`struct IterMapWhileState<T,U>` | IterMapWhileState 的惰性状态，仅在 next 时执行回调或消费来源。 |
| IterMapWhileState | <a id="symbol-57"></a>`Iter<T> source` | 被适配的源游标或连续存储。 |
| IterMapWhileState | <a id="symbol-58"></a>`bool done` | 游标是否已经结束。 |
| IterMapWhileState | <a id="symbol-59"></a>`Option<U> fn(T) callback` | 宿主事件发生时执行的回调。 |
| 模块 | <a id="symbol-60"></a>`struct IterTakeWhileState<T>` | IterTakeWhileState 的惰性状态，仅在 next 时执行回调或消费来源。 |
| IterTakeWhileState | <a id="symbol-61"></a>`Iter<T> source` | 被适配的源游标或连续存储。 |
| IterTakeWhileState | <a id="symbol-62"></a>`bool done` | 游标是否已经结束。 |
| IterTakeWhileState | <a id="symbol-63"></a>`bool fn(T) predicate` | 用于筛选或判断停止条件的回调。 |
| 模块 | <a id="symbol-64"></a>`struct IterSkipWhileState<T>` | IterSkipWhileState 的惰性状态，仅在 next 时执行回调或消费来源。 |
| IterSkipWhileState | <a id="symbol-65"></a>`Iter<T> source` | 被适配的源游标或连续存储。 |
| IterSkipWhileState | <a id="symbol-66"></a>`bool skipping` | 是否仍处于跳过前缀的阶段。 |
| IterSkipWhileState | <a id="symbol-67"></a>`bool fn(T) predicate` | 用于筛选或判断停止条件的回调。 |
| 模块 | <a id="symbol-68"></a>`struct IterTakeState<T>` | IterTakeState 的惰性状态，仅在 next 时执行回调或消费来源。 |
| IterTakeState | <a id="symbol-69"></a>`Iter<T> source` | 被适配的源游标或连续存储。 |
| IterTakeState | <a id="symbol-70"></a>`int64 remaining` | 尚需跳过或允许消费的元素数量。 |
| 模块 | <a id="symbol-71"></a>`struct IterSkipState<T>` | IterSkipState 的惰性状态，仅在 next 时执行回调或消费来源。 |
| IterSkipState | <a id="symbol-72"></a>`Iter<T> source` | 被适配的源游标或连续存储。 |
| IterSkipState | <a id="symbol-73"></a>`int64 remaining` | 尚需跳过或允许消费的元素数量。 |
| 模块 | <a id="symbol-74"></a>`struct IterChainState<T>` | IterChainState 的惰性状态，仅在 next 时执行回调或消费来源。 |
| IterChainState | <a id="symbol-75"></a>`Iter<T> left` | 第一个输入游标。 |
| IterChainState | <a id="symbol-76"></a>`Iter<T> right` | 第二个输入游标。 |
| IterChainState | <a id="symbol-77"></a>`bool switched` | 是否已切换到第二个输入游标。 |
| 模块 | <a id="symbol-78"></a>`struct IterZipState<T,U>` | IterZipState 的惰性状态，仅在 next 时执行回调或消费来源。 |
| IterZipState | <a id="symbol-79"></a>`Iter<T> left` | 第一个输入游标。 |
| IterZipState | <a id="symbol-80"></a>`Iter<U> right` | 第二个输入游标。 |
| 模块 | <a id="symbol-81"></a>`struct IterEnumerateState<T>` | IterEnumerateState 的惰性状态，仅在 next 时执行回调或消费来源。 |
| IterEnumerateState | <a id="symbol-82"></a>`Iter<T> source` | 被适配的源游标或连续存储。 |
| IterEnumerateState | <a id="symbol-83"></a>`int64 index` | 当前元素序号，从 0 开始。 |
| 模块 | <a id="symbol-84"></a>`struct IterStepState<T>` | IterStepState 的惰性状态，仅在 next 时执行回调或消费来源。 |
| IterStepState | <a id="symbol-85"></a>`Iter<T> source` | 被适配的源游标或连续存储。 |
| IterStepState | <a id="symbol-86"></a>`int64 step` | 每次推进的步长。 |
| IterStepState | <a id="symbol-87"></a>`bool started` | 是否已消费首个元素。 |
| 模块 | <a id="symbol-88"></a>`struct IterFuseState<T>` | IterFuseState 的惰性状态，仅在 next 时执行回调或消费来源。 |
| IterFuseState | <a id="symbol-89"></a>`Iter<T> source` | 被适配的源游标或连续存储。 |
| IterFuseState | <a id="symbol-90"></a>`bool done` | 游标是否已经结束。 |
| 模块 | <a id="symbol-91"></a>`struct IterInspectState<T>` | IterInspectState 的惰性状态，仅在 next 时执行回调或消费来源。 |
| IterInspectState | <a id="symbol-92"></a>`Iter<T> source` | 被适配的源游标或连续存储。 |
| IterInspectState | <a id="symbol-93"></a>`void fn(T) action` | 逐项执行的观察或处理回调。 |
| 模块 | <a id="symbol-94"></a>`struct IterCycleState<T>` | IterCycleState 的惰性状态，仅在 next 时执行回调或消费来源。 |
| IterCycleState | <a id="symbol-95"></a>`Iter<T> initial` | 用于重新开始遍历的初始游标。 |
| IterCycleState | <a id="symbol-96"></a>`Iter<T> current` | 当前迭代位置或正在消费的游标。 |
| IterCycleState | <a id="symbol-97"></a>`bool empty` | 输入是否已确认没有元素。 |
| 模块 | <a id="symbol-98"></a>`struct IterScanState<T,A,U>` | IterScanState 的惰性状态，仅在 next 时执行回调或消费来源。 |
| IterScanState | <a id="symbol-99"></a>`Iter<T> source` | 被适配的源游标或连续存储。 |
| IterScanState | <a id="symbol-100"></a>`A accumulator` | 扫描过程中保存的累积状态。 |
| IterScanState | <a id="symbol-101"></a>`Option<U> fn(A &mut, T) callback` | 宿主事件发生时执行的回调。 |
| 模块 | <a id="symbol-102"></a>`struct IterBufferState<T>` | 缓存有限来源，保留来源状态以延长元素引用的有效期。 |
| IterBufferState | <a id="symbol-103"></a>`List<T> values` | 按声明顺序保存的元素存储。 |
| IterBufferState | <a id="symbol-104"></a>`Any anchor` | 用于维持缓冲元素借用有效性的源状态。 |
| IterBufferState | <a id="symbol-105"></a>`int64 position` | 下一项在源存储中的位置。 |
| 模块 | <a id="symbol-106"></a>`struct IterConstListState<T>` | 持有列表只读租约的迭代状态，逐项返回 &const。 |
| IterConstListState | <a id="symbol-107"></a>`Any lease` | 保持源列表存储有效的迭代租约。 |
| IterConstListState | <a id="symbol-108"></a>`int64 position` | 下一项在源存储中的位置。 |
| 模块 | <a id="symbol-109"></a>`struct IterMutListState<T>` | 持有列表可写租约的迭代状态，逐项返回 &mut。 |
| IterMutListState | <a id="symbol-110"></a>`Any lease` | 保持源列表存储有效的迭代租约。 |
| IterMutListState | <a id="symbol-111"></a>`int64 position` | 下一项在源存储中的位置。 |
| 模块 | <a id="symbol-112"></a>`struct IterSpanState<T>` | 读取数组或 Span 的只读引用，来源必须覆盖游标生命周期。 |
| IterSpanState | <a id="symbol-113"></a>`T &const source` | 被适配的源游标或连续存储。 |
| IterSpanState | <a id="symbol-114"></a>`int64 length` | 连续存储中可访问的元素数量。 |
| IterSpanState | <a id="symbol-115"></a>`int64 position` | 下一项在源存储中的位置。 |
| 模块 | <a id="symbol-116"></a>`struct IterCharsState` | 按 Lepus 字符模型遍历字符串字节，持有独立字符串副本。 |
| IterCharsState | <a id="symbol-117"></a>`String source` | 被适配的源游标或连续存储。 |
| IterCharsState | <a id="symbol-118"></a>`int64 position` | 下一项在源存储中的位置。 |
| 模块 | <a id="symbol-119"></a>`struct IterRepeatState<T>` | 惰性无限重复一个值，可配合 take 创建有限输出。 |
| IterRepeatState | <a id="symbol-120"></a>`T value` | 保存的单个值。 |
| 模块 | <a id="symbol-121"></a>`trait Send` | 可跨任务传递的值标记接口；由编译器按字段/捕获自动推导。 |
| 模块 | <a id="symbol-122"></a>`trait Sync` | 可跨任务共享只读访问的值标记接口；由编译器按字段自动推导。 |
| 模块 | <a id="symbol-123"></a>`const int64 READY = 0` | 并发原语状态码。 |
| 模块 | <a id="symbol-124"></a>`const int64 TIMEOUT = 1` | 等待预算已耗尽，目标任务仍可能运行。 |
| 模块 | <a id="symbol-125"></a>`const int64 CLOSED = 2` | 队列已关闭且无可接收载荷。 |
| 模块 | <a id="symbol-126"></a>`const int64 CANCELLED = 3` | 任务已取消的状态常量，数值见所属模块声明。 |
| 模块 | <a id="symbol-127"></a>`const int64 FULL = 4` | 有界队列已满的状态常量。 |
| 模块 | <a id="symbol-128"></a>`const int64 FAILED = 5` | 任务失败的状态常量，数值见所属模块声明。 |
| 模块 | <a id="symbol-129"></a>`const int64 INVALID = 6` | 句柄无效的状态常量。 |
| 模块 | <a id="symbol-130"></a>`struct Arc<T>` | 原子引用计数共享所有权，等价于关键字类型 `T &arc`。 |
| 模块 | <a id="symbol-131"></a>`struct Weak<T>` | 弱引用，等价于关键字类型 `T &weak`；仅观察 Arc 载荷的存活状态。 |
| 模块 | <a id="symbol-132"></a>`@MoveOnly struct Atomic<T>` | 原子槽，等价于关键字类型 `T &atom`。 |
| 模块 | <a id="symbol-133"></a>`@MoveOnly struct ReadGuard<T>` | 读写锁读守卫；离开作用域自动释放读锁。 |
| 模块 | <a id="symbol-134"></a>`@MoveOnly struct WriteGuard<T>` | 读写锁写守卫；离开作用域自动释放写锁。 |
| 模块 | <a id="symbol-135"></a>`@MoveOnly struct RwLock<T>` | 读写锁保护的值，等价于关键字类型 `T &rwlock`。 |
| 模块 | <a id="symbol-136"></a>`@MoveOnly struct Mutex<T>` | 独占互斥锁保护的共享值。 |
| 模块 | <a id="symbol-137"></a>`struct Receive<T>` | 操作状态与载荷；仅在 READY 时读取 value。 |
| Receive | <a id="symbol-138"></a>`int64 status` | 统一操作状态码；载荷仅在 READY 时有效。 |
| Receive | <a id="symbol-139"></a>`T value` | 保存的单个值。 |
| 模块 | <a id="symbol-140"></a>`struct Sender<T>` | 通道发送端；复制发送端共享同一队列。 |
| 模块 | <a id="symbol-141"></a>`@MoveOnly struct Receiver<T>` | 通道接收端。 |
| 模块 | <a id="symbol-142"></a>`@MoveOnly struct Task<T>` | 任务句柄：等待任务完成并取回结果。 |
| 模块 | <a id="symbol-143"></a>`trait Drop` | 显式释放拥有资源的析构协议。 |
| 模块 | <a id="symbol-144"></a>`trait Closeable` | 关闭外部资源的协议。 |
| 模块 | <a id="symbol-145"></a>`struct List<T>` | 可变长度的顺序值容器，支持按下标访问、追加、删除与复制。 |
| 模块 | <a id="symbol-146"></a>`struct Set<T>` | 保存唯一元素的值集合，支持存在检查和集合运算。 |
| 模块 | <a id="symbol-147"></a>`struct Map<K,V>` | 从唯一键到值的映射，支持键查询和按遍历位置读取。 |
| 模块 | <a id="symbol-148"></a>`struct Any` | 拥有一个装箱值的类型擦除容器；通过类型检查安全读取。 |
| 模块 | <a id="symbol-149"></a>`trait Add<R,T>` | 左操作数的加法重载接口。 |
| 模块 | <a id="symbol-150"></a>`trait RightAdd<R,T>` | 右操作数的加法重载接口。 |
| 模块 | <a id="symbol-151"></a>`trait Subtract<R,T>` | 左操作数的减法重载接口。 |
| 模块 | <a id="symbol-152"></a>`trait RightSubtract<R,T>` | 右操作数的减法重载接口。 |
| 模块 | <a id="symbol-153"></a>`trait Multiply<R,T>` | 左操作数的乘法重载接口。 |
| 模块 | <a id="symbol-154"></a>`trait RightMultiply<R,T>` | 右操作数的乘法重载接口。 |
| 模块 | <a id="symbol-155"></a>`trait Divide<R,T>` | 左操作数的除法重载接口。 |
| 模块 | <a id="symbol-156"></a>`trait RightDivide<R,T>` | 右操作数的除法重载接口。 |
| 模块 | <a id="symbol-157"></a>`trait Modulo<R,T>` | 左操作数的取模重载接口。 |
| 模块 | <a id="symbol-158"></a>`trait RightModulo<R,T>` | 右操作数的取模重载接口。 |
| 模块 | <a id="symbol-159"></a>`trait Equal<R,T>` | 左操作数的相等比较重载接口。 |
| 模块 | <a id="symbol-160"></a>`trait RightEqual<R,T>` | 右操作数的相等比较重载接口。 |
| 模块 | <a id="symbol-161"></a>`trait NotEqual<R,T>` | 左操作数的不等比较重载接口。 |
| 模块 | <a id="symbol-162"></a>`trait RightNotEqual<R,T>` | 右操作数的不等比较重载接口。 |
| 模块 | <a id="symbol-163"></a>`trait Less<R,T>` | 左操作数的小于比较重载接口。 |
| 模块 | <a id="symbol-164"></a>`trait RightLess<R,T>` | 右操作数的小于比较重载接口。 |
| 模块 | <a id="symbol-165"></a>`trait LessOrEqual<R,T>` | 左操作数的小于等于比较重载接口。 |
| 模块 | <a id="symbol-166"></a>`trait RightLessOrEqual<R,T>` | 右操作数的小于等于比较重载接口。 |
| 模块 | <a id="symbol-167"></a>`trait Greater<R,T>` | 左操作数的大于比较重载接口。 |
| 模块 | <a id="symbol-168"></a>`trait RightGreater<R,T>` | 右操作数的大于比较重载接口。 |
| 模块 | <a id="symbol-169"></a>`trait GreaterOrEqual<R,T>` | 左操作数的大于等于比较重载接口。 |
| 模块 | <a id="symbol-170"></a>`trait RightGreaterOrEqual<R,T>` | 右操作数的大于等于比较重载接口。 |
| 模块 | <a id="symbol-171"></a>`trait And<R,T>` | 左操作数的按位与重载接口。 |
| 模块 | <a id="symbol-172"></a>`trait RightAnd<R,T>` | 右操作数的按位与重载接口。 |
| 模块 | <a id="symbol-173"></a>`trait Or<R,T>` | 左操作数的按位或重载接口。 |
| 模块 | <a id="symbol-174"></a>`trait RightOr<R,T>` | 右操作数的按位或重载接口。 |
| 模块 | <a id="symbol-175"></a>`trait Xor<R,T>` | 左操作数的按位异或重载接口。 |
| 模块 | <a id="symbol-176"></a>`trait RightXor<R,T>` | 右操作数的按位异或重载接口。 |
| 模块 | <a id="symbol-177"></a>`trait ShiftLeft<R,T>` | 左操作数的左移重载接口。 |
| 模块 | <a id="symbol-178"></a>`trait RightShiftLeft<R,T>` | 右操作数的左移重载接口。 |
| 模块 | <a id="symbol-179"></a>`trait ShiftRight<R,T>` | 左操作数的右移重载接口。 |
| 模块 | <a id="symbol-180"></a>`trait RightShiftRight<R,T>` | 右操作数的右移重载接口。 |
| 模块 | <a id="symbol-181"></a>`trait Negate<R,T>` | 左操作数的取负重载接口。 |
| 模块 | <a id="symbol-182"></a>`trait BitNot<R,T>` | 左操作数的按位取反重载接口。 |
| 模块 | <a id="symbol-183"></a>`trait Positive<R,T>` | 左操作数的取正重载接口。 |
| 模块 | <a id="symbol-184"></a>`trait Hash<T>` | 为值提供哈希计算的接口。 |
| 模块 | <a id="symbol-185"></a>`trait Copy<T>` | 显式独立值复制协议，不改变赋值规则。 |
| 模块 | <a id="symbol-186"></a>`trait ExplicitConvert<T>` | 显式类型转换的接口。 |
| 模块 | <a id="symbol-187"></a>`trait ImplicitConvert<T>` | 隐式类型转换的接口。 |
| 模块 | <a id="symbol-188"></a>`trait Index<R,T>` | 自定义下标访问接口；与小写 index 连续存储函数区分。 |
| 模块 | <a id="symbol-189"></a>`trait Iterator<R>` | 供 for-in 获取和推进迭代状态的接口。 |

## 函数索引

| 名称 | 声明 |
| --- | --- |
| [rawSize](#api-0) | `fn rawSize<T>() -> int64` |
| [String::length](#api-1) | `fn length() -> int64` |
| [String::size](#api-2) | `fn size() -> int64` |
| [String::byteLength](#api-3) | `fn byteLength() -> int64` |
| [String::capacity](#api-4) | `fn capacity() -> int64` |
| [String::maxCapacity](#api-5) | `fn maxCapacity() -> int64` |
| [String::reserve](#api-6) | `fn reserve(int64 bytes)` |
| [String::append](#api-7) | `fn append(String text)` |
| [String::clear](#api-8) | `fn clear()` |
| [String::truncate](#api-9) | `fn truncate(int64 bytes)` |
| [String::isEmpty](#api-10) | `fn isEmpty() -> bool` |
| [String::isBlank](#api-11) | `fn isBlank() -> bool` |
| [String::isDigit](#api-12) | `fn isDigit() -> bool` |
| [String::isAlpha](#api-13) | `fn isAlpha() -> bool` |
| [String::isAlnum](#api-14) | `fn isAlnum() -> bool` |
| [String::isAscii](#api-15) | `fn isAscii() -> bool` |
| [String::charLength](#api-16) | `fn charLength() -> int64` |
| [String::indexOf](#api-17) | `fn indexOf(String text, int64 start = 0) -> int64` |
| [String::lastIndexOf](#api-18) | `fn lastIndexOf(String text, int64 start = 0 - 1) -> int64` |
| [String::contains](#api-19) | `fn contains(String text) -> bool` |
| [String::startsWith](#api-20) | `fn startsWith(String text) -> bool` |
| [String::endsWith](#api-21) | `fn endsWith(String text) -> bool` |
| [String::count](#api-22) | `fn count(String text) -> int64` |
| [String::compare](#api-23) | `fn compare(String text) -> int64` |
| [String::byteAt](#api-24) | `fn byteAt(int64 index) -> Option<uint8>` |
| [String::substring](#api-25) | `fn substring(int64 start, int64 count = 0 - 1) -> String` |
| [String::slice](#api-26) | `fn slice(int64 start, int64 end) -> String` |
| [String::left](#api-27) | `fn left(int64 count) -> String` |
| [String::right](#api-28) | `fn right(int64 count) -> String` |
| [String::trim](#api-29) | `fn trim() -> String` |
| [String::trimStart](#api-30) | `fn trimStart() -> String` |
| [String::trimEnd](#api-31) | `fn trimEnd() -> String` |
| [String::toLower](#api-32) | `fn toLower() -> String` |
| [String::toUpper](#api-33) | `fn toUpper() -> String` |
| [String::replaceFirst](#api-34) | `fn replaceFirst(String before, String after) -> String` |
| [String::replaceAll](#api-35) | `fn replaceAll(String before, String after) -> String` |
| [String::replace](#api-36) | `fn replace(String before, String after) -> String` |
| [String::repeat](#api-37) | `fn repeat(int64 count) -> String` |
| [String::reverse](#api-38) | `fn reverse() -> String` |
| [String::padStart](#api-39) | `fn padStart(int64 length, String fill = " ") -> String` |
| [String::padEnd](#api-40) | `fn padEnd(int64 length, String fill = " ") -> String` |
| [String::removePrefix](#api-41) | `fn removePrefix(String prefix) -> String` |
| [String::removeSuffix](#api-42) | `fn removeSuffix(String suffix) -> String` |
| [String::insert](#api-43) | `fn insert(int64 index, String text) -> String` |
| [String::remove](#api-44) | `fn remove(int64 start, int64 count = 0 - 1) -> String` |
| [String::utf8Substring](#api-45) | `fn utf8Substring(int64 start, int64 count = 0 - 1) -> String` |
| [String::charAt](#api-46) | `fn charAt(int64 index) -> Option<String>` |
| [String::split](#api-47) | `fn split(String separator, bool keepEmpty = true) -> List<String>` |
| [String::splitWhitespace](#api-48) | `fn splitWhitespace() -> List<String>` |
| [String::lines](#api-49) | `fn lines(bool keepEmpty = true) -> List<String>` |
| [String::unicodeChars](#api-50) | `fn unicodeChars() -> List<String>` |
| [String::bytes](#api-51) | `fn bytes() -> List<uint8>` |
| [String::join](#api-52) | `fn join(List<String> items) -> String` |
| [String::concat](#api-53) | `fn concat(String text) -> String` |
| [String::prepend](#api-54) | `fn prepend(String text) -> String` |
| [Debug::debug](#api-55) | `fn debug() -> String` |
| [Error::toString](#api-56) | `fn toString() -> String` |
| [MessageError::toString](#api-57) | `fn toString() -> String` |
| [MessageError::from](#api-58) | `static fn from(String text) -> MessageError` |
| [File::print](#api-59) | `fn print(String text) -> int64` |
| [File::println](#api-60) | `fn println(String text = "") -> int64` |
| [readLine](#api-61) | `fn readLine() -> String` |
| [readLines](#api-62) | `fn readLines(int32 N) -> String` |
| [readLines](#api-63) | `fn readLines(int64 N) -> String` |
| [toInt32](#api-64) | `fn toInt32(float64 value) -> Option<int32>` |
| [toInt32](#api-65) | `fn toInt32(float32 value) -> Option<int32>` |
| [toInt64](#api-66) | `fn toInt64(float64 value) -> int64` |
| [toInt64](#api-67) | `fn toInt64(float32 value) -> int64` |
| [float32ToBytes](#api-68) | `fn float32ToBytes(float32 value, bool bigEndian) -> List<uint8>` |
| [float32ToBytes](#api-69) | `fn float32ToBytes(float32 value) -> List<uint8>` |
| [bytesToFloat32](#api-70) | `fn bytesToFloat32(List<uint8> bytes, bool bigEndian) -> Option<float32>` |
| [bytesToFloat32](#api-71) | `fn bytesToFloat32(List<uint8> bytes) -> Option<float32>` |
| [bytesToFloat32](#api-72) | `fn bytesToFloat32(uint8 &const bytes, int64 count, bool bigEndian) -> Option<float32>` |
| [bytesToFloat32](#api-73) | `fn bytesToFloat32(uint8 &const bytes, int64 count) -> Option<float32>` |
| [bytesToFloat32](#api-74) | `fn bytesToFloat32(uint8 bytes[], bool bigEndian) -> Option<float32>` |
| [bytesToFloat32](#api-75) | `fn bytesToFloat32(uint8 bytes[]) -> Option<float32>` |
| [float32ToBytes](#api-76) | `fn float32ToBytes(float32 value, uint8 &mut bytes, int64 count, bool bigEndian) -> bool` |
| [float32ToBytes](#api-77) | `fn float32ToBytes(float32 value, uint8 &mut bytes, int64 count) -> bool` |
| [float32ToBytes](#api-78) | `fn float32ToBytes(float32 value, uint8[] &mut bytes, bool bigEndian) -> bool` |
| [float32ToBytes](#api-79) | `fn float32ToBytes(float32 value, uint8[] &mut bytes) -> bool` |
| [float64ToBytes](#api-80) | `fn float64ToBytes(float64 value, bool bigEndian) -> List<uint8>` |
| [float64ToBytes](#api-81) | `fn float64ToBytes(float64 value) -> List<uint8>` |
| [bytesToFloat64](#api-82) | `fn bytesToFloat64(List<uint8> bytes, bool bigEndian) -> Option<float64>` |
| [bytesToFloat64](#api-83) | `fn bytesToFloat64(List<uint8> bytes) -> Option<float64>` |
| [bytesToFloat64](#api-84) | `fn bytesToFloat64(uint8 &const bytes, int64 count, bool bigEndian) -> Option<float64>` |
| [bytesToFloat64](#api-85) | `fn bytesToFloat64(uint8 &const bytes, int64 count) -> Option<float64>` |
| [bytesToFloat64](#api-86) | `fn bytesToFloat64(uint8 bytes[], bool bigEndian) -> Option<float64>` |
| [bytesToFloat64](#api-87) | `fn bytesToFloat64(uint8 bytes[]) -> Option<float64>` |
| [float64ToBytes](#api-88) | `fn float64ToBytes(float64 value, uint8 &mut bytes, int64 count, bool bigEndian) -> bool` |
| [float64ToBytes](#api-89) | `fn float64ToBytes(float64 value, uint8 &mut bytes, int64 count) -> bool` |
| [float64ToBytes](#api-90) | `fn float64ToBytes(float64 value, uint8[] &mut bytes, bool bigEndian) -> bool` |
| [float64ToBytes](#api-91) | `fn float64ToBytes(float64 value, uint8[] &mut bytes) -> bool` |
| [assert](#api-92) | `fn assert(bool condition)` |
| [assert](#api-93) | `fn assert(bool condition, String message)` |
| [assert](#api-94) | `fn assert(bool condition, int64 line)` |
| [assert](#api-95) | `fn assert(bool condition, String message, int64 line)` |
| [Try::branch](#api-96) | `fn branch() -> TryBranch<T, R>` |
| [TryMove::intoBranch](#api-97) | `fn intoBranch() -> TryBranch<T, R>` |
| [FromResidual::fromResidual](#api-98) | `static fn fromResidual(R residual) -> F` |
| [Option::branch](#api-99) | `fn branch() -> TryBranch<T, NoneResidual>` |
| [Option::intoBranch](#api-100) | `fn intoBranch() -> TryBranch<T, NoneResidual>` |
| [Option::fromResidual](#api-101) | `static fn fromResidual(NoneResidual residual) -> Option<T>` |
| [Option::isValue](#api-102) | `fn isValue() -> bool` |
| [Option::isNone](#api-103) | `fn isNone() -> bool` |
| [Option::take](#api-104) | `fn take() -> T` |
| [Option::unwrap](#api-105) | `fn unwrap() -> T` |
| [Option::unwrapOr](#api-106) | `fn unwrapOr(T fallback) -> T` |
| [Option::expect](#api-107) | `fn expect(String message) -> T` |
| [Option::transform](#api-108) | `fn transform(T fn(T) mapper) -> Option<T>` |
| [Option::andThen](#api-109) | `fn andThen(Option<T> fn(T) mapper) -> Option<T>` |
| [Result::branch](#api-110) | `fn branch() -> TryBranch<T, ErrorResidual<E>>` |
| [Result::intoBranch](#api-111) | `fn intoBranch() -> TryBranch<T, ErrorResidual<E>>` |
| [Result::fromResidual](#api-112) | `static fn fromResidual(ErrorResidual<E> residual) -> Result<T,E>` |
| [Result::ok](#api-113) | `fn ok() -> Option<T>` |
| [Result::isOk](#api-114) | `fn isOk() -> bool` |
| [Result::isErr](#api-115) | `fn isErr() -> bool` |
| [Result::take](#api-116) | `fn take() -> T` |
| [Result::unwrap](#api-117) | `fn unwrap() -> T` |
| [Result::unwrapOr](#api-118) | `fn unwrapOr(T fallback) -> T` |
| [Result::expect](#api-119) | `fn expect(String message) -> T` |
| [Result::takeError](#api-120) | `fn takeError() -> E` |
| [Result::error](#api-121) | `fn error() -> E` |
| [Result::transform](#api-122) | `fn transform(T fn(T) mapper) -> Result<T, E>` |
| [Result::andThen](#api-123) | `fn andThen(Result<T, E> fn(T) mapper) -> Result<T, E>` |
| [NextValue::nextValue](#api-124) | `fn nextValue(T end, bool inclusive) -> Option<T>` |
| [Pair::create](#api-125) | `static fn create(K first, V second) -> Pair<K, V>` |
| [Pair::create](#api-126) | `static fn create((K, V) value) -> Pair<K, V>` |
| [Pair::toTuple](#api-127) | `fn toTuple() -> (K, V)` |
| [isType](#api-128) | `fn isType<T>(Any &const value) -> bool` |
| [tryGet](#api-129) | `fn tryGet<T>(Any &const value) -> Option<T>` |
| [tryGetReference](#api-130) | `fn tryGetReference<T>(Any &const value) -> Option<T &const>` |
| [tryGetMut](#api-131) | `fn tryGetMut<T>(Any &mut value) -> Option<T &mut>` |
| [stringBytes](#api-132) | `fn stringBytes(String text) -> List<uint8>` |
| [BarePtr::leftAdd](#api-133) | `fn leftAdd(int64 elements) -> BarePtr<T>` |
| [BarePtr::rightAdd](#api-134) | `fn rightAdd(int64 elements) -> BarePtr<T>` |
| [BarePtr::leftSub](#api-135) | `fn leftSub(int64 elements) -> BarePtr<T>` |
| [BarePtr::leftSub](#api-136) | `fn leftSub(BarePtr<T> other) -> int64` |
| [barePointer](#api-137) | `unsafe fn barePointer<T>(RawPtr<T> pointer) -> BarePtr<T>` |
| [pointerFromAddress](#api-138) | `unsafe fn pointerFromAddress<T>(int64 address) -> BarePtr<T>` |
| [dereference](#api-139) | `unsafe fn dereference<T>(BarePtr<T> pointer) -> T &mut` |
| [memcpy](#api-140) | `unsafe fn memcpy<T,U>(BarePtr<T> destination, BarePtr<U> source, int64 bytes)` |
| [memset](#api-141) | `unsafe fn memset<T>(BarePtr<T> destination, uint8 value, int64 bytes)` |
| [initAt](#api-142) | `unsafe fn initAt<T>(RawPtr<T> pointer, T value)` |
| [readAt](#api-143) | `unsafe fn readAt<T>(RawPtr<T> pointer) -> T` |
| [borrowAt](#api-144) | `unsafe fn borrowAt<T>(RawPtr<T> pointer) -> T &mut` |
| [withBorrowAt](#api-145) | `unsafe fn withBorrowAt<T>(RawPtr<T> pointer, void fn(T &mut) use)` |
| [takeAt](#api-146) | `unsafe fn takeAt<T>(RawPtr<T> pointer) -> T` |
| [dropAt](#api-147) | `unsafe fn dropAt<T>(RawPtr<T> pointer)` |
| [relocateNonOverlapping](#api-148) | `unsafe fn relocateNonOverlapping<T>(RawPtr<T> destination, RawPtr<T> source, int64 count)` |
| [RawStorage::allocate](#api-149) | `static fn allocate(int64 capacity) -> RawStorage<T>` |
| [RawStorage::capacity](#api-150) | `fn capacity() -> int64` |
| [RawStorage::pointer](#api-151) | `fn pointer(int64 index) -> RawPtr<T>` |
| [RawStorage::isInitialized](#api-152) | `fn isInitialized(int64 index) -> bool` |
| [RawStorage::close](#api-153) | `fn close()` |
| [Box::newBox](#api-154) | `static fn newBox(T value) -> Box<T>` |
| [Box::isEmpty](#api-155) | `fn isEmpty() -> bool` |
| [Box::get](#api-156) | `fn get() -> T` |
| [Box::take](#api-157) | `fn take() -> T` |
| [Box::close](#api-158) | `fn close()` |
| [IterNext::next](#api-159) | `fn next() -> Option<T>` |
| [IterNext::sizeHint](#api-160) | `fn sizeHint() -> (int64, Option<int64>)` |
| [Iter::peek](#api-161) | `fn peek() -> Option<T>` |
| [Iter::next](#api-162) | `fn next() -> Option<T>` |
| [Iter::sizeHint](#api-163) | `fn sizeHint() -> (int64, Option<int64>)` |
| [Iter::iterator](#api-164) | `fn iterator(int64 index) -> Option<T>` |
| [Iter::count](#api-165) | `fn count() -> int64` |
| [Iter::nth](#api-166) | `fn nth(int64 index) -> Option<T>` |
| [Iter::last](#api-167) | `fn last() -> Option<T>` |
| [Iter::all](#api-168) | `fn all(bool fn(T) predicate) -> bool` |
| [Iter::any](#api-169) | `fn any(bool fn(T) predicate) -> bool` |
| [Iter::find](#api-170) | `fn find(bool fn(T) predicate) -> Option<T>` |
| [Iter::forEach](#api-171) | `fn forEach(void fn(T) action)` |
| [fromState](#api-172) | `fn fromState<T,S>(S state) -> Iter<T>` |
| [IteratorValueState::next](#api-173) | `fn next() -> Option<T>` |
| [IteratorValueState::sizeHint](#api-174) | `fn sizeHint() -> (int64, Option<int64>)` |
| [fromIterator](#api-175) | `fn fromIterator<T,S : Iterator<T>>(S source) -> Iter<T>` |
| [IterListState::next](#api-176) | `fn next() -> Option<T>` |
| [IterListState::sizeHint](#api-177) | `fn sizeHint() -> (int64, Option<int64>)` |
| [fromList](#api-178) | `fn fromList<T>(List<T> values) -> Iter<T>` |
| [IterRangeState::next](#api-179) | `fn next() -> Option<int64>` |
| [IterRangeState::sizeHint](#api-180) | `fn sizeHint() -> (int64, Option<int64>)` |
| [intIter](#api-181) | `fn intIter(int64 start, int64 stop, int64 step) -> Iter<int64>` |
| [intIter](#api-182) | `fn intIter(int64 start, int64 stop) -> Iter<int64>` |
| [IterMapState::next](#api-183) | `fn next() -> Option<U>` |
| [IterMapState::sizeHint](#api-184) | `fn sizeHint() -> (int64, Option<int64>)` |
| [map](#api-185) | `fn map<T,U>(Iter<T> source, U fn(T) callback) -> Iter<U>` |
| [IterFilterState::next](#api-186) | `fn next() -> Option<T>` |
| [IterFilterState::sizeHint](#api-187) | `fn sizeHint() -> (int64, Option<int64>)` |
| [filter](#api-188) | `fn filter<T>(Iter<T> source, bool fn(T) predicate) -> Iter<T>` |
| [IterFilterMapState::next](#api-189) | `fn next() -> Option<U>` |
| [IterFilterMapState::sizeHint](#api-190) | `fn sizeHint() -> (int64, Option<int64>)` |
| [filterMap](#api-191) | `fn filterMap<T,U>(Iter<T> source, Option<U> fn(T) callback) -> Iter<U>` |
| [IterMapWhileState::next](#api-192) | `fn next() -> Option<U>` |
| [IterMapWhileState::sizeHint](#api-193) | `fn sizeHint() -> (int64, Option<int64>)` |
| [mapWhile](#api-194) | `fn mapWhile<T,U>(Iter<T> source, Option<U> fn(T) callback) -> Iter<U>` |
| [IterTakeWhileState::next](#api-195) | `fn next() -> Option<T>` |
| [IterTakeWhileState::sizeHint](#api-196) | `fn sizeHint() -> (int64, Option<int64>)` |
| [takeWhile](#api-197) | `fn takeWhile<T>(Iter<T> source, bool fn(T) predicate) -> Iter<T>` |
| [IterSkipWhileState::next](#api-198) | `fn next() -> Option<T>` |
| [IterSkipWhileState::sizeHint](#api-199) | `fn sizeHint() -> (int64, Option<int64>)` |
| [skipWhile](#api-200) | `fn skipWhile<T>(Iter<T> source, bool fn(T) predicate) -> Iter<T>` |
| [IterTakeState::next](#api-201) | `fn next() -> Option<T>` |
| [IterTakeState::sizeHint](#api-202) | `fn sizeHint() -> (int64, Option<int64>)` |
| [take](#api-203) | `fn take<T>(Iter<T> source, int64 amount) -> Iter<T>` |
| [IterSkipState::next](#api-204) | `fn next() -> Option<T>` |
| [IterSkipState::sizeHint](#api-205) | `fn sizeHint() -> (int64, Option<int64>)` |
| [skip](#api-206) | `fn skip<T>(Iter<T> source, int64 amount) -> Iter<T>` |
| [IterChainState::next](#api-207) | `fn next() -> Option<T>` |
| [IterChainState::sizeHint](#api-208) | `fn sizeHint() -> (int64, Option<int64>)` |
| [chain](#api-209) | `fn chain<T>(Iter<T> left, Iter<T> right) -> Iter<T>` |
| [IterZipState::next](#api-210) | `fn next() -> Option<(T,U)>` |
| [IterZipState::sizeHint](#api-211) | `fn sizeHint() -> (int64, Option<int64>)` |
| [zip](#api-212) | `fn zip<T,U>(Iter<T> left, Iter<U> right) -> Iter<(T,U)>` |
| [IterEnumerateState::next](#api-213) | `fn next() -> Option<(int64,T)>` |
| [IterEnumerateState::sizeHint](#api-214) | `fn sizeHint() -> (int64, Option<int64>)` |
| [enumerate](#api-215) | `fn enumerate<T>(Iter<T> source) -> Iter<(int64,T)>` |
| [IterStepState::next](#api-216) | `fn next() -> Option<T>` |
| [IterStepState::sizeHint](#api-217) | `fn sizeHint() -> (int64, Option<int64>)` |
| [stepBy](#api-218) | `fn stepBy<T>(Iter<T> source, int64 step) -> Iter<T>` |
| [IterFuseState::next](#api-219) | `fn next() -> Option<T>` |
| [IterFuseState::sizeHint](#api-220) | `fn sizeHint() -> (int64, Option<int64>)` |
| [fuse](#api-221) | `fn fuse<T>(Iter<T> source) -> Iter<T>` |
| [IterInspectState::next](#api-222) | `fn next() -> Option<T>` |
| [IterInspectState::sizeHint](#api-223) | `fn sizeHint() -> (int64, Option<int64>)` |
| [inspect](#api-224) | `fn inspect<T>(Iter<T> source, void fn(T) action) -> Iter<T>` |
| [IterCycleState::next](#api-225) | `fn next() -> Option<T>` |
| [IterCycleState::sizeHint](#api-226) | `fn sizeHint() -> (int64, Option<int64>)` |
| [cycle](#api-227) | `fn cycle<T>(Iter<T> source) -> Iter<T>` |
| [IterScanState::next](#api-228) | `fn next() -> Option<U>` |
| [IterScanState::sizeHint](#api-229) | `fn sizeHint() -> (int64, Option<int64>)` |
| [scan](#api-230) | `fn scan<T,A,U>(Iter<T> source, A initial, Option<U> fn(A &mut, T) callback) -> Iter<U>` |
| [collect](#api-231) | `fn collect<T>(Iter<T> source) -> List<T>` |
| [fold](#api-232) | `fn fold<T,A>(Iter<T> source, A initial, A fn(A, T) callback) -> A` |
| [tryFold](#api-233) | `fn tryFold<T,A,E>(Iter<T> source, A initial, Result<A,E> fn(A, T) callback) -> Result<A,E>` |
| [findMap](#api-234) | `fn findMap<T,U>(Iter<T> source, Option<U> fn(T) callback) -> Option<U>` |
| [sameItems](#api-235) | `fn sameItems<T>(Iter<T> left, Iter<T> right) -> bool` |
| [IterBufferState::next](#api-236) | `fn next() -> Option<T>` |
| [IterBufferState::sizeHint](#api-237) | `fn sizeHint() -> (int64,Option<int64>)` |
| [rev](#api-238) | `fn rev<T>(Iter<T> source) -> Iter<T>` |
| [peekingTakeWhile](#api-239) | `fn peekingTakeWhile<T>(Iter<T> source, bool fn(T) predicate) -> (Iter<T>,Iter<T>)` |
| [countIter](#api-240) | `fn countIter<T>(Iter<T> &mut source) -> int64` |
| [nth](#api-241) | `fn nth<T>(Iter<T> &mut source, int64 index) -> Option<T>` |
| [last](#api-242) | `fn last<T>(Iter<T> &mut source) -> Option<T>` |
| [all](#api-243) | `fn all<T>(Iter<T> &mut source, bool fn(T) predicate) -> bool` |
| [any](#api-244) | `fn any<T>(Iter<T> &mut source, bool fn(T) predicate) -> bool` |
| [find](#api-245) | `fn find<T>(Iter<T> &mut source, bool fn(T) predicate) -> Option<T>` |
| [forEach](#api-246) | `fn forEach<T>(Iter<T> &mut source, void fn(T) action)` |
| [listIntoIter](#api-247) | `fn listIntoIter<T>(List<T> &mut source) -> Iter<T>` |
| [fromRange](#api-248) | `fn fromRange(std::core::__Range source) -> Iter<int64>` |
| [IterConstListState::next](#api-249) | `fn next() -> Option<T &const>` |
| [IterConstListState::sizeHint](#api-250) | `fn sizeHint() -> (int64, Option<int64>)` |
| [IterMutListState::next](#api-251) | `fn next() -> Option<T &mut>` |
| [IterMutListState::sizeHint](#api-252) | `fn sizeHint() -> (int64, Option<int64>)` |
| [listIter](#api-253) | `fn listIter<T>(List<T> &const source) -> Iter<T &const>` |
| [listIterMut](#api-254) | `fn listIterMut<T>(List<T> &mut source) -> Iter<T &mut>` |
| [setIntoIter](#api-255) | `fn setIntoIter<T>(Set<T> &mut source) -> Iter<T>` |
| [setIter](#api-256) | `fn setIter<T>(Set<T> &const source) -> Iter<T>` |
| [mapIntoIter](#api-257) | `fn mapIntoIter<K,V>(Map<K,V> &mut source) -> Iter<Pair<K,V>>` |
| [mapIter](#api-258) | `fn mapIter<K,V>(Map<K,V> &const source) -> Iter<Pair<K,V>>` |
| [IterSpanState::next](#api-259) | `fn next() -> Option<T &const>` |
| [IterSpanState::sizeHint](#api-260) | `fn sizeHint() -> (int64, Option<int64>)` |
| [fromSpan](#api-261) | `fn fromSpan<T>(T &const source, int64 length) -> Iter<T &const>` |
| [IterCharsState::next](#api-262) | `fn next() -> Option<char>` |
| [IterCharsState::sizeHint](#api-263) | `fn sizeHint() -> (int64, Option<int64>)` |
| [chars](#api-264) | `fn chars(String source) -> Iter<char>` |
| [IterRepeatState::next](#api-265) | `fn next() -> Option<T>` |
| [IterRepeatState::sizeHint](#api-266) | `fn sizeHint() -> (int64, Option<int64>)` |
| [repeat](#api-267) | `fn repeat<T>(T value) -> Iter<T>` |
| [groupBy](#api-268) | `fn groupBy<T,K>(Iter<T> source, K fn(T) key_of) -> Map<K,List<T>>` |
| [chunk](#api-269) | `fn chunk<T>(Iter<T> source, int64 length) -> Iter<List<T>>` |
| [Arc::create](#api-270) | `static fn create(T value) -> Arc<T>` |
| [Arc::isEmpty](#api-271) | `fn isEmpty() -> bool` |
| [Arc::clone](#api-272) | `fn clone() -> Arc<T>` |
| [Arc::get](#api-273) | `fn get() -> T` |
| [Arc::downgrade](#api-274) | `fn downgrade() -> Weak<T>` |
| [Arc::close](#api-275) | `fn close()` |
| [Weak::isExpired](#api-276) | `fn isExpired() -> bool` |
| [Weak::upgrade](#api-277) | `fn upgrade() -> Arc<T>` |
| [Weak::close](#api-278) | `fn close()` |
| [Atomic::create](#api-279) | `static fn create(T value) -> Atomic<T>` |
| [Atomic::load](#api-280) | `fn load() -> T` |
| [Atomic::store](#api-281) | `fn store(T value)` |
| [Atomic::swap](#api-282) | `fn swap(T value) -> T` |
| [Atomic::fetchAdd](#api-283) | `fn fetchAdd(int64 delta) -> int64` |
| [Atomic::compareExchange](#api-284) | `fn compareExchange(int64 expected, int64 desired) -> bool` |
| [Atomic::id](#api-285) | `fn id() -> int64` |
| [ReadGuard::get](#api-286) | `fn get() -> T` |
| [ReadGuard::drop](#api-287) | `fn drop()` |
| [WriteGuard::get](#api-288) | `fn get() -> T` |
| [WriteGuard::set](#api-289) | `fn set(T value)` |
| [WriteGuard::drop](#api-290) | `fn drop()` |
| [RwLock::create](#api-291) | `static fn create(T value) -> RwLock<T>` |
| [RwLock::read](#api-292) | `fn read() -> ReadGuard<T>` |
| [RwLock::write](#api-293) | `fn write() -> WriteGuard<T>` |
| [RwLock::withRead](#api-294) | `fn withRead<R>(R fn(T &const) action) -> R` |
| [RwLock::withWrite](#api-295) | `fn withWrite<R>(R fn(T &mut) action) -> R` |
| [Mutex::create](#api-296) | `static fn create(T value) -> Mutex<T>` |
| [Mutex::lock](#api-297) | `fn lock() -> WriteGuard<T>` |
| [Mutex::withLock](#api-298) | `fn withLock<R>(R fn(T &mut) action) -> R` |
| [Receive::isReady](#api-299) | `fn isReady() -> bool` |
| [Sender::send](#api-300) | `fn send(T value) -> int64` |
| [Sender::trySend](#api-301) | `fn trySend(T value) -> int64` |
| [Sender::sendFor](#api-302) | `fn sendFor(T value, int64 millis) -> int64` |
| [Sender::close](#api-303) | `fn close()` |
| [Receiver::receiveFor](#api-304) | `fn receiveFor(int64 millis) -> Receive<T>` |
| [Receiver::receive](#api-305) | `fn receive() -> Receive<T>` |
| [Receiver::tryReceive](#api-306) | `fn tryReceive() -> Receive<T>` |
| [Receiver::close](#api-307) | `fn close()` |
| [channel](#api-308) | `fn channel<T>(int64 capacity) -> (Sender<T>, Receiver<T>)` |
| [Task::join](#api-309) | `fn join() -> T` |
| [Task::cancel](#api-310) | `fn cancel()` |
| [Task::isFinished](#api-311) | `fn isFinished() -> bool` |
| [Task::detach](#api-312) | `fn detach()` |
| [spawn](#api-313) | `fn spawn<T>(T fn() work) -> Task<T>` |
| [stopRequested](#api-314) | `fn stopRequested() -> bool` |
| [sleepFor](#api-315) | `fn sleepFor(int64 millis) -> int64` |
| [spawnWith](#api-316) | `fn spawnWith<T,A>(A argument, T fn(A) work) -> Task<T>` |
| [range](#api-317) | `fn range(int64 start, int64 stop) -> __Range` |
| [range](#api-318) | `fn range(int64 start, int64 stop, int64 step) -> __Range` |
| [rangeEq](#api-319) | `fn rangeEq(int64 start, int64 stop) -> __Interval_int64` |
| [Drop::drop](#api-320) | `fn drop()` |
| [Closeable::close](#api-321) | `fn close()` |
| [print](#api-322) | `fn print(String format, Any args...) -> int64` |
| [println](#api-323) | `fn println(String format, Any args...) -> int64` |
| [eprint](#api-324) | `fn eprint(String format, Any args...) -> int64` |
| [eprintln](#api-325) | `fn eprintln(String format, Any args...) -> int64` |
| [format](#api-326) | `fn format(String format, Any args...) -> String` |
| [putChar](#api-327) | `fn putChar(char value) -> int64` |
| [pause](#api-328) | `fn pause() -> int64` |
| [inputLine](#api-329) | `fn inputLine() -> String` |
| [inputInt](#api-330) | `fn inputInt() -> int64` |
| [inputUInt](#api-331) | `fn inputUInt() -> uint64` |
| [inputFloat](#api-332) | `fn inputFloat() -> float64` |
| [inputBool](#api-333) | `fn inputBool() -> bool` |
| [inputChar](#api-334) | `fn inputChar() -> char` |
| [panic](#api-335) | `fn panic(String message) -> int64` |
| [len](#api-336) | `fn len(Any value) -> int64` |
| [toReference](#api-337) | `fn toReference<T>(Option<T &mut> value) -> T &mut` |
| [toOptional](#api-338) | `fn toOptional<T>(T &mut value) -> Option<T &mut>` |
| [memcpy](#api-339) | `fn memcpy(char &mut destination, char &const source, int64 bytes) -> int64` |
| [memset](#api-340) | `fn memset(char &mut destination, int64 value, int64 bytes) -> int64` |
| [List::copy](#api-341) | `List<T> copy()` |
| [List::push](#api-342) | `fn push(T value) -> int64` |
| [List::insert](#api-343) | `fn insert(int64 index, T value) -> int64` |
| [List::at](#api-344) | `fn at(int64 index) -> T` |
| [List::pop](#api-345) | `fn pop() -> T` |
| [List::remove](#api-346) | `fn remove(int64 index) -> int64` |
| [List::indexOf](#api-347) | `fn indexOf(T value) -> int64` |
| [List::contains](#api-348) | `fn contains(T value) -> bool` |
| [List::has](#api-349) | `fn has(T value) -> bool` |
| [List::clear](#api-350) | `fn clear() -> int64` |
| [List::len](#api-351) | `fn len() -> int64` |
| [Set::copy](#api-352) | `Set<T> copy()` |
| [Set::add](#api-353) | `fn add(T value) -> int64` |
| [Set::has](#api-354) | `fn has(T value) -> int64` |
| [Set::contains](#api-355) | `fn contains(T value) -> int64` |
| [Set::remove](#api-356) | `fn remove(T value) -> int64` |
| [Set::at](#api-357) | `fn at(int64 index) -> T` |
| [Set::clear](#api-358) | `fn clear() -> int64` |
| [Set::len](#api-359) | `fn len() -> int64` |
| [Map::copy](#api-360) | `Map<K,V> copy()` |
| [Map::put](#api-361) | `fn put(K key,V value) -> int64` |
| [Map::has](#api-362) | `fn has(K key) -> int64` |
| [Map::contains](#api-363) | `fn contains(K key) -> int64` |
| [Map::remove](#api-364) | `fn remove(K key) -> int64` |
| [Map::keyAt](#api-365) | `fn keyAt(int64 index) -> K` |
| [Map::valAt](#api-366) | `fn valAt(int64 index) -> V` |
| [Map::clear](#api-367) | `fn clear() -> int64` |
| [Map::len](#api-368) | `fn len() -> int64` |
| [Any::copy](#api-369) | `Any copy()` |
| [Any::isEmpty](#api-370) | `fn isEmpty() -> bool` |
| [Any::clear](#api-371) | `fn clear()` |
| [Any::set](#api-372) | `fn set(T value) -> int64` |
| [Any::getValue](#api-373) | `fn getValue() -> T` |
| [Any::getReference](#api-374) | `fn getReference() -> T &mut` |
| [Any::getOptional](#api-375) | `fn getOptional() -> Option<T &mut>` |
| [eq](#api-376) | `fn eq(T left,T right) -> bool` |
| [ne](#api-377) | `fn ne(T left,T right) -> bool` |
| [lt](#api-378) | `fn lt(T left,T right) -> bool` |
| [le](#api-379) | `fn le(T left,T right) -> bool` |
| [gt](#api-380) | `fn gt(T left,T right) -> bool` |
| [ge](#api-381) | `fn ge(T left,T right) -> bool` |
| [add](#api-382) | `fn add(T left,U right) -> R` |
| [sub](#api-383) | `fn sub(T left,U right) -> R` |
| [mul](#api-384) | `fn mul(T left,U right) -> R` |
| [div](#api-385) | `fn div(T left,U right) -> R` |
| [mod](#api-386) | `fn mod(T left,U right) -> R` |
| [index](#api-387) | `fn index(T &const data,int64 index) -> T` |
| [Add::leftAdd](#api-388) | `R leftAdd(T value)` |
| [RightAdd::rightAdd](#api-389) | `R rightAdd(T value)` |
| [Subtract::leftSub](#api-390) | `R leftSub(T value)` |
| [RightSubtract::rightSub](#api-391) | `R rightSub(T value)` |
| [Multiply::leftMul](#api-392) | `R leftMul(T value)` |
| [RightMultiply::rightMul](#api-393) | `R rightMul(T value)` |
| [Divide::leftDiv](#api-394) | `R leftDiv(T value)` |
| [RightDivide::rightDiv](#api-395) | `R rightDiv(T value)` |
| [Modulo::leftMod](#api-396) | `R leftMod(T value)` |
| [RightModulo::rightMod](#api-397) | `R rightMod(T value)` |
| [Equal::leftEqual](#api-398) | `R leftEqual(T value)` |
| [RightEqual::rightEqual](#api-399) | `R rightEqual(T value)` |
| [NotEqual::leftNotEqual](#api-400) | `R leftNotEqual(T value)` |
| [RightNotEqual::rightNotEqual](#api-401) | `R rightNotEqual(T value)` |
| [Less::leftLess](#api-402) | `R leftLess(T value)` |
| [RightLess::rightLess](#api-403) | `R rightLess(T value)` |
| [LessOrEqual::leftLessEqual](#api-404) | `R leftLessEqual(T value)` |
| [RightLessOrEqual::rightLessEqual](#api-405) | `R rightLessEqual(T value)` |
| [Greater::leftGreater](#api-406) | `R leftGreater(T value)` |
| [RightGreater::rightGreater](#api-407) | `R rightGreater(T value)` |
| [GreaterOrEqual::leftGreaterEqual](#api-408) | `R leftGreaterEqual(T value)` |
| [RightGreaterOrEqual::rightGreaterEqual](#api-409) | `R rightGreaterEqual(T value)` |
| [And::leftBitAnd](#api-410) | `R leftBitAnd(T value)` |
| [RightAnd::rightBitAnd](#api-411) | `R rightBitAnd(T value)` |
| [Or::leftBitOr](#api-412) | `R leftBitOr(T value)` |
| [RightOr::rightBitOr](#api-413) | `R rightBitOr(T value)` |
| [Xor::leftBitXor](#api-414) | `R leftBitXor(T value)` |
| [RightXor::rightBitXor](#api-415) | `R rightBitXor(T value)` |
| [ShiftLeft::leftShiftLeft](#api-416) | `R leftShiftLeft(T value)` |
| [RightShiftLeft::rightShiftLeft](#api-417) | `R rightShiftLeft(T value)` |
| [ShiftRight::leftShiftRight](#api-418) | `R leftShiftRight(T value)` |
| [RightShiftRight::rightShiftRight](#api-419) | `R rightShiftRight(T value)` |
| [Negate::negate](#api-420) | `R negate(T value)` |
| [BitNot::bitNot](#api-421) | `R bitNot(T value)` |
| [Positive::positive](#api-422) | `R positive(T value)` |
| [Hash::hash](#api-423) | `fn hash(T value) -> uint64` |
| [Copy::copy](#api-424) | `T copy()` |
| [ExplicitConvert::explicitConvert](#api-425) | `fn explicitConvert() -> T` |
| [ImplicitConvert::implicitConvert](#api-426) | `fn implicitConvert() -> T` |
| [Index::index](#api-427) | `fn index(T key) -> R` |
| [Iterator::iterator](#api-428) | `fn iterator(int64 index) -> Option<R>` |
| [Result::mapErr](#api-429) | `fn mapErr<F>(F fn(E) mapper) -> Result<T,F>` |
| [Option::okOr](#api-430) | `fn okOr<E>(E error) -> Result<T,E>` |
| [Option::okOrElse](#api-431) | `fn okOrElse<E>(E fn() factory) -> Result<T,E>` |
| [BarePtr::castTo](#api-432) | `unsafe fn castTo<U>() -> BarePtr<U>` |

<a id="api-0"></a>

### rawSize（1）

**声明**

```lepus
fn rawSize<T>() -> int64;
```

**行为**

查询 T 在当前 Lepus 值存储中的字节数；不访问对象，也不返回动态分配占用。 uint8 与 char 使用一个字节，其余普通值槽为八字节；聚合按语言布局计算，不等于宿主 C ABI 的 sizeof。 无需 unsafe；不支持 void、直接数组或宿主别名，数组可放入具名结构体后查询。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`int64`。查询 T 在当前 Lepus 值存储中的字节数；不访问对象，也不返回动态分配占用。 uint8 与 char 使用一个字节，其余普通值槽为八字节；聚合按语言布局计算，不等于宿主 C ABI 的 sizeof。 无需 unsafe；不支持 void、直接数组或宿主别名，数组可放入具名结构体后查询。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
rawSize<T>();
```

**源码**：[source/std/core.lep:7](../../source/std/core.lep#L7)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-1"></a>

### String::length（2）

**声明**

```lepus
fn length() -> int64;
```

**行为**

返回 UTF-8 文本的字节长度。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`int64`。不包括终止零字节的长度。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.length();
```

**源码**：[source/std/core.lep:566](../../source/std/core.lep#L566)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-2"></a>

### String::size（3）

**声明**

```lepus
fn size() -> int64;
```

**行为**

返回存储的总长度。

返回 UTF-8 字节数，与 length 一致。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`int64`。返回存储的总长度。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.size();
```

**源码**：[source/std/core.lep:568](../../source/std/core.lep#L568)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-3"></a>

### String::byteLength（4）

**声明**

```lepus
fn byteLength() -> int64;
```

**行为**

返回字节数，不包含终止零字节。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`int64`。返回字节数，不包含终止零字节。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.byteLength();
```

**源码**：[source/std/core.lep:571](../../source/std/core.lep#L571)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-4"></a>

### String::capacity（5）

**声明**

```lepus
fn capacity() -> int64;
```

**行为**

当前可复用的字节容量，不包含终止零字节。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`int64`。当前可复用的字节容量，不包含终止零字节。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.capacity();
```

**源码**：[source/std/core.lep:574](../../source/std/core.lep#L574)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-5"></a>

### String::maxCapacity（6）

**声明**

```lepus
fn maxCapacity() -> int64;
```

**行为**

分配器允许的最大缓冲区容量，其他存活内存仍可能使申请失败。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`int64`。分配器允许的最大缓冲区容量，其他存活内存仍可能使申请失败。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.maxCapacity();
```

**源码**：[source/std/core.lep:577](../../source/std/core.lep#L577)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-6"></a>

### String::reserve（7）

**声明**

```lepus
fn reserve(int64 bytes);
```

**行为**

预留至少 bytes 字节；不足时几何增长，已有内容保持不变。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `bytes` | `int64 bytes` | 输入或输出字节存储 | 无 |

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.reserve(bytes);
```

**源码**：[source/std/core.lep:580](../../source/std/core.lep#L580)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-7"></a>

### String::append（8）

**声明**

```lepus
fn append(String text);
```

**行为**

原地追加文本字节，保留容量并允许向自身追加。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 输入文本，位置与长度通常按字节 | 无 |

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.append(text);
```

**源码**：[source/std/core.lep:583](../../source/std/core.lep#L583)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-8"></a>

### String::clear（9）

**声明**

```lepus
fn clear();
```

**行为**

移除全部元素。

清空有效字节，保留容量供后续追加复用。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.clear();
```

**源码**：[source/std/core.lep:586](../../source/std/core.lep#L586)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-9"></a>

### String::truncate（10）

**声明**

```lepus
fn truncate(int64 bytes);
```

**行为**

按字节截短，超出现有长度时保持原值；保留容量，不进行 UTF-8 重编码。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `bytes` | `int64 bytes` | 输入或输出字节存储 | 无 |

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.truncate(bytes);
```

**源码**：[source/std/core.lep:589](../../source/std/core.lep#L589)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-10"></a>

### String::isEmpty（11）

**声明**

```lepus
fn isEmpty() -> bool;
```

**行为**

判断 Any 是否为空盒子，不公开内部执行期标签。

是否为空字符串。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。判断 Any 是否为空盒子，不公开内部执行期标签。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.isEmpty();
```

**源码**：[source/std/core.lep:592](../../source/std/core.lep#L592)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-11"></a>

### String::isBlank（12）

**声明**

```lepus
fn isBlank() -> bool;
```

**行为**

是否仅含 ASCII 空白；空字符串也返回 true。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。是否仅含 ASCII 空白；空字符串也返回 true。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.isBlank();
```

**源码**：[source/std/core.lep:595](../../source/std/core.lep#L595)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-12"></a>

### String::isDigit（13）

**声明**

```lepus
fn isDigit() -> bool;
```

**行为**

是否为非空 ASCII 十进制数字串。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。是否为非空 ASCII 十进制数字串。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.isDigit();
```

**源码**：[source/std/core.lep:598](../../source/std/core.lep#L598)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-13"></a>

### String::isAlpha（14）

**声明**

```lepus
fn isAlpha() -> bool;
```

**行为**

是否为非空 ASCII 字母串。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。是否为非空 ASCII 字母串。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.isAlpha();
```

**源码**：[source/std/core.lep:601](../../source/std/core.lep#L601)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-14"></a>

### String::isAlnum（15）

**声明**

```lepus
fn isAlnum() -> bool;
```

**行为**

是否为非空 ASCII 字母数字串。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。是否为非空 ASCII 字母数字串。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.isAlnum();
```

**源码**：[source/std/core.lep:604](../../source/std/core.lep#L604)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-15"></a>

### String::isAscii（16）

**声明**

```lepus
fn isAscii() -> bool;
```

**行为**

所有字节是否均小于 128；空串返回 true。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。所有字节是否均小于 128；空串返回 true。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.isAscii();
```

**源码**：[source/std/core.lep:607](../../source/std/core.lep#L607)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-16"></a>

### String::charLength（17）

**声明**

```lepus
fn charLength() -> int64;
```

**行为**

严格解码 UTF-8 后的 Unicode 码点数，非字素簇数。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`int64`。严格解码 UTF-8 后的 Unicode 码点数，非字素簇数。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.charLength();
```

**源码**：[source/std/core.lep:610](../../source/std/core.lep#L610)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-17"></a>

### String::indexOf（18）

**声明**

```lepus
fn indexOf(String text, int64 start = 0) -> int64;
```

**行为**

返回首次出现的下标；未找到返回 -1。

从 start 字节起搜索，未找到返回 -1；负起点按零处理。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 输入文本，位置与长度通常按字节 | 无 |
| `start` | `int64 start` | 起始值 | `0` |

**返回值**

`int64`。返回首次出现的下标；未找到返回 -1。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.indexOf(text, start);
```

**源码**：[source/std/core.lep:613](../../source/std/core.lep#L613)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-18"></a>

### String::lastIndexOf（19）

**声明**

```lepus
fn lastIndexOf(String text, int64 start = 0 - 1) -> int64;
```

**行为**

从 start 字节向前搜索，负起点表示从末尾开始。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 输入文本，位置与长度通常按字节 | 无 |
| `start` | `int64 start` | 起始值 | `0 - 1` |

**返回值**

`int64`。从 start 字节向前搜索，负起点表示从末尾开始。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.lastIndexOf(text, start);
```

**源码**：[source/std/core.lep:616](../../source/std/core.lep#L616)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-19"></a>

### String::contains（20）

**声明**

```lepus
fn contains(String text) -> bool;
```

**行为**

判断是否包含目标值或匹配文本。

是否包含指定字节序列；空搜索串总是匹配。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 输入文本，位置与长度通常按字节 | 无 |

**返回值**

`bool`。判断是否包含目标值或匹配文本。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.contains(text);
```

**源码**：[source/std/core.lep:619](../../source/std/core.lep#L619)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-20"></a>

### String::startsWith（21）

**声明**

```lepus
fn startsWith(String text) -> bool;
```

**行为**

判断文本是否以 prefix 开始。

是否以指定文本开头；空前缀总是匹配。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 输入文本，位置与长度通常按字节 | 无 |

**返回值**

`bool`。判断文本是否以 prefix 开始。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.startsWith(text);
```

**源码**：[source/std/core.lep:622](../../source/std/core.lep#L622)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-21"></a>

### String::endsWith（22）

**声明**

```lepus
fn endsWith(String text) -> bool;
```

**行为**

判断文本是否以 suffix 结束。

是否以指定文本结尾；空后缀总是匹配。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 输入文本，位置与长度通常按字节 | 无 |

**返回值**

`bool`。判断文本是否以 suffix 结束。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.endsWith(text);
```

**源码**：[source/std/core.lep:625](../../source/std/core.lep#L625)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-22"></a>

### String::count（23）

**声明**

```lepus
fn count(String text) -> int64;
```

**行为**

消费并返回项数。

统计不重叠匹配数；空搜索串返回字节数加一。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 输入文本，位置与长度通常按字节 | 无 |

**返回值**

`int64`。消费并返回项数。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.count(text);
```

**源码**：[source/std/core.lep:628](../../source/std/core.lep#L628)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-23"></a>

### String::compare（24）

**声明**

```lepus
fn compare(String text) -> int64;
```

**行为**

按字典序比较，返回 -1、0 或 1。

按字节字典序比较，返回 -1、0 或 1。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 输入文本，位置与长度通常按字节 | 无 |

**返回值**

`int64`。按字典序比较，返回 -1、0 或 1。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.compare(text);
```

**源码**：[source/std/core.lep:631](../../source/std/core.lep#L631)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-24"></a>

### String::byteAt（25）

**声明**

```lepus
fn byteAt(int64 index) -> Option<uint8>;
```

**行为**

读取字节，越界返回 None。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `index` | `int64 index` | 从 0 开始的位置 | 无 |

**返回值**

`Option<uint8>`。读取字节，越界返回 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.byteAt(index);
```

**源码**：[source/std/core.lep:634](../../source/std/core.lep#L634)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-25"></a>

### String::substring（26）

**声明**

```lepus
fn substring(int64 start, int64 count = 0 - 1) -> String;
```

**行为**

按字节起点及长度截取，越界截断，负起点按零，负长度表示至末尾。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `start` | `int64 start` | 起始值 | 无 |
| `count` | `int64 count` | 元素或字节数量，具体单位见行为说明 | `0 - 1` |

**返回值**

`String`。按字节起点及长度截取，越界截断，负起点按零，负长度表示至末尾。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.substring(start, count);
```

**源码**：[source/std/core.lep:637](../../source/std/core.lep#L637)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-26"></a>

### String::slice（27）

**声明**

```lepus
fn slice(int64 start, int64 end) -> String;
```

**行为**

按半开字节范围截取；结束不大于起点时返回空串。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `start` | `int64 start` | 起始值 | 无 |
| `end` | `int64 end` | 积分终点 | 无 |

**返回值**

`String`。按半开字节范围截取；结束不大于起点时返回空串。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.slice(start, end);
```

**源码**：[source/std/core.lep:640](../../source/std/core.lep#L640)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-27"></a>

### String::left（28）

**声明**

```lepus
fn left(int64 count) -> String;
```

**行为**

取前 count 字节，负数按零。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `count` | `int64 count` | 元素或字节数量，具体单位见行为说明 | 无 |

**返回值**

`String`。取前 count 字节，负数按零。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.left(count);
```

**源码**：[source/std/core.lep:643](../../source/std/core.lep#L643)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-28"></a>

### String::right（29）

**声明**

```lepus
fn right(int64 count) -> String;
```

**行为**

取后 count 字节，负数按零，超出长度取全部。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `count` | `int64 count` | 元素或字节数量，具体单位见行为说明 | 无 |

**返回值**

`String`。取后 count 字节，负数按零，超出长度取全部。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.right(count);
```

**源码**：[source/std/core.lep:646](../../source/std/core.lep#L646)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-29"></a>

### String::trim（30）

**声明**

```lepus
fn trim() -> String;
```

**行为**

去掉两端 ASCII 空白。

去除两端 ASCII 空白，保留内部文本。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`String`。去掉两端 ASCII 空白。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.trim();
```

**源码**：[source/std/core.lep:649](../../source/std/core.lep#L649)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-30"></a>

### String::trimStart（31）

**声明**

```lepus
fn trimStart() -> String;
```

**行为**

去除起始 ASCII 空白。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`String`。去除起始 ASCII 空白。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.trimStart();
```

**源码**：[source/std/core.lep:652](../../source/std/core.lep#L652)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-31"></a>

### String::trimEnd（32）

**声明**

```lepus
fn trimEnd() -> String;
```

**行为**

去除末尾 ASCII 空白。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`String`。去除末尾 ASCII 空白。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.trimEnd();
```

**源码**：[source/std/core.lep:655](../../source/std/core.lep#L655)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-32"></a>

### String::toLower（33）

**声明**

```lepus
fn toLower() -> String;
```

**行为**

将 ASCII 大写字母转换成小写。

将 ASCII 大写字母转小写，其他字节保持原样。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`String`。将 ASCII 大写字母转换成小写。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.toLower();
```

**源码**：[source/std/core.lep:658](../../source/std/core.lep#L658)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-33"></a>

### String::toUpper（34）

**声明**

```lepus
fn toUpper() -> String;
```

**行为**

将 ASCII 小写字母转换成大写。

将 ASCII 小写字母转大写，其他字节保持原样。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`String`。将 ASCII 小写字母转换成大写。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.toUpper();
```

**源码**：[source/std/core.lep:661](../../source/std/core.lep#L661)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-34"></a>

### String::replaceFirst（35）

**声明**

```lepus
fn replaceFirst(String before, String after) -> String;
```

**行为**

替换首次正则匹配。

替换第一个精确匹配；空搜索串保持原值。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `before` | `String before` | 待替换的精确匹配文本 | 无 |
| `after` | `String after` | 替换文本 | 无 |

**返回值**

`String`。替换首次正则匹配。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.replaceFirst(before, after);
```

**源码**：[source/std/core.lep:664](../../source/std/core.lep#L664)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-35"></a>

### String::replaceAll（36）

**声明**

```lepus
fn replaceAll(String before, String after) -> String;
```

**行为**

替换全部正则匹配。

替换全部不重叠精确匹配；空搜索串保持原值。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `before` | `String before` | 待替换的精确匹配文本 | 无 |
| `after` | `String after` | 替换文本 | 无 |

**返回值**

`String`。替换全部正则匹配。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.replaceAll(before, after);
```

**源码**：[source/std/core.lep:667](../../source/std/core.lep#L667)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-36"></a>

### String::replace（37）

**声明**

```lepus
fn replace(String before, String after) -> String;
```

**行为**

将所有 from 子串替换为 to；空 from 保留副本。

替换全部不重叠匹配，与 replaceAll 一致。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `before` | `String before` | 待替换的精确匹配文本 | 无 |
| `after` | `String after` | 替换文本 | 无 |

**返回值**

`String`。将所有 from 子串替换为 to；空 from 保留副本。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.replace(before, after);
```

**源码**：[source/std/core.lep:670](../../source/std/core.lep#L670)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-37"></a>

### String::repeat（38）

**声明**

```lepus
fn repeat(int64 count) -> String;
```

**行为**

构造无限重复 value 的源，通常搭配 take。

重复 count 次，零次返回空串，负数报错。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `count` | `int64 count` | 元素或字节数量，具体单位见行为说明 | 无 |

**返回值**

`String`。构造无限重复 value 的源，通常搭配 take。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.repeat(count);
```

**源码**：[source/std/core.lep:673](../../source/std/core.lep#L673)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-38"></a>

### String::reverse（39）

**声明**

```lepus
fn reverse() -> String;
```

**行为**

按 Unicode 码点反转，保持每个 UTF-8 编码完整。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`String`。按 Unicode 码点反转，保持每个 UTF-8 编码完整。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.reverse();
```

**源码**：[source/std/core.lep:676](../../source/std/core.lep#L676)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-39"></a>

### String::padStart（40）

**声明**

```lepus
fn padStart(int64 length, String fill = " ") -> String;
```

**行为**

在左侧以 fill 补到 width 字节。

按字节目标长度向左循环填充；空填充串保持原值。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `length` | `int64 length` | 目标有效元素数，必须非负。 | 无 |
| `fill` | `String fill` | 填充字节 | `" "` |

**返回值**

`String`。在左侧以 fill 补到 width 字节。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.padStart(length, fill);
```

**源码**：[source/std/core.lep:679](../../source/std/core.lep#L679)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-40"></a>

### String::padEnd（41）

**声明**

```lepus
fn padEnd(int64 length, String fill = " ") -> String;
```

**行为**

在右侧以 fill 补到 width 字节。

按字节目标长度向右循环填充；空填充串保持原值。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `length` | `int64 length` | 目标有效元素数，必须非负。 | 无 |
| `fill` | `String fill` | 填充字节 | `" "` |

**返回值**

`String`。在右侧以 fill 补到 width 字节。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.padEnd(length, fill);
```

**源码**：[source/std/core.lep:682](../../source/std/core.lep#L682)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-41"></a>

### String::removePrefix（42）

**声明**

```lepus
fn removePrefix(String prefix) -> String;
```

**行为**

仅去除匹配的起始前缀一次。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `prefix` | `String prefix` | 前缀 | 无 |

**返回值**

`String`。仅去除匹配的起始前缀一次。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.removePrefix(prefix);
```

**源码**：[source/std/core.lep:685](../../source/std/core.lep#L685)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-42"></a>

### String::removeSuffix（43）

**声明**

```lepus
fn removeSuffix(String suffix) -> String;
```

**行为**

仅去除匹配的末尾后缀一次。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `suffix` | `String suffix` | 后缀 | 无 |

**返回值**

`String`。仅去除匹配的末尾后缀一次。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.removeSuffix(suffix);
```

**源码**：[source/std/core.lep:688](../../source/std/core.lep#L688)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-43"></a>

### String::insert（44）

**声明**

```lepus
fn insert(int64 index, String text) -> String;
```

**行为**

在 index 之前插入 value。

在截断到有效范围的字节位置插入文本，返回新值。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `index` | `int64 index` | 从 0 开始的位置 | 无 |
| `text` | `String text` | 输入文本，位置与长度通常按字节 | 无 |

**返回值**

`String`。在 index 之前插入 value。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.insert(index, text);
```

**源码**：[source/std/core.lep:691](../../source/std/core.lep#L691)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-44"></a>

### String::remove（45）

**声明**

```lepus
fn remove(int64 start, int64 count = 0 - 1) -> String;
```

**行为**

删除指定位置或键的元素。

移除指定字节段；负长度表示删除余下全部。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `start` | `int64 start` | 起始值 | 无 |
| `count` | `int64 count` | 元素或字节数量，具体单位见行为说明 | `0 - 1` |

**返回值**

`String`。删除指定位置或键的元素。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.remove(start, count);
```

**源码**：[source/std/core.lep:694](../../source/std/core.lep#L694)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-45"></a>

### String::utf8Substring（46）

**声明**

```lepus
fn utf8Substring(int64 start, int64 count = 0 - 1) -> String;
```

**行为**

按 Unicode 码点截取，严格验证 UTF-8，不按字素簇处理。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `start` | `int64 start` | 起始值 | 无 |
| `count` | `int64 count` | 元素或字节数量，具体单位见行为说明 | `0 - 1` |

**返回值**

`String`。按 Unicode 码点截取，严格验证 UTF-8，不按字素簇处理。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.utf8Substring(start, count);
```

**源码**：[source/std/core.lep:697](../../source/std/core.lep#L697)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-46"></a>

### String::charAt（47）

**声明**

```lepus
fn charAt(int64 index) -> Option<String>;
```

**行为**

读取 index 位置的字节，需处于有效 UTF-8 边界。

读取一个完整 Unicode 码点，越界返回 None。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `index` | `int64 index` | 从 0 开始的位置 | 无 |

**返回值**

`Option<String>`。读取 index 位置的字节，需处于有效 UTF-8 边界。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.charAt(index);
```

**源码**：[source/std/core.lep:700](../../source/std/core.lep#L700)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-47"></a>

### String::split（48）

**声明**

```lepus
fn split(String separator, bool keepEmpty = true) -> List<String>;
```

**行为**

按 separator 分割，空分隔符把整串作为一项。

按精确分隔文本分割，默认保留空项；空分隔符按 UTF-8 码点分割。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `separator` | `String separator` | 分隔文本 | 无 |
| `keepEmpty` | `bool keepEmpty` | 是否保留分割产生的空项 | `true` |

**返回值**

`List<String>`。按 separator 分割，空分隔符把整串作为一项。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.split(separator, keepEmpty);
```

**源码**：[source/std/core.lep:703](../../source/std/core.lep#L703)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-48"></a>

### String::splitWhitespace（49）

**声明**

```lepus
fn splitWhitespace() -> List<String>;
```

**行为**

按连续 ASCII 空白分词并忽略空项。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`List<String>`。按连续 ASCII 空白分词并忽略空项。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.splitWhitespace();
```

**源码**：[source/std/core.lep:706](../../source/std/core.lep#L706)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-49"></a>

### String::lines（50）

**声明**

```lepus
fn lines(bool keepEmpty = true) -> List<String>;
```

**行为**

按 LF、CRLF 或 CR 分行，默认保留空行和末尾空项。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `keepEmpty` | `bool keepEmpty` | 是否保留分割产生的空项 | `true` |

**返回值**

`List<String>`。按 LF、CRLF 或 CR 分行，默认保留空行和末尾空项。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.lines(keepEmpty);
```

**源码**：[source/std/core.lep:709](../../source/std/core.lep#L709)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-50"></a>

### String::unicodeChars（51）

**声明**

```lepus
fn unicodeChars() -> List<String>;
```

**行为**

严格按 UTF-8 Unicode 码点拆分，空串产生空列表。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`List<String>`。严格按 UTF-8 Unicode 码点拆分，空串产生空列表。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.unicodeChars();
```

**源码**：[source/std/core.lep:712](../../source/std/core.lep#L712)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-51"></a>

### String::bytes（52）

**声明**

```lepus
fn bytes() -> List<uint8>;
```

**行为**

导出独立字节列表，修改列表不影响原字符串。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`List<uint8>`。导出独立字节列表，修改列表不影响原字符串。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.bytes();
```

**源码**：[source/std/core.lep:715](../../source/std/core.lep#L715)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-52"></a>

### String::join（53）

**声明**

```lepus
fn join(List<String> items) -> String;
```

**行为**

用 separator 连接 parts。

以当前字符串为分隔符连接值列表，空列表返回空串。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `items` | `List<String> items` | 参与处理的列表元素 | 无 |

**返回值**

`String`。用 separator 连接 parts。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.join(items);
```

**源码**：[source/std/core.lep:718](../../source/std/core.lep#L718)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-53"></a>

### String::concat（54）

**声明**

```lepus
fn concat(String text) -> String;
```

**行为**

返回两段文本的连接，不修改当前值。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 输入文本，位置与长度通常按字节 | 无 |

**返回值**

`String`。返回两段文本的连接，不修改当前值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.concat(text);
```

**源码**：[source/std/core.lep:721](../../source/std/core.lep#L721)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-54"></a>

### String::prepend（55）

**声明**

```lepus
fn prepend(String text) -> String;
```

**行为**

返回在当前值前添加文本的新字符串。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 输入文本，位置与长度通常按字节 | 无 |

**返回值**

`String`。返回在当前值前添加文本的新字符串。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.prepend(text);
```

**源码**：[source/std/core.lep:724](../../source/std/core.lep#L724)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-55"></a>

### Debug::debug（56）

**声明**

```lepus
fn debug() -> String;
```

**行为**

返回供开发时检查的结构化文本；不作为持久化格式。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`String`。返回供开发时检查的结构化文本；不作为持久化格式。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.debug();
```

**源码**：[source/std/core.lep:730](../../source/std/core.lep#L730)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-56"></a>

### Error::toString（57）

**声明**

```lepus
fn toString() -> String;
```

**行为**

由实现者将当前值转换为文本，Formattable 重载接收 style。

返回可直接显示给用户的错误说明。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`String`。由实现者将当前值转换为文本，Formattable 重载接收 style。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.toString();
```

**源码**：[source/std/core.lep:736](../../source/std/core.lep#L736)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-57"></a>

### MessageError::toString（58）

**声明**

```lepus
fn toString() -> String;
```

**行为**

由实现者将当前值转换为文本，Formattable 重载接收 style。

返回原始诊断文本。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`String`。由实现者将当前值转换为文本，Formattable 重载接收 style。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.toString();
```

**源码**：[source/std/core.lep:744](../../source/std/core.lep#L744)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-58"></a>

### MessageError::from（59）

**声明**

```lepus
static fn from(String text) -> MessageError;
```

**行为**

用首元素引用和长度创建非拥有 Span 视图。

从诊断文本构造拥有独立消息的错误。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 输入文本，位置与长度通常按字节 | 无 |

**返回值**

`MessageError`。用首元素引用和长度创建非拥有 Span 视图。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
MessageError::from(text);
```

**源码**：[source/std/core.lep:746](../../source/std/core.lep#L746)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-59"></a>

### File::print（60）

**声明**

```lepus
fn print(String text) -> int64;
```

**行为**

写入文本，格式参数沿用 print 的规则。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 待写入文本，支持由格式化调用生成。 | 无 |

**返回值**

`int64`。成功写入的字节数，失败沿用文件写入诊断。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.print(text);
```

**源码**：[source/std/core.lep:763](../../source/std/core.lep#L763)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-60"></a>

### File::println（61）

**声明**

```lepus
fn println(String text = "") -> int64;
```

**行为**

写入文本并追加一个 LF 换行。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 待写入文本，省略时只写换行。 | `""` |

**返回值**

`int64`。包括换行的写入字节数。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.println(text);
```

**源码**：[source/std/core.lep:769](../../source/std/core.lep#L769)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-61"></a>

### readLine（62）

**声明**

```lepus
fn readLine() -> String;
```

**行为**

读取一行标准输入，保留空格，去掉 LF/CRLF；EOF 返回空串，空行也返回空串。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`String`。读取的行文本；String 不允许内嵌零字节。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
readLine();
```

**源码**：[source/std/core.lep:838](../../source/std/core.lep#L838)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-62"></a>

### readLines（63）

**声明**

```lepus
fn readLines(int32 N) -> String;
```

**行为**

最多读取 N 行，以 LF 连接，结果不额外追加换行；EOF 提前结束。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `N` | `int32 N` | 非负行数；零返回空串且不读取输入，负数触发 panic。 | 无 |

**返回值**

`String`。拼接后的文本，空行保留。

**错误与边界**

遵循本页“公共约定与错误边界”。
显式前置检查：`N>=0,"readLines requires a nonnegative line count"`。

**调用形式**

```lepus
readLines(N);
```

**源码**：[source/std/core.lep:842](../../source/std/core.lep#L842)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-63"></a>

### readLines（64）

**声明**

```lepus
fn readLines(int64 N) -> String;
```

**行为**

接受默认整数实参的多行输入重载，检查后转为 int32 行数。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `N` | `int64 N` | 0 至 2147483647 的行数；超界触发 panic。 | 无 |

**返回值**

`String`。最多 N 行，以 LF 连接，EOF 提前结束。

**错误与边界**

遵循本页“公共约定与错误边界”。
显式前置检查：`N>=0 && N<=2147483647,"readLines requires a nonnegative int32 line count"`。

**调用形式**

```lepus
readLines(N);
```

**源码**：[source/std/core.lep:846](../../source/std/core.lep#L846)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-64"></a>

### toInt32（65）

**声明**

```lepus
fn toInt32(float64 value) -> Option<int32>;
```

**行为**

向零截断为 int32；非有限数或截断后越界返回 None。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `float64 value` | 输入值或写入的新值 | 无 |

**返回值**

`Option<int32>`。向零截断为 int32；非有限数或截断后越界返回 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
toInt32(value);
```

**源码**：[source/std/core.lep:851](../../source/std/core.lep#L851)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-65"></a>

### toInt32（66）

**声明**

```lepus
fn toInt32(float32 value) -> Option<int32>;
```

**行为**

向零截断为 int32；非有限数或截断后越界返回 None。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `float32 value` | 输入值或写入的新值 | 无 |

**返回值**

`Option<int32>`。向零截断为 int32；非有限数或截断后越界返回 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
toInt32(value);
```

**源码**：[source/std/core.lep:857](../../source/std/core.lep#L857)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-66"></a>

### toInt64（67）

**声明**

```lepus
fn toInt64(float64 value) -> int64;
```

**行为**

向零截断为 int64，非有限数或截断后越界时报错。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `float64 value` | 输入值或写入的新值 | 无 |

**返回值**

`int64`。向零截断为 int64，非有限数或截断后越界时报错。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
toInt64(value);
```

**源码**：[source/std/core.lep:859](../../source/std/core.lep#L859)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-67"></a>

### toInt64（68）

**声明**

```lepus
fn toInt64(float32 value) -> int64;
```

**行为**

向零截断为 int64，非有限数或截断后越界时报错。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `float32 value` | 输入值或写入的新值 | 无 |

**返回值**

`int64`。向零截断为 int64，非有限数或截断后越界时报错。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
toInt64(value);
```

**源码**：[source/std/core.lep:861](../../source/std/core.lep#L861)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-68"></a>

### float32ToBytes（69）

**声明**

```lepus
fn float32ToBytes(float32 value, bool bigEndian) -> List<uint8>;
```

**行为**

按 IEEE 754 binary32 输出 4 个字节。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `float32 value` | 输入值或写入的新值 | 无 |
| `bigEndian` | `bool bigEndian` | true 为大端，false 为小端 | 无 |

**返回值**

`List<uint8>`。按 IEEE 754 binary32 输出 4 个字节。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
float32ToBytes(value, bigEndian);
```

**源码**：[source/std/core.lep:864](../../source/std/core.lep#L864)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-69"></a>

### float32ToBytes（70）

**声明**

```lepus
fn float32ToBytes(float32 value) -> List<uint8>;
```

**行为**

默认小端编码。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `float32 value` | 输入值或写入的新值 | 无 |

**返回值**

`List<uint8>`。默认小端编码。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
float32ToBytes(value);
```

**源码**：[source/std/core.lep:866](../../source/std/core.lep#L866)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-70"></a>

### bytesToFloat32（71）

**声明**

```lepus
fn bytesToFloat32(List<uint8> bytes, bool bigEndian) -> Option<float32>;
```

**行为**

读取列表前 4 字节，不足则返回 None。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `bytes` | `List<uint8> bytes` | 输入或输出字节存储 | 无 |
| `bigEndian` | `bool bigEndian` | true 为大端，false 为小端 | 无 |

**返回值**

`Option<float32>`。读取列表前 4 字节，不足则返回 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
bytesToFloat32(bytes, bigEndian);
```

**源码**：[source/std/core.lep:868](../../source/std/core.lep#L868)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-71"></a>

### bytesToFloat32（72）

**声明**

```lepus
fn bytesToFloat32(List<uint8> bytes) -> Option<float32>;
```

**行为**

默认小端列表解码。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `bytes` | `List<uint8> bytes` | 输入或输出字节存储 | 无 |

**返回值**

`Option<float32>`。默认小端列表解码。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
bytesToFloat32(bytes);
```

**源码**：[source/std/core.lep:873](../../source/std/core.lep#L873)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-72"></a>

### bytesToFloat32（73）

**声明**

```lepus
fn bytesToFloat32(uint8 &const bytes, int64 count, bool bigEndian) -> Option<float32>;
```

**行为**

从固定数组或指针读取前 4 字节；调用者保证 count 为有效长度。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `bytes` | `uint8 &const bytes` | 输入或输出字节存储 | 无 |
| `count` | `int64 count` | 元素或字节数量，具体单位见行为说明 | 无 |
| `bigEndian` | `bool bigEndian` | true 为大端，false 为小端 | 无 |

**返回值**

`Option<float32>`。从固定数组或指针读取前 4 字节；调用者保证 count 为有效长度。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
bytesToFloat32(bytes, count, bigEndian);
```

**源码**：[source/std/core.lep:875](../../source/std/core.lep#L875)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-73"></a>

### bytesToFloat32（74）

**声明**

```lepus
fn bytesToFloat32(uint8 &const bytes, int64 count) -> Option<float32>;
```

**行为**

默认小端固定数组解码。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `bytes` | `uint8 &const bytes` | 输入或输出字节存储 | 无 |
| `count` | `int64 count` | 元素或字节数量，具体单位见行为说明 | 无 |

**返回值**

`Option<float32>`。默认小端固定数组解码。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
bytesToFloat32(bytes, count);
```

**源码**：[source/std/core.lep:880](../../source/std/core.lep#L880)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-74"></a>

### bytesToFloat32（75）

**声明**

```lepus
fn bytesToFloat32(uint8 bytes[], bool bigEndian) -> Option<float32>;
```

**行为**

从运行时数组读取，自动获取长度。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `bytes` | `uint8 bytes[]` | 输入或输出字节存储 | 无 |
| `bigEndian` | `bool bigEndian` | true 为大端，false 为小端 | 无 |

**返回值**

`Option<float32>`。从运行时数组读取，自动获取长度。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
bytesToFloat32(bytes, bigEndian);
```

**源码**：[source/std/core.lep:882](../../source/std/core.lep#L882)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-75"></a>

### bytesToFloat32（76）

**声明**

```lepus
fn bytesToFloat32(uint8 bytes[]) -> Option<float32>;
```

**行为**

默认小端运行时数组解码。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `bytes` | `uint8 bytes[]` | 输入或输出字节存储 | 无 |

**返回值**

`Option<float32>`。默认小端运行时数组解码。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
bytesToFloat32(bytes);
```

**源码**：[source/std/core.lep:884](../../source/std/core.lep#L884)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-76"></a>

### float32ToBytes（77）

**声明**

```lepus
fn float32ToBytes(float32 value, uint8 &mut bytes, int64 count, bool bigEndian) -> bool;
```

**行为**

写入数组前 4 项；容量不足返回 false，数组保持不变。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `float32 value` | 输入值或写入的新值 | 无 |
| `bytes` | `uint8 &mut bytes` | 输入或输出字节存储 | 无 |
| `count` | `int64 count` | 元素或字节数量，具体单位见行为说明 | 无 |
| `bigEndian` | `bool bigEndian` | true 为大端，false 为小端 | 无 |

**返回值**

`bool`。写入数组前 4 项；容量不足返回 false，数组保持不变。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
float32ToBytes(value, bytes, count, bigEndian);
```

**源码**：[source/std/core.lep:886](../../source/std/core.lep#L886)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-77"></a>

### float32ToBytes（78）

**声明**

```lepus
fn float32ToBytes(float32 value, uint8 &mut bytes, int64 count) -> bool;
```

**行为**

默认小端固定数组编码。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `float32 value` | 输入值或写入的新值 | 无 |
| `bytes` | `uint8 &mut bytes` | 输入或输出字节存储 | 无 |
| `count` | `int64 count` | 元素或字节数量，具体单位见行为说明 | 无 |

**返回值**

`bool`。默认小端固定数组编码。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
float32ToBytes(value, bytes, count);
```

**源码**：[source/std/core.lep:891](../../source/std/core.lep#L891)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-78"></a>

### float32ToBytes（79）

**声明**

```lepus
fn float32ToBytes(float32 value, uint8[] &mut bytes, bool bigEndian) -> bool;
```

**行为**

编码到运行时数组的可变引用，自动获取容量；调用时传入 &array。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `float32 value` | 输入值或写入的新值 | 无 |
| `bytes` | `uint8[] &mut bytes` | 输入或输出字节存储 | 无 |
| `bigEndian` | `bool bigEndian` | true 为大端，false 为小端 | 无 |

**返回值**

`bool`。编码到运行时数组的可变引用，自动获取容量；调用时传入 &array。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
float32ToBytes(value, bytes, bigEndian);
```

**源码**：[source/std/core.lep:893](../../source/std/core.lep#L893)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-79"></a>

### float32ToBytes（80）

**声明**

```lepus
fn float32ToBytes(float32 value, uint8[] &mut bytes) -> bool;
```

**行为**

默认小端运行时数组编码；调用时传入 &array。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `float32 value` | 输入值或写入的新值 | 无 |
| `bytes` | `uint8[] &mut bytes` | 输入或输出字节存储 | 无 |

**返回值**

`bool`。默认小端运行时数组编码；调用时传入 &array。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
float32ToBytes(value, bytes);
```

**源码**：[source/std/core.lep:898](../../source/std/core.lep#L898)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-80"></a>

### float64ToBytes（81）

**声明**

```lepus
fn float64ToBytes(float64 value, bool bigEndian) -> List<uint8>;
```

**行为**

按 IEEE 754 binary64 输出 8 个字节。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `float64 value` | 输入值或写入的新值 | 无 |
| `bigEndian` | `bool bigEndian` | true 为大端，false 为小端 | 无 |

**返回值**

`List<uint8>`。按 IEEE 754 binary64 输出 8 个字节。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
float64ToBytes(value, bigEndian);
```

**源码**：[source/std/core.lep:901](../../source/std/core.lep#L901)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-81"></a>

### float64ToBytes（82）

**声明**

```lepus
fn float64ToBytes(float64 value) -> List<uint8>;
```

**行为**

默认小端编码。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `float64 value` | 输入值或写入的新值 | 无 |

**返回值**

`List<uint8>`。默认小端编码。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
float64ToBytes(value);
```

**源码**：[source/std/core.lep:903](../../source/std/core.lep#L903)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-82"></a>

### bytesToFloat64（83）

**声明**

```lepus
fn bytesToFloat64(List<uint8> bytes, bool bigEndian) -> Option<float64>;
```

**行为**

读取列表前 8 字节，不足则返回 None。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `bytes` | `List<uint8> bytes` | 输入或输出字节存储 | 无 |
| `bigEndian` | `bool bigEndian` | true 为大端，false 为小端 | 无 |

**返回值**

`Option<float64>`。读取列表前 8 字节，不足则返回 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
bytesToFloat64(bytes, bigEndian);
```

**源码**：[source/std/core.lep:905](../../source/std/core.lep#L905)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-83"></a>

### bytesToFloat64（84）

**声明**

```lepus
fn bytesToFloat64(List<uint8> bytes) -> Option<float64>;
```

**行为**

默认小端列表解码。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `bytes` | `List<uint8> bytes` | 输入或输出字节存储 | 无 |

**返回值**

`Option<float64>`。默认小端列表解码。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
bytesToFloat64(bytes);
```

**源码**：[source/std/core.lep:910](../../source/std/core.lep#L910)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-84"></a>

### bytesToFloat64（85）

**声明**

```lepus
fn bytesToFloat64(uint8 &const bytes, int64 count, bool bigEndian) -> Option<float64>;
```

**行为**

从固定数组或指针读取前 8 字节；调用者保证 count 为有效长度。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `bytes` | `uint8 &const bytes` | 输入或输出字节存储 | 无 |
| `count` | `int64 count` | 元素或字节数量，具体单位见行为说明 | 无 |
| `bigEndian` | `bool bigEndian` | true 为大端，false 为小端 | 无 |

**返回值**

`Option<float64>`。从固定数组或指针读取前 8 字节；调用者保证 count 为有效长度。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
bytesToFloat64(bytes, count, bigEndian);
```

**源码**：[source/std/core.lep:912](../../source/std/core.lep#L912)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-85"></a>

### bytesToFloat64（86）

**声明**

```lepus
fn bytesToFloat64(uint8 &const bytes, int64 count) -> Option<float64>;
```

**行为**

默认小端固定数组解码。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `bytes` | `uint8 &const bytes` | 输入或输出字节存储 | 无 |
| `count` | `int64 count` | 元素或字节数量，具体单位见行为说明 | 无 |

**返回值**

`Option<float64>`。默认小端固定数组解码。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
bytesToFloat64(bytes, count);
```

**源码**：[source/std/core.lep:917](../../source/std/core.lep#L917)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-86"></a>

### bytesToFloat64（87）

**声明**

```lepus
fn bytesToFloat64(uint8 bytes[], bool bigEndian) -> Option<float64>;
```

**行为**

从运行时数组读取，自动获取长度。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `bytes` | `uint8 bytes[]` | 输入或输出字节存储 | 无 |
| `bigEndian` | `bool bigEndian` | true 为大端，false 为小端 | 无 |

**返回值**

`Option<float64>`。从运行时数组读取，自动获取长度。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
bytesToFloat64(bytes, bigEndian);
```

**源码**：[source/std/core.lep:919](../../source/std/core.lep#L919)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-87"></a>

### bytesToFloat64（88）

**声明**

```lepus
fn bytesToFloat64(uint8 bytes[]) -> Option<float64>;
```

**行为**

默认小端运行时数组解码。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `bytes` | `uint8 bytes[]` | 输入或输出字节存储 | 无 |

**返回值**

`Option<float64>`。默认小端运行时数组解码。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
bytesToFloat64(bytes);
```

**源码**：[source/std/core.lep:921](../../source/std/core.lep#L921)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-88"></a>

### float64ToBytes（89）

**声明**

```lepus
fn float64ToBytes(float64 value, uint8 &mut bytes, int64 count, bool bigEndian) -> bool;
```

**行为**

写入数组前 8 项；容量不足返回 false，数组保持不变。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `float64 value` | 输入值或写入的新值 | 无 |
| `bytes` | `uint8 &mut bytes` | 输入或输出字节存储 | 无 |
| `count` | `int64 count` | 元素或字节数量，具体单位见行为说明 | 无 |
| `bigEndian` | `bool bigEndian` | true 为大端，false 为小端 | 无 |

**返回值**

`bool`。写入数组前 8 项；容量不足返回 false，数组保持不变。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
float64ToBytes(value, bytes, count, bigEndian);
```

**源码**：[source/std/core.lep:923](../../source/std/core.lep#L923)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-89"></a>

### float64ToBytes（90）

**声明**

```lepus
fn float64ToBytes(float64 value, uint8 &mut bytes, int64 count) -> bool;
```

**行为**

默认小端固定数组编码。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `float64 value` | 输入值或写入的新值 | 无 |
| `bytes` | `uint8 &mut bytes` | 输入或输出字节存储 | 无 |
| `count` | `int64 count` | 元素或字节数量，具体单位见行为说明 | 无 |

**返回值**

`bool`。默认小端固定数组编码。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
float64ToBytes(value, bytes, count);
```

**源码**：[source/std/core.lep:928](../../source/std/core.lep#L928)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-90"></a>

### float64ToBytes（91）

**声明**

```lepus
fn float64ToBytes(float64 value, uint8[] &mut bytes, bool bigEndian) -> bool;
```

**行为**

编码到运行时数组的可变引用，自动获取容量；调用时传入 &array。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `float64 value` | 输入值或写入的新值 | 无 |
| `bytes` | `uint8[] &mut bytes` | 输入或输出字节存储 | 无 |
| `bigEndian` | `bool bigEndian` | true 为大端，false 为小端 | 无 |

**返回值**

`bool`。编码到运行时数组的可变引用，自动获取容量；调用时传入 &array。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
float64ToBytes(value, bytes, bigEndian);
```

**源码**：[source/std/core.lep:930](../../source/std/core.lep#L930)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-91"></a>

### float64ToBytes（92）

**声明**

```lepus
fn float64ToBytes(float64 value, uint8[] &mut bytes) -> bool;
```

**行为**

默认小端运行时数组编码；调用时传入 &array。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `float64 value` | 输入值或写入的新值 | 无 |
| `bytes` | `uint8[] &mut bytes` | 输入或输出字节存储 | 无 |

**返回值**

`bool`。默认小端运行时数组编码；调用时传入 &array。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
float64ToBytes(value, bytes);
```

**源码**：[source/std/core.lep:935](../../source/std/core.lep#L935)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-92"></a>

### assert（93）

**声明**

```lepus
fn assert(bool condition);
```

**行为**

condition 为真时继续，为假时以指定诊断文本和可选行号触发 panic。

中止统一使用 std::core::panic，编译器与运行时通过 `__std_panic` 执行停机。 断言使用下面的标准库函数，它们在条件失败时调用 `std::core::panic`。 带消息的重载让标准库自己的前置检查 也能给出人话（例如 range 的步长）。 带 `int64 line` 的重载给文件末尾的系统宏 `$assert(...)` 用：宏把调用点的 `$line` 传进来，失败时就地报出**源码行号**，不必每处自己写文案。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `condition` | `bool condition` | 待验证的布尔条件 | 无 |

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。
显式前置检查：`x) 的 x 为假"`。
实现包含 panic 分支；调用前应处理空值或失败状态。

**调用形式**

```lepus
assert(condition);
```

**源码**：[source/std/core.lep:948](../../source/std/core.lep#L948)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-93"></a>

### assert（94）

**声明**

```lepus
fn assert(bool condition, String message);
```

**行为**

condition 为真时继续，为假时以指定诊断文本和可选行号触发 panic。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `condition` | `bool condition` | 待验证的布尔条件 | 无 |
| `message` | `String message` | 诊断文本或消息载荷 | 无 |

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。
实现包含 panic 分支；调用前应处理空值或失败状态。

**调用形式**

```lepus
assert(condition, message);
```

**源码**：[source/std/core.lep:952](../../source/std/core.lep#L952)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-94"></a>

### assert（95）

**声明**

```lepus
fn assert(bool condition, int64 line);
```

**行为**

condition 为真时继续，为假时以指定诊断文本和可选行号触发 panic。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `condition` | `bool condition` | 待验证的布尔条件 | 无 |
| `line` | `int64 line` | 用于诊断的源码行号 | 无 |

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。
实现包含 panic 分支；调用前应处理空值或失败状态。

**调用形式**

```lepus
assert(condition, line);
```

**源码**：[source/std/core.lep:956](../../source/std/core.lep#L956)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-95"></a>

### assert（96）

**声明**

```lepus
fn assert(bool condition, String message, int64 line);
```

**行为**

condition 为真时继续，为假时以指定诊断文本和可选行号触发 panic。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `condition` | `bool condition` | 待验证的布尔条件 | 无 |
| `message` | `String message` | 诊断文本或消息载荷 | 无 |
| `line` | `int64 line` | 用于诊断的源码行号 | 无 |

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。
实现包含 panic 分支；调用前应处理空值或失败状态。

**调用形式**

```lepus
assert(condition, message, line);
```

**源码**：[source/std/core.lep:960](../../source/std/core.lep#L960)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-96"></a>

### Try::branch（97）

**声明**

```lepus
fn branch() -> TryBranch<T, R>;
```

**行为**

只读拆分传播值，Continue 产生成功载荷，Break 携带失败载荷。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`TryBranch<T, R>`。只读拆分传播值，Continue 产生成功载荷，Break 携带失败载荷。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.branch();
```

**源码**：[source/std/core.lep:971](../../source/std/core.lep#L971)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-97"></a>

### TryMove::intoBranch（98）

**声明**

```lepus
fn intoBranch() -> TryBranch<T, R>;
```

**行为**

在移动拥有值后拆分传播值，结果遵守成功与失败载荷的所有权规则。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`TryBranch<T, R>`。在移动拥有值后拆分传播值，结果遵守成功与失败载荷的所有权规则。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.intoBranch();
```

**源码**：[source/std/core.lep:973](../../source/std/core.lep#L973)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-98"></a>

### FromResidual::fromResidual（99）

**声明**

```lepus
static fn fromResidual(R residual) -> F;
```

**行为**

静态地将匹配的传播载荷构造为当前函数的返回类型。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `residual` | `R residual` | 向当前函数返回类型传递的失败载荷。 | 无 |

**返回值**

`F`。静态地将匹配的传播载荷构造为当前函数的返回类型。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
FromResidual<F, R>::fromResidual(residual);
```

**源码**：[source/std/core.lep:975](../../source/std/core.lep#L975)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-99"></a>

### Option::branch（100）

**声明**

```lepus
fn branch() -> TryBranch<T, NoneResidual>;
```

**行为**

只读拆分传播值，Continue 产生成功载荷，Break 携带失败载荷。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`TryBranch<T, NoneResidual>`。只读拆分传播值，Continue 产生成功载荷，Break 携带失败载荷。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.branch();
```

**源码**：[source/std/core.lep:980](../../source/std/core.lep#L980)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-100"></a>

### Option::intoBranch（101）

**声明**

```lepus
fn intoBranch() -> TryBranch<T, NoneResidual>;
```

**行为**

在移动拥有值后拆分传播值，结果遵守成功与失败载荷的所有权规则。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`TryBranch<T, NoneResidual>`。在移动拥有值后拆分传播值，结果遵守成功与失败载荷的所有权规则。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.intoBranch();
```

**源码**：[source/std/core.lep:986](../../source/std/core.lep#L986)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-101"></a>

### Option::fromResidual（102）

**声明**

```lepus
static fn fromResidual(NoneResidual residual) -> Option<T>;
```

**行为**

静态地将匹配的传播载荷构造为当前函数的返回类型。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `residual` | `NoneResidual residual` | 向当前函数返回类型传递的失败载荷。 | 无 |

**返回值**

`Option<T>`。静态地将匹配的传播载荷构造为当前函数的返回类型。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
Option<T>::fromResidual(residual);
```

**源码**：[source/std/core.lep:990](../../source/std/core.lep#L990)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-102"></a>

### Option::isValue（103）

**声明**

```lepus
fn isValue() -> bool;
```

**行为**

判断 Option 是否含 Value。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。判断 Option 是否含 Value。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.isValue();
```

**源码**：[source/std/core.lep:991](../../source/std/core.lep#L991)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-103"></a>

### Option::isNone（104）

**声明**

```lepus
fn isNone() -> bool;
```

**行为**

判断 Option 是否为 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。判断 Option 是否为 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.isNone();
```

**源码**：[source/std/core.lep:1000](../../source/std/core.lep#L1000)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-104"></a>

### Option::take（105）

**声明**

```lepus
fn take() -> T;
```

**行为**

最多输出前 count 项。

转移整个结果并取出成功载荷；源结果随后不可使用。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`T`。最多输出前 count 项。

**错误与边界**

遵循本页“公共约定与错误边界”。
实现包含 panic 分支；调用前应处理空值或失败状态。

**调用形式**

```lepus
obj.take();
```

**源码**：[source/std/core.lep:1003](../../source/std/core.lep#L1003)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-105"></a>

### Option::unwrap（106）

**声明**

```lepus
fn unwrap() -> T;
```

**行为**

提取成功载荷；None/Fail 时 panic。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`T`。提取成功载荷；None/Fail 时 panic。

**错误与边界**

遵循本页“公共约定与错误边界”。
实现包含 panic 分支；调用前应处理空值或失败状态。

**调用形式**

```lepus
obj.unwrap();
```

**源码**：[source/std/core.lep:1013](../../source/std/core.lep#L1013)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-106"></a>

### Option::unwrapOr（107）

**声明**

```lepus
fn unwrapOr(T fallback) -> T;
```

**行为**

提取成功载荷；None/Fail 时返回 fallback。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `fallback` | `T fallback` | 失败/空值分支的替代值 | 无 |

**返回值**

`T`。提取成功载荷；None/Fail 时返回 fallback。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.unwrapOr(fallback);
```

**源码**：[source/std/core.lep:1022](../../source/std/core.lep#L1022)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-107"></a>

### Option::expect（108）

**声明**

```lepus
fn expect(String message) -> T;
```

**行为**

提取成功载荷；None/Fail 时以 message 触发 panic。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `message` | `String message` | 诊断文本或消息载荷 | 无 |

**返回值**

`T`。提取成功载荷；None/Fail 时以 message 触发 panic。

**错误与边界**

遵循本页“公共约定与错误边界”。
实现包含 panic 分支；调用前应处理空值或失败状态。

**调用形式**

```lepus
obj.expect(message);
```

**源码**：[source/std/core.lep:1031](../../source/std/core.lep#L1031)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-108"></a>

### Option::transform（109）

**声明**

```lepus
fn transform(T fn(T) mapper) -> Option<T>;
```

**行为**

成功时调用 mapper 转换载荷，失败分支保持不变。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `mapper` | `T fn(T) mapper` | 转换回调，签名决定输入和输出类型 | 无 |

**返回值**

`Option<T>`。成功时调用 mapper 转换载荷，失败分支保持不变。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.transform(mapper);
```

**源码**：[source/std/core.lep:1040](../../source/std/core.lep#L1040)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-109"></a>

### Option::andThen（110）

**声明**

```lepus
fn andThen(Option<T> fn(T) mapper) -> Option<T>;
```

**行为**

成功时调用返回同族 Option/Result 的 mapper，将结果展平。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `mapper` | `Option<T> fn(T) mapper` | 转换回调，签名决定输入和输出类型 | 无 |

**返回值**

`Option<T>`。成功时调用返回同族 Option/Result 的 mapper，将结果展平。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.andThen(mapper);
```

**源码**：[source/std/core.lep:1049](../../source/std/core.lep#L1049)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-110"></a>

### Result::branch（111）

**声明**

```lepus
fn branch() -> TryBranch<T, ErrorResidual<E>>;
```

**行为**

只读拆分传播值，Continue 产生成功载荷，Break 携带失败载荷。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`TryBranch<T, ErrorResidual<E>>`。只读拆分传播值，Continue 产生成功载荷，Break 携带失败载荷。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.branch();
```

**源码**：[source/std/core.lep:1070](../../source/std/core.lep#L1070)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-111"></a>

### Result::intoBranch（112）

**声明**

```lepus
fn intoBranch() -> TryBranch<T, ErrorResidual<E>>;
```

**行为**

在移动拥有值后拆分传播值，结果遵守成功与失败载荷的所有权规则。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`TryBranch<T, ErrorResidual<E>>`。在移动拥有值后拆分传播值，结果遵守成功与失败载荷的所有权规则。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.intoBranch();
```

**源码**：[source/std/core.lep:1080](../../source/std/core.lep#L1080)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-112"></a>

### Result::fromResidual（113）

**声明**

```lepus
static fn fromResidual(ErrorResidual<E> residual) -> Result<T,E>;
```

**行为**

静态地将匹配的传播载荷构造为当前函数的返回类型。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `residual` | `ErrorResidual<E> residual` | 向当前函数返回类型传递的失败载荷。 | 无 |

**返回值**

`Result<T,E>`。静态地将匹配的传播载荷构造为当前函数的返回类型。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
Result<T, E>::fromResidual(residual);
```

**源码**：[source/std/core.lep:1086](../../source/std/core.lep#L1086)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-113"></a>

### Result::ok（114）

**声明**

```lepus
fn ok() -> Option<T>;
```

**行为**

成功时保留值，失败时明确丢弃错误信息并返回 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Option<T>`。成功时保留值，失败时明确丢弃错误信息并返回 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.ok();
```

**源码**：[source/std/core.lep:1087](../../source/std/core.lep#L1087)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-114"></a>

### Result::isOk（115）

**声明**

```lepus
fn isOk() -> bool;
```

**行为**

判断 Result 是否为 Ok。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。判断 Result 是否为 Ok。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.isOk();
```

**源码**：[source/std/core.lep:1093](../../source/std/core.lep#L1093)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-115"></a>

### Result::isErr（116）

**声明**

```lepus
fn isErr() -> bool;
```

**行为**

判断 Result 是否为 Fail。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。判断 Result 是否为 Fail。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.isErr();
```

**源码**：[source/std/core.lep:1102](../../source/std/core.lep#L1102)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-116"></a>

### Result::take（117）

**声明**

```lepus
fn take() -> T;
```

**行为**

最多输出前 count 项。

转移整个结果并取出成功载荷；源结果随后不可使用。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`T`。最多输出前 count 项。

**错误与边界**

遵循本页“公共约定与错误边界”。
实现包含 panic 分支；调用前应处理空值或失败状态。

**调用形式**

```lepus
obj.take();
```

**源码**：[source/std/core.lep:1105](../../source/std/core.lep#L1105)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-117"></a>

### Result::unwrap（118）

**声明**

```lepus
fn unwrap() -> T;
```

**行为**

提取成功载荷；None/Fail 时 panic。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`T`。提取成功载荷；None/Fail 时 panic。

**错误与边界**

遵循本页“公共约定与错误边界”。
实现包含 panic 分支；调用前应处理空值或失败状态。

**调用形式**

```lepus
obj.unwrap();
```

**源码**：[source/std/core.lep:1115](../../source/std/core.lep#L1115)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-118"></a>

### Result::unwrapOr（119）

**声明**

```lepus
fn unwrapOr(T fallback) -> T;
```

**行为**

提取成功载荷；None/Fail 时返回 fallback。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `fallback` | `T fallback` | 失败/空值分支的替代值 | 无 |

**返回值**

`T`。提取成功载荷；None/Fail 时返回 fallback。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.unwrapOr(fallback);
```

**源码**：[source/std/core.lep:1124](../../source/std/core.lep#L1124)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-119"></a>

### Result::expect（120）

**声明**

```lepus
fn expect(String message) -> T;
```

**行为**

提取成功载荷；None/Fail 时以 message 触发 panic。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `message` | `String message` | 诊断文本或消息载荷 | 无 |

**返回值**

`T`。提取成功载荷；None/Fail 时以 message 触发 panic。

**错误与边界**

遵循本页“公共约定与错误边界”。
实现包含 panic 分支；调用前应处理空值或失败状态。

**调用形式**

```lepus
obj.expect(message);
```

**源码**：[source/std/core.lep:1133](../../source/std/core.lep#L1133)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-120"></a>

### Result::takeError（121）

**声明**

```lepus
fn takeError() -> E;
```

**行为**

转移整个结果并取出错误载荷；源结果随后不可使用。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`E`。转移整个结果并取出错误载荷；源结果随后不可使用。

**错误与边界**

遵循本页“公共约定与错误边界”。
实现包含 panic 分支；调用前应处理空值或失败状态。

**调用形式**

```lepus
obj.takeError();
```

**源码**：[source/std/core.lep:1143](../../source/std/core.lep#L1143)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-121"></a>

### Result::error（122）

**声明**

```lepus
fn error() -> E;
```

**行为**

提取 Fail 载荷；Ok 时 panic。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`E`。提取 Fail 载荷；Ok 时 panic。

**错误与边界**

遵循本页“公共约定与错误边界”。
实现包含 panic 分支；调用前应处理空值或失败状态。

**调用形式**

```lepus
obj.error();
```

**源码**：[source/std/core.lep:1153](../../source/std/core.lep#L1153)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-122"></a>

### Result::transform（123）

**声明**

```lepus
fn transform(T fn(T) mapper) -> Result<T, E>;
```

**行为**

成功时调用 mapper 转换载荷，失败分支保持不变。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `mapper` | `T fn(T) mapper` | 转换回调，签名决定输入和输出类型 | 无 |

**返回值**

`Result<T, E>`。成功时调用 mapper 转换载荷，失败分支保持不变。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.transform(mapper);
```

**源码**：[source/std/core.lep:1162](../../source/std/core.lep#L1162)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-123"></a>

### Result::andThen（124）

**声明**

```lepus
fn andThen(Result<T, E> fn(T) mapper) -> Result<T, E>;
```

**行为**

成功时调用返回同族 Option/Result 的 mapper，将结果展平。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `mapper` | `Result<T, E> fn(T) mapper` | 转换回调，签名决定输入和输出类型 | 无 |

**返回值**

`Result<T, E>`。成功时调用返回同族 Option/Result 的 mapper，将结果展平。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.andThen(mapper);
```

**源码**：[source/std/core.lep:1171](../../source/std/core.lep#L1171)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-124"></a>

### NextValue::nextValue（125）

**声明**

```lepus
fn nextValue(T end, bool inclusive) -> Option<T>;
```

**行为**

使用接收者的游标状态、end 与 inclusive 产生下一项，并推进游标；返回 None 结束区间。

取得下一项，由实现判断边界并维护游标状态。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `end` | `T end` | 区间终点。 | 无 |
| `inclusive` | `bool inclusive` | 是否包含终点。 | 无 |

**返回值**

`Option<T>`。下一项，或表示遍历结束的 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.nextValue(end, inclusive);
```

**源码**：[source/std/core.lep:1195](../../source/std/core.lep#L1195)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-125"></a>

### Pair::create（126）

**声明**

```lepus
static fn create(K first, V second) -> Pair<K, V>;
```

**行为**

创建Pair，返回可供后续操作的值。

从两个值复制构造键值对。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `first` | `K first` | 键或第一项。 | 无 |
| `second` | `V second` | 值或第二项。 | 无 |

**返回值**

`Pair<K, V>`。拥有独立字段值的 Pair。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
Pair<K, V>::create(first, second);
```

**源码**：[source/std/core.lep:1251](../../source/std/core.lep#L1251)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-126"></a>

### Pair::create（127）

**声明**

```lepus
static fn create((K, V) value) -> Pair<K, V>;
```

**行为**

创建Pair，返回可供后续操作的值。

从二元组复制构造键值对。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `(K, V) value` | 提供 first 与 second 的两个值。 | 无 |

**返回值**

`Pair<K, V>`。拥有独立字段值的 Pair。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
Pair<K, V>::create(value);
```

**源码**：[source/std/core.lep:1261](../../source/std/core.lep#L1261)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-127"></a>

### Pair::toTuple（128）

**声明**

```lepus
fn toTuple() -> (K, V);
```

**行为**

将键值对的两个字段复制为二元组。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`(K, V)`。按 first、second 顺序保存独立值的二元组。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.toTuple();
```

**源码**：[source/std/core.lep:1270](../../source/std/core.lep#L1270)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-128"></a>

### isType（129）

**声明**

```lepus
fn isType<T>(Any &const value) -> bool;
```

**行为**

判断盒子是否保存精确的 T 类型，不比较公开整数编号。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `Any &const value` | 输入值或写入的新值 | 无 |

**返回值**

`bool`。判断盒子是否保存精确的 T 类型，不比较公开整数编号。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
isType<T>(value);
```

**源码**：[source/std/core.lep:1293](../../source/std/core.lep#L1293)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-129"></a>

### tryGet（130）

**声明**

```lepus
fn tryGet<T>(Any &const value) -> Option<T>;
```

**行为**

类型匹配时复制拥有值；不匹配或空盒子返回 None。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `Any &const value` | 输入值或写入的新值 | 无 |

**返回值**

`Option<T>`。类型匹配时复制拥有值；不匹配或空盒子返回 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
tryGet<T>(value);
```

**源码**：[source/std/core.lep:1295](../../source/std/core.lep#L1295)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-130"></a>

### tryGetReference（131）

**声明**

```lepus
fn tryGetReference<T>(Any &const value) -> Option<T &const>;
```

**行为**

安全借用只读值或兼容接口，引用不得超过盒子的寿命。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `Any &const value` | 输入值或写入的新值 | 无 |

**返回值**

`Option<T &const>`。安全借用只读值或兼容接口，引用不得超过盒子的寿命。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
tryGetReference<T>(value);
```

**源码**：[source/std/core.lep:1301](../../source/std/core.lep#L1301)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-131"></a>

### tryGetMut（132）

**声明**

```lepus
fn tryGetMut<T>(Any &mut value) -> Option<T &mut>;
```

**行为**

安全借用可写值或兼容接口，要求盒子可写。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `Any &mut value` | 输入值或写入的新值 | 无 |

**返回值**

`Option<T &mut>`。安全借用可写值或兼容接口，要求盒子可写。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
tryGetMut<T>(value);
```

**源码**：[source/std/core.lep:1306](../../source/std/core.lep#L1306)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-132"></a>

### stringBytes（133）

**声明**

```lepus
fn stringBytes(String text) -> List<uint8>;
```

**行为**

返回字符串的完整 UTF-8 字节副本，不执行字符边界索引。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `text` | `String text` | 输入文本，位置与长度通常按字节 | 无 |

**返回值**

`List<uint8>`。返回字符串的完整 UTF-8 字节副本，不执行字符边界索引。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
stringBytes(text);
```

**源码**：[source/std/core.lep:1323](../../source/std/core.lep#L1323)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-133"></a>

### BarePtr::leftAdd（134）

**声明**

```lepus
fn leftAdd(int64 elements) -> BarePtr<T>;
```

**行为**

实现 p + elements；按静态元素大小偏移，不访问内存或检测运行时类型。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `elements` | `int64 elements` | 按静态元素大小计算的指针偏移数量。 | 无 |

**返回值**

`BarePtr<T>`。实现 p + elements；按静态元素大小偏移，不访问内存或检测运行时类型。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.leftAdd(elements);
```

**源码**：[source/std/core.lep:1376](../../source/std/core.lep#L1376)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-134"></a>

### BarePtr::rightAdd（135）

**声明**

```lepus
fn rightAdd(int64 elements) -> BarePtr<T>;
```

**行为**

实现 elements + p，与 p + elements 相同。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `elements` | `int64 elements` | 按静态元素大小计算的指针偏移数量。 | 无 |

**返回值**

`BarePtr<T>`。实现 elements + p，与 p + elements 相同。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.rightAdd(elements);
```

**源码**：[source/std/core.lep:1383](../../source/std/core.lep#L1383)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-135"></a>

### BarePtr::leftSub（136）

**声明**

```lepus
fn leftSub(int64 elements) -> BarePtr<T>;
```

**行为**

实现 p - elements；按静态元素大小反向偏移。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `elements` | `int64 elements` | 按静态元素大小计算的指针偏移数量。 | 无 |

**返回值**

`BarePtr<T>`。实现 p - elements；按静态元素大小反向偏移。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.leftSub(elements);
```

**源码**：[source/std/core.lep:1385](../../source/std/core.lep#L1385)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-136"></a>

### BarePtr::leftSub（137）

**声明**

```lepus
fn leftSub(BarePtr<T> other) -> int64;
```

**行为**

实现 p - other，验证两者属于同一存活分配后返回完整元素距离。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `other` | `BarePtr<T> other` | 另一操作数 | 无 |

**返回值**

`int64`。实现 p - other，验证两者属于同一存活分配后返回完整元素距离。

**错误与边界**

遵循本页“公共约定与错误边界”。
显式前置检查：`self.storage != 0u && self.storage == other.storage, "裸指针相减要求同一来源分配"`。
显式前置检查：`bytes % __rawSize(T) == 0`。

**调用形式**

```lepus
obj.leftSub(other);
```

**源码**：[source/std/core.lep:1392](../../source/std/core.lep#L1392)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-137"></a>

### barePointer（138）

**声明**

```lepus
unsafe fn barePointer<T>(RawPtr<T> pointer) -> BarePtr<T>;
```

**行为**

取得原始分配中的裸地址，允许未初始化及尾后位置，不检测元素类型。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `pointer` | `RawPtr<T> pointer` | 有元素类型的原始指针；调用方保证其分配与元素寿命有效。 | 无 |

**返回值**

`BarePtr<T>`。取得原始分配中的裸地址，允许未初始化及尾后位置，不检测元素类型。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
barePointer(pointer);
```

**源码**：[source/std/core.lep:1439](../../source/std/core.lep#L1439)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-138"></a>

### pointerFromAddress（139）

**声明**

```lepus
unsafe fn pointerFromAddress<T>(int64 address) -> BarePtr<T>;
```

**行为**

将数值字节地址解释为裸指针，不验证类型、初始化状态或可解引用性。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `address` | `int64 address` | Lepus 逻辑字节地址；调用方保证布局与有效访问范围。 | 无 |

**返回值**

`BarePtr<T>`。将数值字节地址解释为裸指针，不验证类型、初始化状态或可解引用性。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
pointerFromAddress<T>(address);
```

**源码**：[source/std/core.lep:1449](../../source/std/core.lep#L1449)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-139"></a>

### dereference（140）

**声明**

```lepus
unsafe fn dereference<T>(BarePtr<T> pointer) -> T &mut;
```

**行为**

将裸地址解释为可变引用；调用者负责布局、对齐、初始化和所有权正确性。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `pointer` | `BarePtr<T> pointer` | 有元素类型的原始指针；调用方保证其分配与元素寿命有效。 | 无 |

**返回值**

`T &mut`。将裸地址解释为可变引用；调用者负责布局、对齐、初始化和所有权正确性。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
dereference(pointer);
```

**源码**：[source/std/core.lep:1469](../../source/std/core.lep#L1469)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-140"></a>

### memcpy（141）

**声明**

```lepus
unsafe fn memcpy<T,U>(BarePtr<T> destination, BarePtr<U> source, int64 bytes);
```

**行为**

按字节复制完整范围；不检测类型或处理资源所有权，非零范围必须有效且不重叠。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `destination` | `BarePtr<T> destination` | 目标逻辑地址。 | 无 |
| `source` | `BarePtr<U> source` | 源逻辑地址；可与目标使用不同静态元素类型。 | 无 |
| `bytes` | `int64 bytes` | 复制的字节数，必须非负；零长度允许空指针。 | 无 |

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
memcpy(destination, source, bytes);
```

**源码**：[source/std/core.lep:1480](../../source/std/core.lep#L1480)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-141"></a>

### memset（142）

**声明**

```lepus
unsafe fn memset<T>(BarePtr<T> destination, uint8 value, int64 bytes);
```

**行为**

按字节填充完整范围；不检测类型或清理旧值，调用者负责资源与初始化状态。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `destination` | `BarePtr<T> destination` | 目标逻辑地址。 | 无 |
| `value` | `uint8 value` | 重复写入的单个字节。 | 无 |
| `bytes` | `int64 bytes` | 填充的字节数，必须非负；零长度允许空指针。 | 无 |

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
memset(destination, value, bytes);
```

**源码**：[source/std/core.lep:1493](../../source/std/core.lep#L1493)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-142"></a>

### initAt（143）

**声明**

```lepus
unsafe fn initAt<T>(RawPtr<T> pointer, T value);
```

**行为**

在原始槽位就地接管一个完整值，目标必须未初始化。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `pointer` | `RawPtr<T> pointer` | 有元素类型的原始指针；调用方保证其分配与元素寿命有效。 | 无 |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
initAt(pointer, value);
```

**源码**：[source/std/core.lep:1501](../../source/std/core.lep#L1501)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-143"></a>

### readAt（144）

**声明**

```lepus
unsafe fn readAt<T>(RawPtr<T> pointer) -> T;
```

**行为**

从已初始化槽位取得独立副本；需要调用方保证指针与存储寿命有效。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `pointer` | `RawPtr<T> pointer` | 有元素类型的原始指针；调用方保证其分配与元素寿命有效。 | 无 |

**返回值**

`T`。从已初始化槽位取得独立副本；需要调用方保证指针与存储寿命有效。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
readAt(pointer);
```

**源码**：[source/std/core.lep:1511](../../source/std/core.lep#L1511)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-144"></a>

### borrowAt（145）

**声明**

```lepus
unsafe fn borrowAt<T>(RawPtr<T> pointer) -> T &mut;
```

**行为**

借出已初始化元素；调用方必须保证引用不超过原始存储的有效寿命。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `pointer` | `RawPtr<T> pointer` | 有元素类型的原始指针；调用方保证其分配与元素寿命有效。 | 无 |

**返回值**

`T &mut`。借出已初始化元素；调用方必须保证引用不超过原始存储的有效寿命。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
borrowAt(pointer);
```

**源码**：[source/std/core.lep:1520](../../source/std/core.lep#L1520)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-145"></a>

### withBorrowAt（146）

**声明**

```lepus
unsafe fn withBorrowAt<T>(RawPtr<T> pointer, void fn(T &mut) use);
```

**行为**

在一次同步回调内可写地借用槽位。回调结束时释放借用，期间禁止移出、搬移或关闭存储。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `pointer` | `RawPtr<T> pointer` | 要借用的已初始化槽位。 | 无 |
| `use` | `void fn(T &mut) use` | 持有元素可写引用的同步回调。 | 无 |

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
withBorrowAt<T>(pointer, use);
```

**源码**：[source/std/core.lep:1530](../../source/std/core.lep#L1530)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-146"></a>

### takeAt（147）

**声明**

```lepus
unsafe fn takeAt<T>(RawPtr<T> pointer) -> T;
```

**行为**

移出已初始化槽位；成功后原槽位不再持有元素。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `pointer` | `RawPtr<T> pointer` | 有元素类型的原始指针；调用方保证其分配与元素寿命有效。 | 无 |

**返回值**

`T`。移出已初始化槽位；成功后原槽位不再持有元素。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
takeAt(pointer);
```

**源码**：[source/std/core.lep:1540](../../source/std/core.lep#L1540)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-147"></a>

### dropAt（148）

**声明**

```lepus
unsafe fn dropAt<T>(RawPtr<T> pointer);
```

**行为**

清理恰好一个已初始化元素，保留原始容量。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `pointer` | `RawPtr<T> pointer` | 有元素类型的原始指针；调用方保证其分配与元素寿命有效。 | 无 |

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
dropAt(pointer);
```

**源码**：[source/std/core.lep:1551](../../source/std/core.lep#L1551)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-148"></a>

### relocateNonOverlapping（149）

**声明**

```lepus
unsafe fn relocateNonOverlapping<T>(RawPtr<T> destination, RawPtr<T> source, int64 count);
```

**行为**

验证移动范围后逐元素转移所有权，目标范围必须全部未初始化且不重叠。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `destination` | `RawPtr<T> destination` | 可写目标存储首地址 | 无 |
| `source` | `RawPtr<T> source` | 输入游标、存储或事件来源值 | 无 |
| `count` | `int64 count` | 元素或字节数量，具体单位见行为说明 | 无 |

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。
显式前置检查：`count >= 0`。
显式前置检查：`source.index >= 0 && source.index <= sourceCapacity && count <= sourceCapacity - source.index`。
显式前置检查：`destination.index >= 0 && destination.index <= destinationCapacity && count <= destinationCapacity - destination.index`。
显式前置检查：`source.storage != destination.storage || destination.index >= source.index + count || source.index >= destination.index + count`。

**调用形式**

```lepus
relocateNonOverlapping(destination, source, count);
```

**源码**：[source/std/core.lep:1558](../../source/std/core.lep#L1558)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-149"></a>

### RawStorage::allocate（150）

**声明**

```lepus
static fn allocate(int64 capacity) -> RawStorage<T>;
```

**行为**



**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `capacity` | `int64 capacity` | 原始存储的元素容量，必须非负。 | 无 |

**返回值**

`RawStorage<T>`。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
RawStorage<T>::allocate(capacity);
```

**源码**：[source/std/core.lep:1592](../../source/std/core.lep#L1592)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-150"></a>

### RawStorage::capacity（151）

**声明**

```lepus
fn capacity() -> int64;
```

**行为**



**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`int64`。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.capacity();
```

**源码**：[source/std/core.lep:1600](../../source/std/core.lep#L1600)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-151"></a>

### RawStorage::pointer（152）

**声明**

```lepus
fn pointer(int64 index) -> RawPtr<T>;
```

**行为**



**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `index` | `int64 index` | 从 0 开始的位置 | 无 |

**返回值**

`RawPtr<T>`。

**错误与边界**

遵循本页“公共约定与错误边界”。
显式前置检查：`self.handle != 0u && index >= 0 && index <= self.capacity()`。

**调用形式**

```lepus
obj.pointer(index);
```

**源码**：[source/std/core.lep:1605](../../source/std/core.lep#L1605)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-152"></a>

### RawStorage::isInitialized（153）

**声明**

```lepus
fn isInitialized(int64 index) -> bool;
```

**行为**



**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `index` | `int64 index` | 从 0 开始的位置 | 无 |

**返回值**

`bool`。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.isInitialized(index);
```

**源码**：[source/std/core.lep:1613](../../source/std/core.lep#L1613)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-153"></a>

### RawStorage::close（154）

**声明**

```lepus
fn close();
```

**行为**



**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.close();
```

**源码**：[source/std/core.lep:1617](../../source/std/core.lep#L1617)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-154"></a>

### Box::newBox（155）

**声明**

```lepus
static fn newBox(T value) -> Box<T>;
```

**行为**

把一个值放入独占的堆盒。可复制的实参可按值传入，转移所有权时使用 move。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 要装箱的值。 | 无 |

**返回值**

`Box<T>`。持有该值的 Box。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
Box<T>::newBox(value);
```

**源码**：[source/std/core.lep:1644](../../source/std/core.lep#L1644)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-155"></a>

### Box::isEmpty（156）

**声明**

```lepus
fn isEmpty() -> bool;
```

**行为**

查询当前 Box 是否为空。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。默认构造或关闭后为 true。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.isEmpty();
```

**源码**：[source/std/core.lep:1654](../../source/std/core.lep#L1654)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-156"></a>

### Box::get（157）

**声明**

```lepus
fn get() -> T;
```

**行为**

复制盒中的值，要求 T 可复制。空盒触发断言。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`T`。盒中值的独立副本。

**错误与边界**

遵循本页“公共约定与错误边界”。
显式前置检查：`!self.isEmpty(), "Box 为空"`。

**调用形式**

```lepus
obj.get();
```

**源码**：[source/std/core.lep:1659](../../source/std/core.lep#L1659)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-157"></a>

### Box::take（158）

**声明**

```lepus
fn take() -> T;
```

**行为**

消耗当前 Box 并释放堆存储。空盒触发断言。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`T`。从盒中移出的值。

**错误与边界**

遵循本页“公共约定与错误边界”。
显式前置检查：`!self.isEmpty(), "Box 为空"`。

**调用形式**

```lepus
obj.take();
```

**源码**：[source/std/core.lep:1667](../../source/std/core.lep#L1667)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-158"></a>

### Box::close（159）

**声明**

```lepus
fn close();
```

**行为**

销毁仍在盒中的值并释放堆存储。可以重复关闭。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.close();
```

**源码**：[source/std/core.lep:1674](../../source/std/core.lep#L1674)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-159"></a>

### IterNext::next（160）

**声明**

```lepus
fn next() -> Option<T>;
```

**行为**

消费并返回下一项，当前无项时 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Option<T>`。下一项；耗尽时返回 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.next();
```

**源码**：[source/std/core.lep:2480](../../source/std/core.lep#L2480)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-160"></a>

### IterNext::sizeHint（161）

**声明**

```lepus
fn sizeHint() -> (int64, Option<int64>);
```

**行为**

返回剩余数量下界及可选上界；未知上界为 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`(int64, Option<int64>)`。返回剩余数量下界及可选上界；未知上界为 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.sizeHint();
```

**源码**：[source/std/core.lep:2485](../../source/std/core.lep#L2485)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-161"></a>

### Iter::peek（162）

**声明**

```lepus
fn peek() -> Option<T>;
```

**行为**

查看下一项并保留该项供后续消费。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Option<T>`。查看下一项并保留该项供后续消费。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.peek();
```

**源码**：[source/std/core.lep:2497](../../source/std/core.lep#L2497)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-162"></a>

### Iter::next（163）

**声明**

```lepus
fn next() -> Option<T>;
```

**行为**

消费并返回下一项，当前无项时 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Option<T>`。下一项；耗尽时返回 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.next();
```

**源码**：[source/std/core.lep:2509](../../source/std/core.lep#L2509)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-163"></a>

### Iter::sizeHint（164）

**声明**

```lepus
fn sizeHint() -> (int64, Option<int64>);
```

**行为**

返回剩余数量下界及可选上界；未知上界为 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`(int64, Option<int64>)`。返回剩余数量下界及可选上界；未知上界为 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.sizeHint();
```

**源码**：[source/std/core.lep:2523](../../source/std/core.lep#L2523)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-164"></a>

### Iter::iterator（165）

**声明**

```lepus
fn iterator(int64 index) -> Option<T>;
```

**行为**

读取指定迭代位置；无元素时返回 None。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `index` | `int64 index` | 从零开始的下标。 | 无 |

**返回值**

`Option<T>`。下一项；耗尽时返回 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.iterator(index);
```

**源码**：[source/std/core.lep:2549](../../source/std/core.lep#L2549)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-165"></a>

### Iter::count（166）

**声明**

```lepus
fn count() -> int64;
```

**行为**

消费并返回项数。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`int64`。消费并返回项数。

**错误与边界**

遵循本页“公共约定与错误边界”。
实现包含 panic 分支；调用前应处理空值或失败状态。

**调用形式**

```lepus
obj.count();
```

**源码**：[source/std/core.lep:2556](../../source/std/core.lep#L2556)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-166"></a>

### Iter::nth（167）

**声明**

```lepus
fn nth(int64 index) -> Option<T>;
```

**行为**

消费到从 0 开始的第 index 项，返回 Option。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `index` | `int64 index` | 从零开始的下标。 | 无 |

**返回值**

`Option<T>`。消费到从 0 开始的第 index 项，返回 Option。

**错误与边界**

遵循本页“公共约定与错误边界”。
显式前置检查：`index >= 0, "nth 下标不能为负数"`。

**调用形式**

```lepus
obj.nth(index);
```

**源码**：[source/std/core.lep:2572](../../source/std/core.lep#L2572)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-167"></a>

### Iter::last（168）

**声明**

```lepus
fn last() -> Option<T>;
```

**行为**

消费全部剩余项并返回最后一项。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Option<T>`。消费全部剩余项并返回最后一项。

**错误与边界**

遵循本页“公共约定与错误边界”。
实现包含 panic 分支；调用前应处理空值或失败状态。

**调用形式**

```lepus
obj.last();
```

**源码**：[source/std/core.lep:2588](../../source/std/core.lep#L2588)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-168"></a>

### Iter::all（169）

**声明**

```lepus
fn all(bool fn(T) predicate) -> bool;
```

**行为**

消费并判断是否全部满足谓词，空源为 true。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `predicate` | `bool fn(T) predicate` | 元素筛选条件。 | 无 |

**返回值**

`bool`。消费并判断是否全部满足谓词，空源为 true。

**错误与边界**

遵循本页“公共约定与错误边界”。
实现包含 panic 分支；调用前应处理空值或失败状态。

**调用形式**

```lepus
obj.all(predicate);
```

**源码**：[source/std/core.lep:2604](../../source/std/core.lep#L2604)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-169"></a>

### Iter::any（170）

**声明**

```lepus
fn any(bool fn(T) predicate) -> bool;
```

**行为**

消费并判断是否存在满足谓词的项，空源为 false。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `predicate` | `bool fn(T) predicate` | 元素筛选条件。 | 无 |

**返回值**

`bool`。消费并判断是否存在满足谓词的项，空源为 false。

**错误与边界**

遵循本页“公共约定与错误边界”。
实现包含 panic 分支；调用前应处理空值或失败状态。

**调用形式**

```lepus
obj.any(predicate);
```

**源码**：[source/std/core.lep:2621](../../source/std/core.lep#L2621)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-170"></a>

### Iter::find（171）

**声明**

```lepus
fn find(bool fn(T) predicate) -> Option<T>;
```

**行为**

消费到首个 predicate 为真的项并返回 Option。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `predicate` | `bool fn(T) predicate` | 元素筛选条件。 | 无 |

**返回值**

`Option<T>`。消费到首个 predicate 为真的项并返回 Option。

**错误与边界**

遵循本页“公共约定与错误边界”。
实现包含 panic 分支；调用前应处理空值或失败状态。

**调用形式**

```lepus
obj.find(predicate);
```

**源码**：[source/std/core.lep:2638](../../source/std/core.lep#L2638)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-171"></a>

### Iter::forEach（172）

**声明**

```lepus
fn forEach(void fn(T) action);
```

**行为**

逐项调用 action 并消费迭代器。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `action` | `void fn(T) action` | 元素处理函数。 | 无 |

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。
实现包含 panic 分支；调用前应处理空值或失败状态。

**调用形式**

```lepus
obj.forEach(action);
```

**源码**：[source/std/core.lep:2655](../../source/std/core.lep#L2655)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-172"></a>

### fromState（173）

**声明**

```lepus
fn fromState<T,S>(S state) -> Iter<T>;
```

**行为**

复制实现 IterNext<T> 的状态值到专有存储，返回 Iter<T>。

将实现 IterNext 的值装入独立游标。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `state` | `S state` | 初始状态值。 | 无 |

**返回值**

`Iter<T>`。复制实现 IterNext<T> 的状态值到专有存储，返回 Iter<T>。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
fromState<T,S>(state);
```

**源码**：[source/std/core.lep:2677](../../source/std/core.lep#L2677)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-173"></a>

### IteratorValueState::next（174）

**声明**

```lepus
fn next() -> Option<T>;
```

**行为**

消费并返回下一项，当前无项时 None。

从语言迭代协议读取下一项。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Option<T>`。本次元素，或表示迭代结束的 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.next();
```

**源码**：[source/std/core.lep:2691](../../source/std/core.lep#L2691)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-174"></a>

### IteratorValueState::sizeHint（175）

**声明**

```lepus
fn sizeHint() -> (int64, Option<int64>);
```

**行为**

返回剩余数量下界及可选上界；未知上界为 None。

提供未知长度的剩余项估计。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`(int64, Option<int64>)`。下界为零，上界未知。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.sizeHint();
```

**源码**：[source/std/core.lep:2702](../../source/std/core.lep#L2702)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-175"></a>

### fromIterator（176）

**声明**

```lepus
fn fromIterator<T,S : Iterator<T>>(S source) -> Iter<T>;
```

**行为**

复制实现 Iterator<T> 的来源值，建立可组合的独立惰性游标；不会消费来源变量。

复制语言迭代器值，建立可组合的独立游标。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `S source` | 实现 Iterator<T> 的来源值。 | 无 |

**返回值**

`Iter<T>`。拥有来源副本的惰性迭代器。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
fromIterator<T,S >>(source);
```

**源码**：[source/std/core.lep:2712](../../source/std/core.lep#L2712)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-176"></a>

### IterListState::next（177）

**声明**

```lepus
fn next() -> Option<T>;
```

**行为**

消费并返回下一项，当前无项时 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Option<T>`。下一项；耗尽时返回 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.next();
```

**源码**：[source/std/core.lep:2727](../../source/std/core.lep#L2727)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-177"></a>

### IterListState::sizeHint（178）

**声明**

```lepus
fn sizeHint() -> (int64, Option<int64>);
```

**行为**

返回剩余数量下界及可选上界；未知上界为 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`(int64, Option<int64>)`。返回剩余数量下界及可选上界；未知上界为 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.sizeHint();
```

**源码**：[source/std/core.lep:2739](../../source/std/core.lep#L2739)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-178"></a>

### fromList（179）

**声明**

```lepus
fn fromList<T>(List<T> values) -> Iter<T>;
```

**行为**

用列表值构造迭代器。

从列表创建独立值迭代器。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `values` | `List<T> values` | 操作参数。 | 无 |

**返回值**

`Iter<T>`。用列表值构造迭代器。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
fromList(values);
```

**源码**：[source/std/core.lep:2751](../../source/std/core.lep#L2751)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-179"></a>

### IterRangeState::next（180）

**声明**

```lepus
fn next() -> Option<int64>;
```

**行为**

消费并返回下一项，当前无项时 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Option<int64>`。下一项；耗尽时返回 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.next();
```

**源码**：[source/std/core.lep:2767](../../source/std/core.lep#L2767)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-180"></a>

### IterRangeState::sizeHint（181）

**声明**

```lepus
fn sizeHint() -> (int64, Option<int64>);
```

**行为**

返回剩余数量下界及可选上界；未知上界为 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`(int64, Option<int64>)`。返回剩余数量下界及可选上界；未知上界为 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.sizeHint();
```

**源码**：[source/std/core.lep:2784](../../source/std/core.lep#L2784)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-181"></a>

### intIter（182）

**声明**

```lepus
fn intIter(int64 start, int64 stop, int64 step) -> Iter<int64>;
```

**行为**

构造半开整数区间 [start,stop) 的惰性迭代器，步长不能为零。

按起止值和步长建立惰性整数迭代器。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `start` | `int64 start` | 区间起点。 | 无 |
| `stop` | `int64 stop` | 区间终点，不包含。 | 无 |
| `step` | `int64 step` | 步长。 | 无 |

**返回值**

`Iter<int64>`。构造半开整数区间 [start,stop) 的惰性迭代器，步长不能为零。

**错误与边界**

遵循本页“公共约定与错误边界”。
显式前置检查：`step != 0, "迭代器区间步长不能为零"`。

**调用形式**

```lepus
intIter(start, stop, step);
```

**源码**：[source/std/core.lep:2818](../../source/std/core.lep#L2818)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-182"></a>

### intIter（183）

**声明**

```lepus
fn intIter(int64 start, int64 stop) -> Iter<int64>;
```

**行为**

构造半开整数区间 [start,stop) 的惰性迭代器，步长不能为零。

按起止值和步长建立惰性整数迭代器。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `start` | `int64 start` | 区间起点。 | 无 |
| `stop` | `int64 stop` | 区间终点，不包含。 | 无 |

**返回值**

`Iter<int64>`。构造半开整数区间 [start,stop) 的惰性迭代器，步长不能为零。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
intIter(start, stop);
```

**源码**：[source/std/core.lep:2833](../../source/std/core.lep#L2833)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-183"></a>

### IterMapState::next（184）

**声明**

```lepus
fn next() -> Option<U>;
```

**行为**

消费并返回下一项，当前无项时 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Option<U>`。下一项；耗尽时返回 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.next();
```

**源码**：[source/std/core.lep:2845](../../source/std/core.lep#L2845)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-184"></a>

### IterMapState::sizeHint（185）

**声明**

```lepus
fn sizeHint() -> (int64, Option<int64>);
```

**行为**

返回剩余数量下界及可选上界；未知上界为 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`(int64, Option<int64>)`。返回剩余数量下界及可选上界；未知上界为 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.sizeHint();
```

**源码**：[source/std/core.lep:2856](../../source/std/core.lep#L2856)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-185"></a>

### map（186）

**声明**

```lepus
fn map<T,U>(Iter<T> source, U fn(T) callback) -> Iter<U>;
```

**行为**

惰性调用 mapper，将 T 转成 U。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `Iter<T> source` | 来源游标、容器或连续存储。 | 无 |
| `callback` | `U fn(T) callback` | 处理元素或累加状态的函数。 | 无 |

**返回值**

`Iter<U>`。惰性调用 mapper，将 T 转成 U。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
map(source, callback);
```

**源码**：[source/std/core.lep:2868](../../source/std/core.lep#L2868)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-186"></a>

### IterFilterState::next（187）

**声明**

```lepus
fn next() -> Option<T>;
```

**行为**

消费并返回下一项，当前无项时 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Option<T>`。下一项；耗尽时返回 None。

**错误与边界**

遵循本页“公共约定与错误边界”。
实现包含 panic 分支；调用前应处理空值或失败状态。

**调用形式**

```lepus
obj.next();
```

**源码**：[source/std/core.lep:2883](../../source/std/core.lep#L2883)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-187"></a>

### IterFilterState::sizeHint（188）

**声明**

```lepus
fn sizeHint() -> (int64, Option<int64>);
```

**行为**

返回剩余数量下界及可选上界；未知上界为 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`(int64, Option<int64>)`。返回剩余数量下界及可选上界；未知上界为 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.sizeHint();
```

**源码**：[source/std/core.lep:2899](../../source/std/core.lep#L2899)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-188"></a>

### filter（189）

**声明**

```lepus
fn filter<T>(Iter<T> source, bool fn(T) predicate) -> Iter<T>;
```

**行为**

惰性保留 predicate 为真的项。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `Iter<T> source` | 来源游标、容器或连续存储。 | 无 |
| `predicate` | `bool fn(T) predicate` | 元素筛选条件。 | 无 |

**返回值**

`Iter<T>`。惰性保留 predicate 为真的项。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
filter(source, predicate);
```

**源码**：[source/std/core.lep:2912](../../source/std/core.lep#L2912)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-189"></a>

### IterFilterMapState::next（190）

**声明**

```lepus
fn next() -> Option<U>;
```

**行为**

消费并返回下一项，当前无项时 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Option<U>`。下一项；耗尽时返回 None。

**错误与边界**

遵循本页“公共约定与错误边界”。
实现包含 panic 分支；调用前应处理空值或失败状态。

**调用形式**

```lepus
obj.next();
```

**源码**：[source/std/core.lep:2927](../../source/std/core.lep#L2927)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-190"></a>

### IterFilterMapState::sizeHint（191）

**声明**

```lepus
fn sizeHint() -> (int64, Option<int64>);
```

**行为**

返回剩余数量下界及可选上界；未知上界为 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`(int64, Option<int64>)`。返回剩余数量下界及可选上界；未知上界为 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.sizeHint();
```

**源码**：[source/std/core.lep:2944](../../source/std/core.lep#L2944)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-191"></a>

### filterMap（192）

**声明**

```lepus
fn filterMap<T,U>(Iter<T> source, Option<U> fn(T) callback) -> Iter<U>;
```

**行为**

调用返回 Option 的 mapper，只输出 Value。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `Iter<T> source` | 来源游标、容器或连续存储。 | 无 |
| `callback` | `Option<U> fn(T) callback` | 处理元素或累加状态的函数。 | 无 |

**返回值**

`Iter<U>`。调用返回 Option 的 mapper，只输出 Value。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
filterMap(source, callback);
```

**源码**：[source/std/core.lep:2957](../../source/std/core.lep#L2957)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-192"></a>

### IterMapWhileState::next（193）

**声明**

```lepus
fn next() -> Option<U>;
```

**行为**

消费并返回下一项，当前无项时 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Option<U>`。下一项；耗尽时返回 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.next();
```

**源码**：[source/std/core.lep:2973](../../source/std/core.lep#L2973)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-193"></a>

### IterMapWhileState::sizeHint（194）

**声明**

```lepus
fn sizeHint() -> (int64, Option<int64>);
```

**行为**

返回剩余数量下界及可选上界；未知上界为 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`(int64, Option<int64>)`。返回剩余数量下界及可选上界；未知上界为 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.sizeHint();
```

**源码**：[source/std/core.lep:2992](../../source/std/core.lep#L2992)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-194"></a>

### mapWhile（195）

**声明**

```lepus
fn mapWhile<T,U>(Iter<T> source, Option<U> fn(T) callback) -> Iter<U>;
```

**行为**

转换元素，遇到首个 None 时结束。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `Iter<T> source` | 来源游标、容器或连续存储。 | 无 |
| `callback` | `Option<U> fn(T) callback` | 处理元素或累加状态的函数。 | 无 |

**返回值**

`Iter<U>`。转换元素，遇到首个 None 时结束。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
mapWhile(source, callback);
```

**源码**：[source/std/core.lep:3005](../../source/std/core.lep#L3005)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-195"></a>

### IterTakeWhileState::next（196）

**声明**

```lepus
fn next() -> Option<T>;
```

**行为**

消费并返回下一项，当前无项时 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Option<T>`。下一项；耗尽时返回 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.next();
```

**源码**：[source/std/core.lep:3021](../../source/std/core.lep#L3021)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-196"></a>

### IterTakeWhileState::sizeHint（197）

**声明**

```lepus
fn sizeHint() -> (int64, Option<int64>);
```

**行为**

返回剩余数量下界及可选上界；未知上界为 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`(int64, Option<int64>)`。返回剩余数量下界及可选上界；未知上界为 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.sizeHint();
```

**源码**：[source/std/core.lep:3040](../../source/std/core.lep#L3040)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-197"></a>

### takeWhile（198）

**声明**

```lepus
fn takeWhile<T>(Iter<T> source, bool fn(T) predicate) -> Iter<T>;
```

**行为**

输出谓词为真的前缀，消费使谓词失败的那一项。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `Iter<T> source` | 来源游标、容器或连续存储。 | 无 |
| `predicate` | `bool fn(T) predicate` | 元素筛选条件。 | 无 |

**返回值**

`Iter<T>`。输出谓词为真的前缀，消费使谓词失败的那一项。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
takeWhile(source, predicate);
```

**源码**：[source/std/core.lep:3053](../../source/std/core.lep#L3053)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-198"></a>

### IterSkipWhileState::next（199）

**声明**

```lepus
fn next() -> Option<T>;
```

**行为**

消费并返回下一项，当前无项时 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Option<T>`。下一项；耗尽时返回 None。

**错误与边界**

遵循本页“公共约定与错误边界”。
实现包含 panic 分支；调用前应处理空值或失败状态。

**调用形式**

```lepus
obj.next();
```

**源码**：[source/std/core.lep:3069](../../source/std/core.lep#L3069)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-199"></a>

### IterSkipWhileState::sizeHint（200）

**声明**

```lepus
fn sizeHint() -> (int64, Option<int64>);
```

**行为**

返回剩余数量下界及可选上界；未知上界为 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`(int64, Option<int64>)`。返回剩余数量下界及可选上界；未知上界为 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.sizeHint();
```

**源码**：[source/std/core.lep:3086](../../source/std/core.lep#L3086)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-200"></a>

### skipWhile（201）

**声明**

```lepus
fn skipWhile<T>(Iter<T> source, bool fn(T) predicate) -> Iter<T>;
```

**行为**

在前缀谓词为真期间丢弃，之后输出全部剩余项。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `Iter<T> source` | 来源游标、容器或连续存储。 | 无 |
| `predicate` | `bool fn(T) predicate` | 元素筛选条件。 | 无 |

**返回值**

`Iter<T>`。在前缀谓词为真期间丢弃，之后输出全部剩余项。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
skipWhile(source, predicate);
```

**源码**：[source/std/core.lep:3099](../../source/std/core.lep#L3099)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-201"></a>

### IterTakeState::next（202）

**声明**

```lepus
fn next() -> Option<T>;
```

**行为**

消费并返回下一项，当前无项时 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Option<T>`。下一项；耗尽时返回 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.next();
```

**源码**：[source/std/core.lep:3115](../../source/std/core.lep#L3115)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-202"></a>

### IterTakeState::sizeHint（203）

**声明**

```lepus
fn sizeHint() -> (int64, Option<int64>);
```

**行为**

返回剩余数量下界及可选上界；未知上界为 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`(int64, Option<int64>)`。返回剩余数量下界及可选上界；未知上界为 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.sizeHint();
```

**源码**：[source/std/core.lep:3126](../../source/std/core.lep#L3126)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-203"></a>

### take（204）

**声明**

```lepus
fn take<T>(Iter<T> source, int64 amount) -> Iter<T>;
```

**行为**

最多输出前 count 项。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `Iter<T> source` | 来源游标、容器或连续存储。 | 无 |
| `amount` | `int64 amount` | 元素数量，不能为负数。 | 无 |

**返回值**

`Iter<T>`。最多输出前 count 项。

**错误与边界**

遵循本页“公共约定与错误边界”。
显式前置检查：`amount >= 0, "take 数量不能为负数"`。

**调用形式**

```lepus
take(source, amount);
```

**源码**：[source/std/core.lep:3147](../../source/std/core.lep#L3147)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-204"></a>

### IterSkipState::next（205）

**声明**

```lepus
fn next() -> Option<T>;
```

**行为**

消费并返回下一项，当前无项时 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Option<T>`。下一项；耗尽时返回 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.next();
```

**源码**：[source/std/core.lep:3163](../../source/std/core.lep#L3163)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-205"></a>

### IterSkipState::sizeHint（206）

**声明**

```lepus
fn sizeHint() -> (int64, Option<int64>);
```

**行为**

返回剩余数量下界及可选上界；未知上界为 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`(int64, Option<int64>)`。返回剩余数量下界及可选上界；未知上界为 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.sizeHint();
```

**源码**：[source/std/core.lep:3178](../../source/std/core.lep#L3178)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-206"></a>

### skip（207）

**声明**

```lepus
fn skip<T>(Iter<T> source, int64 amount) -> Iter<T>;
```

**行为**

丢弃前 count 项。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `Iter<T> source` | 来源游标、容器或连续存储。 | 无 |
| `amount` | `int64 amount` | 元素数量，不能为负数。 | 无 |

**返回值**

`Iter<T>`。丢弃前 count 项。

**错误与边界**

遵循本页“公共约定与错误边界”。
显式前置检查：`amount >= 0, "skip 数量不能为负数"`。

**调用形式**

```lepus
skip(source, amount);
```

**源码**：[source/std/core.lep:3203](../../source/std/core.lep#L3203)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-207"></a>

### IterChainState::next（208）

**声明**

```lepus
fn next() -> Option<T>;
```

**行为**

消费并返回下一项，当前无项时 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Option<T>`。下一项；耗尽时返回 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.next();
```

**源码**：[source/std/core.lep:3220](../../source/std/core.lep#L3220)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-208"></a>

### IterChainState::sizeHint（209）

**声明**

```lepus
fn sizeHint() -> (int64, Option<int64>);
```

**行为**

返回剩余数量下界及可选上界；未知上界为 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`(int64, Option<int64>)`。返回剩余数量下界及可选上界；未知上界为 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.sizeHint();
```

**源码**：[source/std/core.lep:3234](../../source/std/core.lep#L3234)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-209"></a>

### chain（210）

**声明**

```lepus
fn chain<T>(Iter<T> left, Iter<T> right) -> Iter<T>;
```

**行为**

先输出第一源，再输出第二源。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `left` | `Iter<T> left` | 左侧来源。 | 无 |
| `right` | `Iter<T> right` | 右侧来源。 | 无 |

**返回值**

`Iter<T>`。先输出第一源，再输出第二源。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
chain(left, right);
```

**源码**：[source/std/core.lep:3246](../../source/std/core.lep#L3246)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-210"></a>

### IterZipState::next（211）

**声明**

```lepus
fn next() -> Option<(T,U)>;
```

**行为**

消费并返回下一项，当前无项时 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Option<(T,U)>`。下一项；耗尽时返回 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.next();
```

**源码**：[source/std/core.lep:3261](../../source/std/core.lep#L3261)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-211"></a>

### IterZipState::sizeHint（212）

**声明**

```lepus
fn sizeHint() -> (int64, Option<int64>);
```

**行为**

返回剩余数量下界及可选上界；未知上界为 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`(int64, Option<int64>)`。返回剩余数量下界及可选上界；未知上界为 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.sizeHint();
```

**源码**：[source/std/core.lep:3276](../../source/std/core.lep#L3276)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-212"></a>

### zip（213）

**声明**

```lepus
fn zip<T,U>(Iter<T> left, Iter<U> right) -> Iter<(T,U)>;
```

**行为**

将两个源配对，较短源结束时终止。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `left` | `Iter<T> left` | 左侧来源。 | 无 |
| `right` | `Iter<U> right` | 右侧来源。 | 无 |

**返回值**

`Iter<(T,U)>`。将两个源配对，较短源结束时终止。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
zip(left, right);
```

**源码**：[source/std/core.lep:3288](../../source/std/core.lep#L3288)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-213"></a>

### IterEnumerateState::next（214）

**声明**

```lepus
fn next() -> Option<(int64,T)>;
```

**行为**

消费并返回下一项，当前无项时 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Option<(int64,T)>`。下一项；耗尽时返回 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.next();
```

**源码**：[source/std/core.lep:3303](../../source/std/core.lep#L3303)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-214"></a>

### IterEnumerateState::sizeHint（215）

**声明**

```lepus
fn sizeHint() -> (int64, Option<int64>);
```

**行为**

返回剩余数量下界及可选上界；未知上界为 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`(int64, Option<int64>)`。返回剩余数量下界及可选上界；未知上界为 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.sizeHint();
```

**源码**：[source/std/core.lep:3316](../../source/std/core.lep#L3316)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-215"></a>

### enumerate（216）

**声明**

```lepus
fn enumerate<T>(Iter<T> source) -> Iter<(int64,T)>;
```

**行为**

给每项附加从 0 开始的序号。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `Iter<T> source` | 来源游标、容器或连续存储。 | 无 |

**返回值**

`Iter<(int64,T)>`。给每项附加从 0 开始的序号。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
enumerate(source);
```

**源码**：[source/std/core.lep:3327](../../source/std/core.lep#L3327)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-216"></a>

### IterStepState::next（217）

**声明**

```lepus
fn next() -> Option<T>;
```

**行为**

消费并返回下一项，当前无项时 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Option<T>`。下一项；耗尽时返回 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.next();
```

**源码**：[source/std/core.lep:3342](../../source/std/core.lep#L3342)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-217"></a>

### IterStepState::sizeHint（218）

**声明**

```lepus
fn sizeHint() -> (int64, Option<int64>);
```

**行为**

返回剩余数量下界及可选上界；未知上界为 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`(int64, Option<int64>)`。返回剩余数量下界及可选上界；未知上界为 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.sizeHint();
```

**源码**：[source/std/core.lep:3353](../../source/std/core.lep#L3353)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-218"></a>

### stepBy（219）

**声明**

```lepus
fn stepBy<T>(Iter<T> source, int64 step) -> Iter<T>;
```

**行为**

按指定步长抽取元素，步长必须为正。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `Iter<T> source` | 来源游标、容器或连续存储。 | 无 |
| `step` | `int64 step` | 步长。 | 无 |

**返回值**

`Iter<T>`。按指定步长抽取元素，步长必须为正。

**错误与边界**

遵循本页“公共约定与错误边界”。
显式前置检查：`step > 0, "stepBy 步长必须大于零"`。

**调用形式**

```lepus
stepBy(source, step);
```

**源码**：[source/std/core.lep:3365](../../source/std/core.lep#L3365)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-219"></a>

### IterFuseState::next（220）

**声明**

```lepus
fn next() -> Option<T>;
```

**行为**

消费并返回下一项，当前无项时 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Option<T>`。下一项；耗尽时返回 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.next();
```

**源码**：[source/std/core.lep:3381](../../source/std/core.lep#L3381)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-220"></a>

### IterFuseState::sizeHint（221）

**声明**

```lepus
fn sizeHint() -> (int64, Option<int64>);
```

**行为**

返回剩余数量下界及可选上界；未知上界为 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`(int64, Option<int64>)`。返回剩余数量下界及可选上界；未知上界为 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.sizeHint();
```

**源码**：[source/std/core.lep:3395](../../source/std/core.lep#L3395)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-221"></a>

### fuse（222）

**声明**

```lepus
fn fuse<T>(Iter<T> source) -> Iter<T>;
```

**行为**

一旦 next 返回 None，后续始终 None。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `Iter<T> source` | 来源游标、容器或连续存储。 | 无 |

**返回值**

`Iter<T>`。一旦 next 返回 None，后续始终 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
fuse(source);
```

**源码**：[source/std/core.lep:3409](../../source/std/core.lep#L3409)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-222"></a>

### IterInspectState::next（223）

**声明**

```lepus
fn next() -> Option<T>;
```

**行为**

消费并返回下一项，当前无项时 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Option<T>`。下一项；耗尽时返回 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.next();
```

**源码**：[source/std/core.lep:3423](../../source/std/core.lep#L3423)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-223"></a>

### IterInspectState::sizeHint（224）

**声明**

```lepus
fn sizeHint() -> (int64, Option<int64>);
```

**行为**

返回剩余数量下界及可选上界；未知上界为 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`(int64, Option<int64>)`。返回剩余数量下界及可选上界；未知上界为 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.sizeHint();
```

**源码**：[source/std/core.lep:3434](../../source/std/core.lep#L3434)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-224"></a>

### inspect（225）

**声明**

```lepus
fn inspect<T>(Iter<T> source, void fn(T) action) -> Iter<T>;
```

**行为**

遍历时先执行观察回调，再输出原项。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `Iter<T> source` | 来源游标、容器或连续存储。 | 无 |
| `action` | `void fn(T) action` | 元素处理函数。 | 无 |

**返回值**

`Iter<T>`。遍历时先执行观察回调，再输出原项。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
inspect(source, action);
```

**源码**：[source/std/core.lep:3446](../../source/std/core.lep#L3446)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-225"></a>

### IterCycleState::next（226）

**声明**

```lepus
fn next() -> Option<T>;
```

**行为**

消费并返回下一项，当前无项时 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Option<T>`。下一项；耗尽时返回 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.next();
```

**源码**：[source/std/core.lep:3462](../../source/std/core.lep#L3462)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-226"></a>

### IterCycleState::sizeHint（227）

**声明**

```lepus
fn sizeHint() -> (int64, Option<int64>);
```

**行为**

返回剩余数量下界及可选上界；未知上界为 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`(int64, Option<int64>)`。返回剩余数量下界及可选上界；未知上界为 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.sizeHint();
```

**源码**：[source/std/core.lep:3481](../../source/std/core.lep#L3481)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-227"></a>

### cycle（228）

**声明**

```lepus
fn cycle<T>(Iter<T> source) -> Iter<T>;
```

**行为**

循环输出源的缓冲副本；空源保持为空。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `Iter<T> source` | 来源游标、容器或连续存储。 | 无 |

**返回值**

`Iter<T>`。循环输出源的缓冲副本；空源保持为空。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
cycle(source);
```

**源码**：[source/std/core.lep:3492](../../source/std/core.lep#L3492)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-228"></a>

### IterScanState::next（229）

**声明**

```lepus
fn next() -> Option<U>;
```

**行为**

消费并返回下一项，当前无项时 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Option<U>`。下一项；耗尽时返回 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.next();
```

**源码**：[source/std/core.lep:3508](../../source/std/core.lep#L3508)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-229"></a>

### IterScanState::sizeHint（230）

**声明**

```lepus
fn sizeHint() -> (int64, Option<int64>);
```

**行为**

返回剩余数量下界及可选上界；未知上界为 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`(int64, Option<int64>)`。返回剩余数量下界及可选上界；未知上界为 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.sizeHint();
```

**源码**：[source/std/core.lep:3519](../../source/std/core.lep#L3519)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-230"></a>

### scan（231）

**声明**

```lepus
fn scan<T,A,U>(Iter<T> source, A initial, Option<U> fn(A &mut, T) callback) -> Iter<U>;
```

**行为**

以可变状态调用回调，产生 Option 输出。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `Iter<T> source` | 来源游标、容器或连续存储。 | 无 |
| `initial` | `A initial` | 初始值或累加状态。 | 无 |
| `callback` | `Option<U> fn(A &mut, T) callback` | 处理元素或累加状态的函数。 | 无 |

**返回值**

`Iter<U>`。以可变状态调用回调，产生 Option 输出。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
scan<T,A,U>(source, initial, callback);
```

**源码**：[source/std/core.lep:3533](../../source/std/core.lep#L3533)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-231"></a>

### collect（232）

**声明**

```lepus
fn collect<T>(Iter<T> source) -> List<T>;
```

**行为**

消费迭代器，收集到独立 List。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `Iter<T> source` | 来源游标、容器或连续存储。 | 无 |

**返回值**

`List<T>`。消费迭代器，收集到独立 List。

**错误与边界**

遵循本页“公共约定与错误边界”。
实现包含 panic 分支；调用前应处理空值或失败状态。

**调用形式**

```lepus
collect(source);
```

**源码**：[source/std/core.lep:3547](../../source/std/core.lep#L3547)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-232"></a>

### fold（233）

**声明**

```lepus
fn fold<T,A>(Iter<T> source, A initial, A fn(A, T) callback) -> A;
```

**行为**

从 initial 开始按顺序累积。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `Iter<T> source` | 来源游标、容器或连续存储。 | 无 |
| `initial` | `A initial` | 初始值或累加状态。 | 无 |
| `callback` | `A fn(A, T) callback` | 处理元素或累加状态的函数。 | 无 |

**返回值**

`A`。从 initial 开始按顺序累积。

**错误与边界**

遵循本页“公共约定与错误边界”。
实现包含 panic 分支；调用前应处理空值或失败状态。

**调用形式**

```lepus
fold(source, initial, callback);
```

**源码**：[source/std/core.lep:3567](../../source/std/core.lep#L3567)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-233"></a>

### tryFold（234）

**声明**

```lepus
fn tryFold<T,A,E>(Iter<T> source, A initial, Result<A,E> fn(A, T) callback) -> Result<A,E>;
```

**行为**

累积到首个 Fail 时短路返回，否则 Ok。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `Iter<T> source` | 来源游标、容器或连续存储。 | 无 |
| `initial` | `A initial` | 初始值或累加状态。 | 无 |
| `callback` | `Result<A,E> fn(A, T) callback` | 处理元素或累加状态的函数。 | 无 |

**返回值**

`Result<A,E>`。累积到首个 Fail 时短路返回，否则 Ok。

**错误与边界**

遵循本页“公共约定与错误边界”。
实现包含 panic 分支；调用前应处理空值或失败状态。

**调用形式**

```lepus
tryFold(source, initial, callback);
```

**源码**：[source/std/core.lep:3587](../../source/std/core.lep#L3587)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-234"></a>

### findMap（235）

**声明**

```lepus
fn findMap<T,U>(Iter<T> source, Option<U> fn(T) callback) -> Option<U>;
```

**行为**

转换并返回首个 Value。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `Iter<T> source` | 来源游标、容器或连续存储。 | 无 |
| `callback` | `Option<U> fn(T) callback` | 处理元素或累加状态的函数。 | 无 |

**返回值**

`Option<U>`。转换并返回首个 Value。

**错误与边界**

遵循本页“公共约定与错误边界”。
实现包含 panic 分支；调用前应处理空值或失败状态。

**调用形式**

```lepus
findMap(source, callback);
```

**源码**：[source/std/core.lep:3610](../../source/std/core.lep#L3610)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-235"></a>

### sameItems（236）

**声明**

```lepus
fn sameItems<T>(Iter<T> left, Iter<T> right) -> bool;
```

**行为**

逐项比较两个源的值及长度是否一致。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `left` | `Iter<T> left` | 左侧来源。 | 无 |
| `right` | `Iter<T> right` | 右侧来源。 | 无 |

**返回值**

`bool`。逐项比较两个源的值及长度是否一致。

**错误与边界**

遵循本页“公共约定与错误边界”。
实现包含 panic 分支；调用前应处理空值或失败状态。

**调用形式**

```lepus
sameItems(left, right);
```

**源码**：[source/std/core.lep:3631](../../source/std/core.lep#L3631)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-236"></a>

### IterBufferState::next（237）

**声明**

```lepus
fn next() -> Option<T>;
```

**行为**

消费并返回下一项，当前无项时 None。

读取下一项。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Option<T>`。下一项，耗尽返回 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.next();
```

**源码**：[source/std/core.lep:3652](../../source/std/core.lep#L3652)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-237"></a>

### IterBufferState::sizeHint（238）

**声明**

```lepus
fn sizeHint() -> (int64,Option<int64>);
```

**行为**

返回剩余数量下界及可选上界；未知上界为 None。

返回剩余数量。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`(int64,Option<int64>)`。相等的下界与上界。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.sizeHint();
```

**源码**：[source/std/core.lep:3658](../../source/std/core.lep#L3658)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-238"></a>

### rev（239）

**声明**

```lepus
fn rev<T>(Iter<T> source) -> Iter<T>;
```

**行为**

产生逆序结果；实现会缓冲输入，不能用于无限源。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `Iter<T> source` | 来源游标、容器或连续存储。 | 无 |

**返回值**

`Iter<T>`。产生逆序结果；实现会缓冲输入，不能用于无限源。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
rev(source);
```

**源码**：[source/std/core.lep:3669](../../source/std/core.lep#L3669)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-239"></a>

### peekingTakeWhile（240）

**声明**

```lepus
fn peekingTakeWhile<T>(Iter<T> source, bool fn(T) predicate) -> (Iter<T>,Iter<T>);
```

**行为**

分离满足谓词的前缀与剩余迭代器，失败项保留在剩余部分。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `Iter<T> source` | 来源游标、容器或连续存储。 | 无 |
| `predicate` | `bool fn(T) predicate` | 元素筛选条件。 | 无 |

**返回值**

`(Iter<T>,Iter<T>)`。分离满足谓词的前缀与剩余迭代器，失败项保留在剩余部分。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
peekingTakeWhile(source, predicate);
```

**源码**：[source/std/core.lep:3688](../../source/std/core.lep#L3688)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-240"></a>

### countIter（241）

**声明**

```lepus
fn countIter<T>(Iter<T> &mut source) -> int64;
```

**行为**

消费并返回项数。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `Iter<T> &mut source` | 来源游标、容器或连续存储。 | 无 |

**返回值**

`int64`。消费并返回项数。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
countIter<T>(source);
```

**源码**：[source/std/core.lep:3707](../../source/std/core.lep#L3707)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-241"></a>

### nth（242）

**声明**

```lepus
fn nth<T>(Iter<T> &mut source, int64 index) -> Option<T>;
```

**行为**

消费到从 0 开始的第 index 项，返回 Option。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `Iter<T> &mut source` | 来源游标、容器或连续存储。 | 无 |
| `index` | `int64 index` | 从零开始的下标。 | 无 |

**返回值**

`Option<T>`。消费到从 0 开始的第 index 项，返回 Option。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
nth<T>(source, index);
```

**源码**：[source/std/core.lep:3718](../../source/std/core.lep#L3718)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-242"></a>

### last（243）

**声明**

```lepus
fn last<T>(Iter<T> &mut source) -> Option<T>;
```

**行为**

消费全部剩余项并返回最后一项。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `Iter<T> &mut source` | 来源游标、容器或连续存储。 | 无 |

**返回值**

`Option<T>`。消费全部剩余项并返回最后一项。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
last<T>(source);
```

**源码**：[source/std/core.lep:3728](../../source/std/core.lep#L3728)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-243"></a>

### all（244）

**声明**

```lepus
fn all<T>(Iter<T> &mut source, bool fn(T) predicate) -> bool;
```

**行为**

消费并判断是否全部满足谓词，空源为 true。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `Iter<T> &mut source` | 来源游标、容器或连续存储。 | 无 |
| `predicate` | `bool fn(T) predicate` | 元素筛选条件。 | 无 |

**返回值**

`bool`。消费并判断是否全部满足谓词，空源为 true。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
all<T>(source, predicate);
```

**源码**：[source/std/core.lep:3739](../../source/std/core.lep#L3739)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-244"></a>

### any（245）

**声明**

```lepus
fn any<T>(Iter<T> &mut source, bool fn(T) predicate) -> bool;
```

**行为**

消费并判断是否存在满足谓词的项，空源为 false。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `Iter<T> &mut source` | 来源游标、容器或连续存储。 | 无 |
| `predicate` | `bool fn(T) predicate` | 元素筛选条件。 | 无 |

**返回值**

`bool`。消费并判断是否存在满足谓词的项，空源为 false。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
any<T>(source, predicate);
```

**源码**：[source/std/core.lep:3750](../../source/std/core.lep#L3750)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-245"></a>

### find（246）

**声明**

```lepus
fn find<T>(Iter<T> &mut source, bool fn(T) predicate) -> Option<T>;
```

**行为**

消费到首个 predicate 为真的项并返回 Option。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `Iter<T> &mut source` | 来源游标、容器或连续存储。 | 无 |
| `predicate` | `bool fn(T) predicate` | 元素筛选条件。 | 无 |

**返回值**

`Option<T>`。消费到首个 predicate 为真的项并返回 Option。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
find<T>(source, predicate);
```

**源码**：[source/std/core.lep:3761](../../source/std/core.lep#L3761)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-246"></a>

### forEach（247）

**声明**

```lepus
fn forEach<T>(Iter<T> &mut source, void fn(T) action);
```

**行为**

逐项调用 action 并消费迭代器。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `Iter<T> &mut source` | 来源游标、容器或连续存储。 | 无 |
| `action` | `void fn(T) action` | 元素处理函数。 | 无 |

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
forEach<T>(source, action);
```

**源码**：[source/std/core.lep:3772](../../source/std/core.lep#L3772)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-247"></a>

### listIntoIter（248）

**声明**

```lepus
fn listIntoIter<T>(List<T> &mut source) -> Iter<T>;
```

**行为**

取得拥有列表值的迭代器。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `List<T> &mut source` | 来源游标、容器或连续存储。 | 无 |

**返回值**

`Iter<T>`。取得拥有列表值的迭代器。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
listIntoIter<T>(source);
```

**源码**：[source/std/core.lep:3782](../../source/std/core.lep#L3782)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-248"></a>

### fromRange（249）

**声明**

```lepus
fn fromRange(std::core::__Range source) -> Iter<int64>;
```

**行为**

将核心整数 range 转为通用 Iter。

将 std::core::range 转为独立有状态游标。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `std::core::__Range source` | 来源游标、容器或连续存储。 | 无 |

**返回值**

`Iter<int64>`。将核心整数 range 转为通用 Iter。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
fromRange(source);
```

**源码**：[source/std/core.lep:3794](../../source/std/core.lep#L3794)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-249"></a>

### IterConstListState::next（250）

**声明**

```lepus
fn next() -> Option<T &const>;
```

**行为**

消费并返回下一项，当前无项时 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Option<T &const>`。下一项；耗尽时返回 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.next();
```

**源码**：[source/std/core.lep:3835](../../source/std/core.lep#L3835)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-250"></a>

### IterConstListState::sizeHint（251）

**声明**

```lepus
fn sizeHint() -> (int64, Option<int64>);
```

**行为**

返回剩余数量下界及可选上界；未知上界为 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`(int64, Option<int64>)`。返回剩余数量下界及可选上界；未知上界为 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.sizeHint();
```

**源码**：[source/std/core.lep:3847](../../source/std/core.lep#L3847)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-251"></a>

### IterMutListState::next（252）

**声明**

```lepus
fn next() -> Option<T &mut>;
```

**行为**

消费并返回下一项，当前无项时 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Option<T &mut>`。下一项；耗尽时返回 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.next();
```

**源码**：[source/std/core.lep:3859](../../source/std/core.lep#L3859)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-252"></a>

### IterMutListState::sizeHint（253）

**声明**

```lepus
fn sizeHint() -> (int64, Option<int64>);
```

**行为**

返回剩余数量下界及可选上界；未知上界为 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`(int64, Option<int64>)`。返回剩余数量下界及可选上界；未知上界为 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.sizeHint();
```

**源码**：[source/std/core.lep:3871](../../source/std/core.lep#L3871)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-253"></a>

### listIter（254）

**声明**

```lepus
fn listIter<T>(List<T> &const source) -> Iter<T &const>;
```

**行为**

取得只读元素引用的迭代器。

借用列表，不复制元素，next 返回只读引用。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `List<T> &const source` | 来源游标、容器或连续存储。 | 无 |

**返回值**

`Iter<T &const>`。取得只读元素引用的迭代器。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
listIter<T>(source);
```

**源码**：[source/std/core.lep:3883](../../source/std/core.lep#L3883)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-254"></a>

### listIterMut（255）

**声明**

```lepus
fn listIterMut<T>(List<T> &mut source) -> Iter<T &mut>;
```

**行为**

取得可写元素引用的迭代器。

借用可写列表，next 返回可写引用。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `List<T> &mut source` | 来源游标、容器或连续存储。 | 无 |

**返回值**

`Iter<T &mut>`。取得可写元素引用的迭代器。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
listIterMut<T>(source);
```

**源码**：[source/std/core.lep:3895](../../source/std/core.lep#L3895)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-255"></a>

### setIntoIter（256）

**声明**

```lepus
fn setIntoIter<T>(Set<T> &mut source) -> Iter<T>;
```

**行为**

取得集合值的迭代器。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `Set<T> &mut source` | 来源游标、容器或连续存储。 | 无 |

**返回值**

`Iter<T>`。取得集合值的迭代器。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
setIntoIter<T>(source);
```

**源码**：[source/std/core.lep:3928](../../source/std/core.lep#L3928)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-256"></a>

### setIter（257）

**声明**

```lepus
fn setIter<T>(Set<T> &const source) -> Iter<T>;
```

**行为**

借用集合构造迭代器：把元素快照进迭代器状态，来源集合保持不变；迭代器本身仍是一次性消费。

借用集合建立迭代器：把元素快照进迭代器状态，来源集合保持不变。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `Set<T> &const source` | 来源集合，只读借用。 | 无 |

**返回值**

`Iter<T>`。独立有状态的元素迭代器；迭代器本身仍是一次性消费。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
setIter<T>(source);
```

**源码**：[source/std/core.lep:3944](../../source/std/core.lep#L3944)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-257"></a>

### mapIntoIter（258）

**声明**

```lepus
fn mapIntoIter<K,V>(Map<K,V> &mut source) -> Iter<Pair<K,V>>;
```

**行为**

取得映射键值对的迭代器。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `Map<K,V> &mut source` | 来源游标、容器或连续存储。 | 无 |

**返回值**

`Iter<Pair<K,V>>`。取得映射键值对的迭代器。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
mapIntoIter<K,V>(source);
```

**源码**：[source/std/core.lep:3959](../../source/std/core.lep#L3959)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-258"></a>

### mapIter（259）

**声明**

```lepus
fn mapIter<K,V>(Map<K,V> &const source) -> Iter<Pair<K,V>>;
```

**行为**

借用映射构造键值对元组迭代器：把键值对快照进迭代器状态，来源映射保持不变；迭代器本身仍是一次性消费。

借用映射建立迭代器：把 Pair<K,V> 键值对快照进迭代器状态，来源映射保持不变。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `Map<K,V> &const source` | 来源映射，只读借用。 | 无 |

**返回值**

`Iter<Pair<K,V>>`。独立有状态的 Pair<K,V> 迭代器；迭代器本身仍是一次性消费。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
mapIter<K,V>(source);
```

**源码**：[source/std/core.lep:3975](../../source/std/core.lep#L3975)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-259"></a>

### IterSpanState::next（260）

**声明**

```lepus
fn next() -> Option<T &const>;
```

**行为**

消费并返回下一项，当前无项时 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Option<T &const>`。下一项；耗尽时返回 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.next();
```

**源码**：[source/std/core.lep:3994](../../source/std/core.lep#L3994)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-260"></a>

### IterSpanState::sizeHint（261）

**声明**

```lepus
fn sizeHint() -> (int64, Option<int64>);
```

**行为**

返回剩余数量下界及可选上界；未知上界为 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`(int64, Option<int64>)`。返回剩余数量下界及可选上界；未知上界为 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.sizeHint();
```

**源码**：[source/std/core.lep:4006](../../source/std/core.lep#L4006)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-261"></a>

### fromSpan（262）

**声明**

```lepus
fn fromSpan<T>(T &const source, int64 length) -> Iter<T &const>;
```

**行为**

从连续存储视图构造迭代器。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `T &const source` | 来源游标、容器或连续存储。 | 无 |
| `length` | `int64 length` | 连续存储的有效元素数量。 | 无 |

**返回值**

`Iter<T &const>`。从连续存储视图构造迭代器。

**错误与边界**

遵循本页“公共约定与错误边界”。
显式前置检查：`length >= 0, "迭代器长度不能为负数"`。

**调用形式**

```lepus
fromSpan<T>(source, length);
```

**源码**：[source/std/core.lep:4018](../../source/std/core.lep#L4018)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-262"></a>

### IterCharsState::next（263）

**声明**

```lepus
fn next() -> Option<char>;
```

**行为**

消费并返回下一项，当前无项时 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Option<char>`。下一项；耗尽时返回 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.next();
```

**源码**：[source/std/core.lep:4034](../../source/std/core.lep#L4034)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-263"></a>

### IterCharsState::sizeHint（264）

**声明**

```lepus
fn sizeHint() -> (int64, Option<int64>);
```

**行为**

返回剩余数量下界及可选上界；未知上界为 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`(int64, Option<int64>)`。返回剩余数量下界及可选上界；未知上界为 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.sizeHint();
```

**源码**：[source/std/core.lep:4046](../../source/std/core.lep#L4046)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-264"></a>

### chars（265）

**声明**

```lepus
fn chars(String source) -> Iter<char>;
```

**行为**

按字符串字节构造 char 迭代器，非 Unicode 字素切分。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `String source` | 来源游标、容器或连续存储。 | 无 |

**返回值**

`Iter<char>`。按字符串字节构造 char 迭代器，非 Unicode 字素切分。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
chars(source);
```

**源码**：[source/std/core.lep:4057](../../source/std/core.lep#L4057)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-265"></a>

### IterRepeatState::next（266）

**声明**

```lepus
fn next() -> Option<T>;
```

**行为**

消费并返回下一项，当前无项时 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Option<T>`。下一项；耗尽时返回 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.next();
```

**源码**：[source/std/core.lep:4070](../../source/std/core.lep#L4070)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-266"></a>

### IterRepeatState::sizeHint（267）

**声明**

```lepus
fn sizeHint() -> (int64, Option<int64>);
```

**行为**

返回剩余数量下界及可选上界；未知上界为 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`(int64, Option<int64>)`。返回剩余数量下界及可选上界；未知上界为 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.sizeHint();
```

**源码**：[source/std/core.lep:4077](../../source/std/core.lep#L4077)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-267"></a>

### repeat（268）

**声明**

```lepus
fn repeat<T>(T value) -> Iter<T>;
```

**行为**

构造无限重复 value 的源，通常搭配 take。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 元素值。 | 无 |

**返回值**

`Iter<T>`。构造无限重复 value 的源，通常搭配 take。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
repeat(value);
```

**源码**：[source/std/core.lep:4087](../../source/std/core.lep#L4087)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-268"></a>

### groupBy（269）

**声明**

```lepus
fn groupBy<T,K>(Iter<T> source, K fn(T) key_of) -> Map<K,List<T>>;
```

**行为**

按键分组，保留每组中元素的来源顺序。消费有限游标。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `Iter<T> source` | 输入游标、存储或事件来源值 | 无 |
| `key_of` | `K fn(T) key_of` | 从元素提取分组键的回调 | 无 |

**返回值**

`Map<K,List<T>>`。按键分组，保留每组中元素的来源顺序。消费有限游标。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
groupBy(source, key_of);
```

**源码**：[source/std/core.lep:4103](../../source/std/core.lep#L4103)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-269"></a>

### chunk（270）

**声明**

```lepus
fn chunk<T>(Iter<T> source, int64 length) -> Iter<List<T>>;
```

**行为**

按正长度惰性分块，保留最后的非空短块。长度小于一时触发断言。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `source` | `Iter<T> source` | 输入游标、存储或事件来源值 | 无 |
| `length` | `int64 length` | 目标有效元素数，必须非负。 | 无 |

**返回值**

`Iter<List<T>>`。按正长度惰性分块，保留最后的非空短块。长度小于一时触发断言。

**错误与边界**

遵循本页“公共约定与错误边界”。
显式前置检查：`length > 0, "chunk length must be positive"`。

**调用形式**

```lepus
chunk(source, length);
```

**源码**：[source/std/core.lep:4172](../../source/std/core.lep#L4172)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-270"></a>

### Arc::create（271）

**声明**

```lepus
static fn create(T value) -> Arc<T>;
```

**行为**

创建Arc，返回可供后续操作的值。

把值捕获为共享快照，返回持有新快照的强引用。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`Arc<T>`。创建Arc，返回可供后续操作的值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
Arc<T>::create(value);
```

**源码**：[source/std/core.lep:4230](../../source/std/core.lep#L4230)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-271"></a>

### Arc::isEmpty（272）

**声明**

```lepus
fn isEmpty() -> bool;
```

**行为**

判断 Any 是否为空盒子，不公开内部执行期标签。

查询句柄是否为空。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。判断 Any 是否为空盒子，不公开内部执行期标签。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.isEmpty();
```

**源码**：[source/std/core.lep:4235](../../source/std/core.lep#L4235)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-272"></a>

### Arc::clone（273）

**声明**

```lepus
fn clone() -> Arc<T>;
```

**行为**

增加一份强引用；普通赋值也采用相同的所有权语义。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Arc<T>`。增加一份强引用；普通赋值也采用相同的所有权语义。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.clone();
```

**源码**：[source/std/core.lep:4238](../../source/std/core.lep#L4238)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-273"></a>

### Arc::get（274）

**声明**

```lepus
fn get() -> T;
```

**行为**

读取共享槽当前值的副本。

在当前线程恢复独立的值副本；空句柄触发运行时错误。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`T`。读取共享槽当前值的副本。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.get();
```

**源码**：[source/std/core.lep:4241](../../source/std/core.lep#L4241)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-274"></a>

### Arc::downgrade（275）

**声明**

```lepus
fn downgrade() -> Weak<T>;
```

**行为**

创建可跨线程传递的弱引用。空强引用产生空弱引用。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Weak<T>`。创建可跨线程传递的弱引用。空强引用产生空弱引用。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.downgrade();
```

**源码**：[source/std/core.lep:4244](../../source/std/core.lep#L4244)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-275"></a>

### Arc::close（276）

**声明**

```lepus
fn close();
```

**行为**

关闭底层资源；文档节点会使同文档所有视图失效。

释放当前强引用；最后一份强引用释放载荷。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.close();
```

**源码**：[source/std/core.lep:4251](../../source/std/core.lep#L4251)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-276"></a>

### Weak::isExpired（277）

**声明**

```lepus
fn isExpired() -> bool;
```

**行为**

检查当前时刻是否已经失效；空句柄也视为失效。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。检查当前时刻是否已经失效；空句柄也视为失效。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.isExpired();
```

**源码**：[source/std/core.lep:4260](../../source/std/core.lep#L4260)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-277"></a>

### Weak::upgrade（278）

**声明**

```lepus
fn upgrade() -> Arc<T>;
```

**行为**

原子地尝试取得强引用，失效时返回空 Arc。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Arc<T>`。原子地尝试取得强引用，失效时返回空 Arc。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.upgrade();
```

**源码**：[source/std/core.lep:4263](../../source/std/core.lep#L4263)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-278"></a>

### Weak::close（279）

**声明**

```lepus
fn close();
```

**行为**

关闭底层资源；文档节点会使同文档所有视图失效。

释放当前弱引用。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.close();
```

**源码**：[source/std/core.lep:4270](../../source/std/core.lep#L4270)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-279"></a>

### Atomic::create（280）

**声明**

```lepus
static fn create(T value) -> Atomic<T>;
```

**行为**

创建Atomic，返回可供后续操作的值。

以给定初始值创建原子槽。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`Atomic<T>`。创建Atomic，返回可供后续操作的值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
Atomic<T>::create(value);
```

**源码**：[source/std/core.lep:4280](../../source/std/core.lep#L4280)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-280"></a>

### Atomic::load（281）

**声明**

```lepus
fn load() -> T;
```

**行为**

读取当前值。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`T`。读取当前值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.load();
```

**源码**：[source/std/core.lep:4285](../../source/std/core.lep#L4285)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-281"></a>

### Atomic::store（282）

**声明**

```lepus
fn store(T value);
```

**行为**

写入新值。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.store(value);
```

**源码**：[source/std/core.lep:4288](../../source/std/core.lep#L4288)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-282"></a>

### Atomic::swap（283）

**声明**

```lepus
fn swap(T value) -> T;
```

**行为**

原子替换共享槽并返回旧值。

写入新值并返回旧值。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`T`。原子替换共享槽并返回旧值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.swap(value);
```

**源码**：[source/std/core.lep:4291](../../source/std/core.lep#L4291)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-283"></a>

### Atomic::fetchAdd（284）

**声明**

```lepus
fn fetchAdd(int64 delta) -> int64;
```

**行为**

整数槽原子加并返回旧值；非 int64 槽由运行时拒绝。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `delta` | `int64 delta` | 原子累加的 int64 增量 | 无 |

**返回值**

`int64`。整数槽原子加并返回旧值；非 int64 槽由运行时拒绝。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.fetchAdd(delta);
```

**源码**：[source/std/core.lep:4294](../../source/std/core.lep#L4294)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-284"></a>

### Atomic::compareExchange（285）

**声明**

```lepus
fn compareExchange(int64 expected, int64 desired) -> bool;
```

**行为**

整数槽比较并交换；成功返回 true。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `expected` | `int64 expected` | 比较交换期望的当前值 | 无 |
| `desired` | `int64 desired` | 比较交换相等时写入的新值 | 无 |

**返回值**

`bool`。整数槽比较并交换；成功返回 true。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.compareExchange(expected, desired);
```

**源码**：[source/std/core.lep:4297](../../source/std/core.lep#L4297)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-285"></a>

### Atomic::id（286）

**声明**

```lepus
fn id() -> int64;
```

**行为**

共享槽标识。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`int64`。共享槽标识。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.id();
```

**源码**：[source/std/core.lep:4302](../../source/std/core.lep#L4302)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-286"></a>

### ReadGuard::get（287）

**声明**

```lepus
fn get() -> T;
```

**行为**

读取共享槽当前值的副本。

读取当前受保护值的副本。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`T`。读取共享槽当前值的副本。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.get();
```

**源码**：[source/std/core.lep:4313](../../source/std/core.lep#L4313)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-287"></a>

### ReadGuard::drop（288）

**声明**

```lepus
fn drop();
```

**行为**

释放对象拥有的资源，调用后遵守本模块失效规则。

释放读锁。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.drop();
```

**源码**：[source/std/core.lep:4316](../../source/std/core.lep#L4316)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-288"></a>

### WriteGuard::get（289）

**声明**

```lepus
fn get() -> T;
```

**行为**

读取共享槽当前值的副本。

读取当前受保护值的副本。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`T`。读取共享槽当前值的副本。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.get();
```

**源码**：[source/std/core.lep:4332](../../source/std/core.lep#L4332)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-289"></a>

### WriteGuard::set（290）

**声明**

```lepus
fn set(T value);
```

**行为**

将指定位置或共享槽替换为 value。

写回受保护值。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.set(value);
```

**源码**：[source/std/core.lep:4335](../../source/std/core.lep#L4335)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-290"></a>

### WriteGuard::drop（291）

**声明**

```lepus
fn drop();
```

**行为**

释放对象拥有的资源，调用后遵守本模块失效规则。

释放写锁。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.drop();
```

**源码**：[source/std/core.lep:4338](../../source/std/core.lep#L4338)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-291"></a>

### RwLock::create（292）

**声明**

```lepus
static fn create(T value) -> RwLock<T>;
```

**行为**

创建RwLock，返回可供后续操作的值。

创建读写锁保护的共享值。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`RwLock<T>`。创建RwLock，返回可供后续操作的值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
RwLock<T>::create(value);
```

**源码**：[source/std/core.lep:4353](../../source/std/core.lep#L4353)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-292"></a>

### RwLock::read（293）

**声明**

```lepus
fn read() -> ReadGuard<T>;
```

**行为**

取得读守卫。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`ReadGuard<T>`。取得读守卫。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.read();
```

**源码**：[source/std/core.lep:4359](../../source/std/core.lep#L4359)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-293"></a>

### RwLock::write（294）

**声明**

```lepus
fn write() -> WriteGuard<T>;
```

**行为**

取得写守卫。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`WriteGuard<T>`。取得写守卫。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.write();
```

**源码**：[source/std/core.lep:4369](../../source/std/core.lep#L4369)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-294"></a>

### RwLock::withRead（295）

**声明**

```lepus
fn withRead<R>(R fn(T &const) action) -> R;
```

**行为**

在读锁下执行闭包，返回闭包结果。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `action` | `R fn(T &const) action` | 逐项执行的回调 | 无 |

**返回值**

`R`。在读锁下执行闭包，返回闭包结果。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.withRead<R>(action);
```

**源码**：[source/std/core.lep:4379](../../source/std/core.lep#L4379)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-295"></a>

### RwLock::withWrite（296）

**声明**

```lepus
fn withWrite<R>(R fn(T &mut) action) -> R;
```

**行为**

在写锁下执行闭包，并把闭包结束后的值写回共享槽。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `action` | `R fn(T &mut) action` | 逐项执行的回调 | 无 |

**返回值**

`R`。在写锁下执行闭包，并把闭包结束后的值写回共享槽。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.withWrite<R>(action);
```

**源码**：[source/std/core.lep:4386](../../source/std/core.lep#L4386)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-296"></a>

### Mutex::create（297）

**声明**

```lepus
static fn create(T value) -> Mutex<T>;
```

**行为**

创建Mutex，返回可供后续操作的值。

创建互斥锁保护的共享值。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`Mutex<T>`。创建Mutex，返回可供后续操作的值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
Mutex<T>::create(value);
```

**源码**：[source/std/core.lep:4401](../../source/std/core.lep#L4401)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-297"></a>

### Mutex::lock（298）

**声明**

```lepus
fn lock() -> WriteGuard<T>;
```

**行为**

取得独占守卫。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`WriteGuard<T>`。取得独占守卫。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.lock();
```

**源码**：[source/std/core.lep:4406](../../source/std/core.lep#L4406)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-298"></a>

### Mutex::withLock（299）

**声明**

```lepus
fn withLock<R>(R fn(T &mut) action) -> R;
```

**行为**

在独占锁下执行闭包，并把闭包结束后的值写回共享槽。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `action` | `R fn(T &mut) action` | 逐项执行的回调 | 无 |

**返回值**

`R`。在独占锁下执行闭包，并把闭包结束后的值写回共享槽。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.withLock<R>(action);
```

**源码**：[source/std/core.lep:4409](../../source/std/core.lep#L4409)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-299"></a>

### Receive::isReady（300）

**声明**

```lepus
fn isReady() -> bool;
```

**行为**

本次接收是否成功。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。本次接收是否成功。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.isReady();
```

**源码**：[source/std/core.lep:4424](../../source/std/core.lep#L4424)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-300"></a>

### Sender::send（301）

**声明**

```lepus
fn send(T value) -> int64;
```

**行为**

阻塞发送，成功返回 READY。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`int64`。阻塞发送，成功返回 READY。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.send(value);
```

**源码**：[source/std/core.lep:4433](../../source/std/core.lep#L4433)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-301"></a>

### Sender::trySend（302）

**声明**

```lepus
fn trySend(T value) -> int64;
```

**行为**

尝试发送，不等待。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`int64`。尝试发送，不等待。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.trySend(value);
```

**源码**：[source/std/core.lep:4436](../../source/std/core.lep#L4436)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-302"></a>

### Sender::sendFor（303）

**声明**

```lepus
fn sendFor(T value, int64 millis) -> int64;
```

**行为**

带超时发送，负一表示无限等待。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |
| `millis` | `int64 millis` | 等待毫秒数；-1 无限、0 非阻塞，waitFor 和 sleepFor 不接受负数 | 无 |

**返回值**

`int64`。带超时发送，负一表示无限等待。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.sendFor(value, millis);
```

**源码**：[source/std/core.lep:4439](../../source/std/core.lep#L4439)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-303"></a>

### Sender::close（304）

**声明**

```lepus
fn close();
```

**行为**

关闭底层资源；文档节点会使同文档所有视图失效。

关闭通道，后续接收先排空再返回 CLOSED。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.close();
```

**源码**：[source/std/core.lep:4442](../../source/std/core.lep#L4442)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-304"></a>

### Receiver::receiveFor（305）

**声明**

```lepus
fn receiveFor(int64 millis) -> Receive<T>;
```

**行为**

带超时接收，负一表示无限等待。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `millis` | `int64 millis` | 等待毫秒数；-1 无限、0 非阻塞，waitFor 和 sleepFor 不接受负数 | 无 |

**返回值**

`Receive<T>`。带超时接收，负一表示无限等待。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.receiveFor(millis);
```

**源码**：[source/std/core.lep:4451](../../source/std/core.lep#L4451)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-305"></a>

### Receiver::receive（306）

**声明**

```lepus
fn receive() -> Receive<T>;
```

**行为**

阻塞接收。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Receive<T>`。阻塞接收。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.receive();
```

**源码**：[source/std/core.lep:4460](../../source/std/core.lep#L4460)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-306"></a>

### Receiver::tryReceive（307）

**声明**

```lepus
fn tryReceive() -> Receive<T>;
```

**行为**

尝试接收，不等待。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Receive<T>`。尝试接收，不等待。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.tryReceive();
```

**源码**：[source/std/core.lep:4463](../../source/std/core.lep#L4463)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-307"></a>

### Receiver::close（308）

**声明**

```lepus
fn close();
```

**行为**

关闭底层资源；文档节点会使同文档所有视图失效。

关闭通道。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.close();
```

**源码**：[source/std/core.lep:4466](../../source/std/core.lep#L4466)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-308"></a>

### channel（309）

**声明**

```lepus
fn channel<T>(int64 capacity) -> (Sender<T>, Receiver<T>);
```

**行为**

创建有界多生产者多消费者通道，容量必须为正。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `capacity` | `int64 capacity` | 原始存储的元素容量，必须非负。 | 无 |

**返回值**

`(Sender<T>, Receiver<T>)`。创建有界多生产者多消费者通道，容量必须为正。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
channel<T>(capacity);
```

**源码**：[source/std/core.lep:4470](../../source/std/core.lep#L4470)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-309"></a>

### Task::join（310）

**声明**

```lepus
fn join() -> T;
```

**行为**

用 separator 连接 parts。

等待任务结束并返回结果；重复等待由运行时拒绝。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`T`。用 separator 连接 parts。

**错误与边界**

遵循本页“公共约定与错误边界”。
显式前置检查：`status == READY, "任务没有产生结果"`。

**调用形式**

```lepus
obj.join();
```

**源码**：[source/std/core.lep:4508](../../source/std/core.lep#L4508)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-310"></a>

### Task::cancel（311）

**声明**

```lepus
fn cancel();
```

**行为**

请求任务协作停止。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.cancel();
```

**源码**：[source/std/core.lep:4516](../../source/std/core.lep#L4516)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-311"></a>

### Task::isFinished（312）

**声明**

```lepus
fn isFinished() -> bool;
```

**行为**

查询任务是否已经结束。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。查询任务是否已经结束。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.isFinished();
```

**源码**：[source/std/core.lep:4519](../../source/std/core.lep#L4519)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-312"></a>

### Task::detach（313）

**声明**

```lepus
fn detach();
```

**行为**

放弃等待结果；线程资源在进程结束时统一回收。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.detach();
```

**源码**：[source/std/core.lep:4522](../../source/std/core.lep#L4522)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-313"></a>

### spawn（314）

**声明**

```lepus
fn spawn<T>(T fn() work) -> Task<T>;
```

**行为**

启动一个无参静态任务，返回可等待的结果句柄。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `work` | `T fn() work` | 无参任务入口函数 | 无 |

**返回值**

`Task<T>`。启动一个无参静态任务，返回可等待的结果句柄。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
spawn(work);
```

**源码**：[source/std/core.lep:4526](../../source/std/core.lep#L4526)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-314"></a>

### stopRequested（315）

**声明**

```lepus
fn stopRequested() -> bool;
```

**行为**

当前任务是否收到停止请求。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。当前任务是否收到停止请求。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
stopRequested();
```

**源码**：[source/std/core.lep:4537](../../source/std/core.lep#L4537)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-315"></a>

### sleepFor（316）

**声明**

```lepus
fn sleepFor(int64 millis) -> int64;
```

**行为**

可取消睡眠，负毫秒报错；成功返回 READY。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `millis` | `int64 millis` | 等待毫秒数；-1 无限、0 非阻塞，waitFor 和 sleepFor 不接受负数 | 无 |

**返回值**

`int64`。可取消睡眠，负毫秒报错；成功返回 READY。

**错误与边界**

遵循本页“公共约定与错误边界”。
显式前置检查：`millis >= 0, "睡眠毫秒数不能为负数"`。

**调用形式**

```lepus
sleepFor(millis);
```

**源码**：[source/std/core.lep:4540](../../source/std/core.lep#L4540)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-316"></a>

### spawnWith（317）

**声明**

```lepus
fn spawnWith<T,A>(A argument, T fn(A) work) -> Task<T>;
```

**行为**

启动一个带初始参数的静态任务，返回可等待的结果句柄。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `argument` | `A argument` | 原始命令行参数。 | 无 |
| `work` | `T fn(A) work` | 无参任务入口函数 | 无 |

**返回值**

`Task<T>`。启动一个带初始参数的静态任务，返回可等待的结果句柄。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
spawnWith(argument, work);
```

**源码**：[source/std/core.lep:4559](../../source/std/core.lep#L4559)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-317"></a>

### range（318）

**声明**

```lepus
fn range(int64 start, int64 stop) -> __Range;
```

**行为**

创建半开整数区间；正步长小于 stop，负步长大于 stop，步长不能为零。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `start` | `int64 start` | 起始值 | 无 |
| `stop` | `int64 stop` | 不包含的终止值 | 无 |

**返回值**

`__Range`。创建半开整数区间；正步长小于 stop，负步长大于 stop，步长不能为零。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
range(start, stop);
```

**源码**：[source/lepus_generic.cpp:2891](../../source/lepus_generic.cpp#L2891)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-318"></a>

### range（319）

**声明**

```lepus
fn range(int64 start, int64 stop, int64 step) -> __Range;
```

**行为**

创建半开整数区间；正步长小于 stop，负步长大于 stop，步长不能为零。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `start` | `int64 start` | 起始值 | 无 |
| `stop` | `int64 stop` | 不包含的终止值 | 无 |
| `step` | `int64 step` | 步长或时间增量 | 无 |

**返回值**

`__Range`。创建半开整数区间；正步长小于 stop，负步长大于 stop，步长不能为零。

**错误与边界**

遵循本页“公共约定与错误边界”。
显式前置检查：`step != 0, "range 的步长不能为 0"`。

**调用形式**

```lepus
range(start, stop, step);
```

**源码**：[source/lepus_generic.cpp:2899](../../source/lepus_generic.cpp#L2899)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-319"></a>

### rangeEq（320）

**声明**

```lepus
fn rangeEq(int64 start, int64 stop) -> __Interval_int64;
```

**行为**

构造包含起点和终点的值区间；整数和 char 直接计算，其他类型通过 NextValue<T> 迭代。match 区间模式仅支持整数和 char。

构造包含起点和终点的整数区间。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `start` | `int64 start` | 区间起点。 | 无 |
| `stop` | `int64 stop` | 包含在区间内的终点。 | 无 |

**返回值**

`__Interval_int64`。保存独立游标的闭区间值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
rangeEq(start, stop);
```

**源码**：[source/lepus_generic.cpp:2914](../../source/lepus_generic.cpp#L2914)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-320"></a>

### Drop::drop（321）

**声明**

```lepus
fn drop();
```

**行为**

释放对象拥有的资源，调用后遵守本模块失效规则。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.drop();
```

**源码**：[source/lepus_generic.cpp:3120](../../source/lepus_generic.cpp#L3120)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-321"></a>

### Closeable::close（322）

**声明**

```lepus
fn close();
```

**行为**

关闭底层资源；文档节点会使同文档所有视图失效。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.close();
```

**源码**：[source/lepus_generic.cpp:3128](../../source/lepus_generic.cpp#L3128)。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-322"></a>

### print（323）

**声明**

```lepus
fn print(String format, Any args...) -> int64;
```

**行为**

输出格式化文本，返回过程状态；占位符和变长实参由编译器检查。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `format` | `String format` | 格式模板，使用 {} 占位符 | 无 |
| `args` | `Any args...` | 实参列表 | 无 |

**返回值**

`int64`。输出格式化文本，返回过程状态；占位符和变长实参由编译器检查。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
print(format, args);
```

**源码**：[source/semantics/boxing.cpp:1367](../../source/semantics/boxing.cpp#L1367)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-323"></a>

### println（324）

**声明**

```lepus
fn println(String format, Any args...) -> int64;
```

**行为**

输出格式化文本并换行。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `format` | `String format` | 格式模板，使用 {} 占位符 | 无 |
| `args` | `Any args...` | 实参列表 | 无 |

**返回值**

`int64`。输出格式化文本并换行。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
println(format, args);
```

**源码**：[source/semantics/boxing.cpp:1367](../../source/semantics/boxing.cpp#L1367)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-324"></a>

### eprint（325）

**声明**

```lepus
fn eprint(String format, Any args...) -> int64;
```

**行为**

格式化写入标准错误流，不追加换行。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `format` | `String format` | 格式模板，使用 {} 占位符 | 无 |
| `args` | `Any args...` | 实参列表 | 无 |

**返回值**

`int64`。格式化写入标准错误流，不追加换行。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
eprint(format, args);
```

**源码**：[source/semantics/formatted_output.cpp:15](../../source/semantics/formatted_output.cpp#L15)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-325"></a>

### eprintln（326）

**声明**

```lepus
fn eprintln(String format, Any args...) -> int64;
```

**行为**

格式化写入标准错误流并追加换行。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `format` | `String format` | 格式模板，使用 {} 占位符 | 无 |
| `args` | `Any args...` | 实参列表 | 无 |

**返回值**

`int64`。格式化写入标准错误流并追加换行。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
eprintln(format, args);
```

**源码**：[source/semantics/formatted_output.cpp:15](../../source/semantics/formatted_output.cpp#L15)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-326"></a>

### format（327）

**声明**

```lepus
fn format(String format, Any args...) -> String;
```

**行为**

返回格式化的新字符串。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `format` | `String format` | 格式模板，使用 {} 占位符 | 无 |
| `args` | `Any args...` | 实参列表 | 无 |

**返回值**

`String`。返回格式化的新字符串。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
format(format, args);
```

**源码**：[source/semantics/boxing.cpp:1371](../../source/semantics/boxing.cpp#L1371)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-327"></a>

### putChar（328）

**声明**

```lepus
fn putChar(char value) -> int64;
```

**行为**

输出一个字符。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `char value` | 输入值或写入的新值 | 无 |

**返回值**

`int64`。输出一个字符。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
putChar(value);
```

**源码**：[source/semantics/boxing.cpp:1417](../../source/semantics/boxing.cpp#L1417)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-328"></a>

### pause（329）

**声明**

```lepus
fn pause() -> int64;
```

**行为**

调试暂停，提示写入标准错误；非交互输入立即返回。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`int64`。调试暂停，提示写入标准错误；非交互输入立即返回。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
pause();
```

**源码**：[source/semantics/boxing.cpp:1378](../../source/semantics/boxing.cpp#L1378)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-329"></a>

### inputLine（330）

**声明**

```lepus
fn inputLine() -> String;
```

**行为**

读取下一项原文，输入项按空白分隔，不是整行。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`String`。读取下一项原文，输入项按空白分隔，不是整行。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
inputLine();
```

**源码**：[source/semantics/boxing.cpp:1427](../../source/semantics/boxing.cpp#L1427)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-330"></a>

### inputInt（331）

**声明**

```lepus
fn inputInt() -> int64;
```

**行为**

读取下一项有符号整数。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`int64`。读取下一项有符号整数。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
inputInt();
```

**源码**：[source/semantics/boxing.cpp:1427](../../source/semantics/boxing.cpp#L1427)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-331"></a>

### inputUInt（332）

**声明**

```lepus
fn inputUInt() -> uint64;
```

**行为**

读取下一项无符号整数。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`uint64`。读取下一项无符号整数。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
inputUInt();
```

**源码**：[source/semantics/boxing.cpp:1427](../../source/semantics/boxing.cpp#L1427)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-332"></a>

### inputFloat（333）

**声明**

```lepus
fn inputFloat() -> float64;
```

**行为**

读取下一项浮点数。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`float64`。读取下一项浮点数。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
inputFloat();
```

**源码**：[source/semantics/boxing.cpp:1427](../../source/semantics/boxing.cpp#L1427)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-333"></a>

### inputBool（334）

**声明**

```lepus
fn inputBool() -> bool;
```

**行为**

读取下一项布尔值。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。读取下一项布尔值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
inputBool();
```

**源码**：[source/semantics/boxing.cpp:1427](../../source/semantics/boxing.cpp#L1427)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-334"></a>

### inputChar（335）

**声明**

```lepus
fn inputChar() -> char;
```

**行为**

读取下一项字符。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`char`。读取下一项字符。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
inputChar();
```

**源码**：[source/semantics/boxing.cpp:1427](../../source/semantics/boxing.cpp#L1427)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-335"></a>

### panic（336）

**声明**

```lepus
fn panic(String message) -> int64;
```

**行为**

终止当前执行并报告 message。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `message` | `String message` | 诊断文本或消息载荷 | 无 |

**返回值**

`int64`。终止当前执行并报告 message。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
panic(message);
```

**源码**：[source/semantics/boxing.cpp:1446](../../source/semantics/boxing.cpp#L1446)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-336"></a>

### len（337）

**声明**

```lepus
fn len(Any value) -> int64;
```

**行为**

返回当前元素数量。

返回字符串字节长度、数组元素数量或容器长度。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `Any value` | 输入值或写入的新值 | 无 |

**返回值**

`int64`。返回当前元素数量。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
len(value);
```

**源码**：[source/semantics/boxing.cpp:797](../../source/semantics/boxing.cpp#L797)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-337"></a>

### toReference（338）

**声明**

```lepus
fn toReference<T>(Option<T &mut> value) -> T &mut;
```

**行为**

将可选可写引用转换成可写引用；None 无法转为有效引用。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `Option<T &mut> value` | 输入值或写入的新值 | 无 |

**返回值**

`T &mut`。将可选可写引用转换成可写引用；None 无法转为有效引用。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
toReference<T>(value);
```

**源码**：[source/lepus_generic.cpp:2826](../../source/lepus_generic.cpp#L2826)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-338"></a>

### toOptional（339）

**声明**

```lepus
fn toOptional<T>(T &mut value) -> Option<T &mut>;
```

**行为**

将可写引用封装成可选引用，不复制指向的对象。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T &mut value` | 输入值或写入的新值 | 无 |

**返回值**

`Option<T &mut>`。将可写引用封装成可选引用，不复制指向的对象。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
toOptional<T>(value);
```

**源码**：[source/lepus_generic.cpp:2832](../../source/lepus_generic.cpp#L2832)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-339"></a>

### memcpy（340）

**声明**

```lepus
fn memcpy(char &mut destination, char &const source, int64 bytes) -> int64;
```

**行为**

按字节复制内存；调用者保证源与目标存储范围有效。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `destination` | `char &mut destination` | 可写目标存储首地址 | 无 |
| `source` | `char &const source` | 输入游标、存储或事件来源值 | 无 |
| `bytes` | `int64 bytes` | 输入或输出字节存储 | 无 |

**返回值**

`int64`。按字节复制内存；调用者保证源与目标存储范围有效。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
memcpy(destination, source, bytes);
```

**源码**：[source/semantics/boxing.cpp:1463](../../source/semantics/boxing.cpp#L1463)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-340"></a>

### memset（341）

**声明**

```lepus
fn memset(char &mut destination, int64 value, int64 bytes) -> int64;
```

**行为**

按字节填充存储；调用者保证目标范围有效。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `destination` | `char &mut destination` | 可写目标存储首地址 | 无 |
| `value` | `int64 value` | 输入值或写入的新值 | 无 |
| `bytes` | `int64 bytes` | 输入或输出字节存储 | 无 |

**返回值**

`int64`。按字节填充存储；调用者保证目标范围有效。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
memset(destination, value, bytes);
```

**源码**：[source/semantics/boxing.cpp:1463](../../source/semantics/boxing.cpp#L1463)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-341"></a>

### List::copy（342）

**声明**

```lepus
List<T> copy();
```

**行为**

返回独立的值副本。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`List<T>`。返回独立的值副本。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.copy();
```

**源码**：[source/semantics/aggregate_ownership.cpp:257](../../source/semantics/aggregate_ownership.cpp#L257)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-342"></a>

### List::push（343）

**声明**

```lepus
fn push(T value) -> int64;
```

**行为**

将 value 追加到列表尾部。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`int64`。成功时返回 0；错误通过运行时诊断报告，该返回值不是成功标志。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.push(value);
```

**源码**：[source/semantics/aggregate_ownership.cpp:258](../../source/semantics/aggregate_ownership.cpp#L258)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-343"></a>

### List::insert（344）

**声明**

```lepus
fn insert(int64 index, T value) -> int64;
```

**行为**

在 index 之前插入 value。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `index` | `int64 index` | 从 0 开始的位置 | 无 |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`int64`。成功时返回 0；错误通过运行时诊断报告，该返回值不是成功标志。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.insert(index, value);
```

**源码**：[source/semantics/aggregate_ownership.cpp:259](../../source/semantics/aggregate_ownership.cpp#L259)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-344"></a>

### List::at（345）

**声明**

```lepus
fn at(int64 index) -> T;
```

**行为**

读取从 0 开始的指定位置。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `index` | `int64 index` | 从 0 开始的位置 | 无 |

**返回值**

`T`。读取从 0 开始的指定位置。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.at(index);
```

**源码**：[source/semantics/aggregate_ownership.cpp:260](../../source/semantics/aggregate_ownership.cpp#L260)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-345"></a>

### List::pop（346）

**声明**

```lepus
fn pop() -> T;
```

**行为**

移除列表尾元素并返回值，空列表时报错。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`T`。移除列表尾元素并返回值，空列表时报错。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.pop();
```

**源码**：[source/semantics/aggregate_ownership.cpp:261](../../source/semantics/aggregate_ownership.cpp#L261)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-346"></a>

### List::remove（347）

**声明**

```lepus
fn remove(int64 index) -> int64;
```

**行为**

删除指定位置或键的元素。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `index` | `int64 index` | 从 0 开始的位置 | 无 |

**返回值**

`int64`。成功时返回 0；错误通过运行时诊断报告，该返回值不是成功标志。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.remove(index);
```

**源码**：[source/semantics/aggregate_ownership.cpp:262](../../source/semantics/aggregate_ownership.cpp#L262)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-347"></a>

### List::indexOf（348）

**声明**

```lepus
fn indexOf(T value) -> int64;
```

**行为**

返回首次出现的下标；未找到返回 -1。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`int64`。返回首次出现的下标；未找到返回 -1。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.indexOf(value);
```

**源码**：[source/semantics/aggregate_ownership.cpp:263](../../source/semantics/aggregate_ownership.cpp#L263)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-348"></a>

### List::contains（349）

**声明**

```lepus
fn contains(T value) -> bool;
```

**行为**

判断是否包含目标值或匹配文本。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`bool`。判断是否包含目标值或匹配文本。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.contains(value);
```

**源码**：[source/semantics/aggregate_ownership.cpp:264](../../source/semantics/aggregate_ownership.cpp#L264)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-349"></a>

### List::has（350）

**声明**

```lepus
fn has(T value) -> bool;
```

**行为**

检查是否包含指定值或键。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`bool`。检查是否包含指定值或键。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.has(value);
```

**源码**：[source/semantics/aggregate_ownership.cpp:265](../../source/semantics/aggregate_ownership.cpp#L265)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-350"></a>

### List::clear（351）

**声明**

```lepus
fn clear() -> int64;
```

**行为**

移除全部元素。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`int64`。成功时返回 0；错误通过运行时诊断报告，该返回值不是成功标志。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.clear();
```

**源码**：[source/semantics/aggregate_ownership.cpp:266](../../source/semantics/aggregate_ownership.cpp#L266)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-351"></a>

### List::len（352）

**声明**

```lepus
fn len() -> int64;
```

**行为**

返回当前元素数量。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`int64`。返回当前元素数量。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.len();
```

**源码**：[source/semantics/aggregate_ownership.cpp:267](../../source/semantics/aggregate_ownership.cpp#L267)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-352"></a>

### Set::copy（353）

**声明**

```lepus
Set<T> copy();
```

**行为**

返回独立的值副本。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Set<T>`。返回独立的值副本。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.copy();
```

**源码**：[source/semantics/aggregate_ownership.cpp:257](../../source/semantics/aggregate_ownership.cpp#L257)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-353"></a>

### Set::add（354）

**声明**

```lepus
fn add(T value) -> int64;
```

**行为**

计算逐项相加或追加元素，具体操作取决于所属类型。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`int64`。成功时返回 0；错误通过运行时诊断报告，该返回值不是成功标志。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.add(value);
```

**源码**：[source/semantics/aggregate_ownership.cpp:275](../../source/semantics/aggregate_ownership.cpp#L275)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-354"></a>

### Set::has（355）

**声明**

```lepus
fn has(T value) -> int64;
```

**行为**

检查是否包含指定值或键。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`int64`。存在返回 1，不存在返回 0。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.has(value);
```

**源码**：[source/semantics/aggregate_ownership.cpp:265](../../source/semantics/aggregate_ownership.cpp#L265)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-355"></a>

### Set::contains（356）

**声明**

```lepus
fn contains(T value) -> int64;
```

**行为**

判断是否包含目标值或匹配文本。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`int64`。存在返回 1，不存在返回 0。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.contains(value);
```

**源码**：[source/semantics/aggregate_ownership.cpp:264](../../source/semantics/aggregate_ownership.cpp#L264)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-356"></a>

### Set::remove（357）

**声明**

```lepus
fn remove(T value) -> int64;
```

**行为**

删除指定位置或键的元素。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`int64`。找到并删除返回 1，键不存在返回 0。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.remove(value);
```

**源码**：[source/semantics/aggregate_ownership.cpp:262](../../source/semantics/aggregate_ownership.cpp#L262)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-357"></a>

### Set::at（358）

**声明**

```lepus
fn at(int64 index) -> T;
```

**行为**

读取从 0 开始的指定位置。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `index` | `int64 index` | 从 0 开始的位置 | 无 |

**返回值**

`T`。读取从 0 开始的指定位置。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.at(index);
```

**源码**：[source/semantics/aggregate_ownership.cpp:260](../../source/semantics/aggregate_ownership.cpp#L260)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-358"></a>

### Set::clear（359）

**声明**

```lepus
fn clear() -> int64;
```

**行为**

移除全部元素。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`int64`。成功时返回 0；错误通过运行时诊断报告，该返回值不是成功标志。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.clear();
```

**源码**：[source/semantics/aggregate_ownership.cpp:266](../../source/semantics/aggregate_ownership.cpp#L266)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-359"></a>

### Set::len（360）

**声明**

```lepus
fn len() -> int64;
```

**行为**

返回当前元素数量。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`int64`。返回当前元素数量。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.len();
```

**源码**：[source/semantics/aggregate_ownership.cpp:267](../../source/semantics/aggregate_ownership.cpp#L267)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-360"></a>

### Map::copy（361）

**声明**

```lepus
Map<K,V> copy();
```

**行为**

返回独立的值副本。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Map<K,V>`。返回独立的值副本。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.copy();
```

**源码**：[source/semantics/aggregate_ownership.cpp:257](../../source/semantics/aggregate_ownership.cpp#L257)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-361"></a>

### Map::put（362）

**声明**

```lepus
fn put(K key,V value) -> int64;
```

**行为**

写入 key 对应的 value，已有键被替换。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `key` | `K key` | 查找键或下标 | 无 |
| `value` | `V value` | 输入值或写入的新值 | 无 |

**返回值**

`int64`。成功时返回 0；错误通过运行时诊断报告，该返回值不是成功标志。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.put(key, value);
```

**源码**：[source/semantics/aggregate_ownership.cpp:289](../../source/semantics/aggregate_ownership.cpp#L289)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-362"></a>

### Map::has（363）

**声明**

```lepus
fn has(K key) -> int64;
```

**行为**

检查是否包含指定值或键。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `key` | `K key` | 查找键或下标 | 无 |

**返回值**

`int64`。存在返回 1，不存在返回 0。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.has(key);
```

**源码**：[source/semantics/aggregate_ownership.cpp:265](../../source/semantics/aggregate_ownership.cpp#L265)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-363"></a>

### Map::contains（364）

**声明**

```lepus
fn contains(K key) -> int64;
```

**行为**

判断是否包含目标值或匹配文本。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `key` | `K key` | 查找键或下标 | 无 |

**返回值**

`int64`。存在返回 1，不存在返回 0。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.contains(key);
```

**源码**：[source/semantics/aggregate_ownership.cpp:264](../../source/semantics/aggregate_ownership.cpp#L264)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-364"></a>

### Map::remove（365）

**声明**

```lepus
fn remove(K key) -> int64;
```

**行为**

删除指定位置或键的元素。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `key` | `K key` | 查找键或下标 | 无 |

**返回值**

`int64`。找到并删除返回 1，键不存在返回 0。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.remove(key);
```

**源码**：[source/semantics/aggregate_ownership.cpp:262](../../source/semantics/aggregate_ownership.cpp#L262)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-365"></a>

### Map::keyAt（366）

**声明**

```lepus
fn keyAt(int64 index) -> K;
```

**行为**

按遍历位置读取键。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `index` | `int64 index` | 从 0 开始的位置 | 无 |

**返回值**

`K`。按遍历位置读取键。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.keyAt(index);
```

**源码**：[source/semantics/aggregate_ownership.cpp:293](../../source/semantics/aggregate_ownership.cpp#L293)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-366"></a>

### Map::valAt（367）

**声明**

```lepus
fn valAt(int64 index) -> V;
```

**行为**

按遍历位置读取值。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `index` | `int64 index` | 从 0 开始的位置 | 无 |

**返回值**

`V`。按遍历位置读取值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.valAt(index);
```

**源码**：[source/semantics/aggregate_ownership.cpp:294](../../source/semantics/aggregate_ownership.cpp#L294)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-367"></a>

### Map::clear（368）

**声明**

```lepus
fn clear() -> int64;
```

**行为**

移除全部元素。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`int64`。成功时返回 0；错误通过运行时诊断报告，该返回值不是成功标志。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.clear();
```

**源码**：[source/semantics/aggregate_ownership.cpp:266](../../source/semantics/aggregate_ownership.cpp#L266)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-368"></a>

### Map::len（369）

**声明**

```lepus
fn len() -> int64;
```

**行为**

返回当前元素数量。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`int64`。返回当前元素数量。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.len();
```

**源码**：[source/semantics/aggregate_ownership.cpp:267](../../source/semantics/aggregate_ownership.cpp#L267)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-369"></a>

### Any::copy（370）

**声明**

```lepus
Any copy();
```

**行为**

返回独立的值副本。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Any`。返回独立的值副本。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.copy();
```

**源码**：[source/semantics/boxing.cpp:123](../../source/semantics/boxing.cpp#L123)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-370"></a>

### Any::isEmpty（371）

**声明**

```lepus
fn isEmpty() -> bool;
```

**行为**

判断 Any 是否为空盒子，不公开内部执行期标签。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`bool`。判断 Any 是否为空盒子，不公开内部执行期标签。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.isEmpty();
```

**源码**：[source/semantics/boxing.cpp:1050](../../source/semantics/boxing.cpp#L1050)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-371"></a>

### Any::clear（372）

**声明**

```lepus
fn clear();
```

**行为**

释放盒子拥有的载荷并恢复空状态；保留盒子自身的键身份。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

无返回值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.clear();
```

**源码**：[source/semantics/boxing.cpp:1057](../../source/semantics/boxing.cpp#L1057)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-372"></a>

### Any::set（373）

**声明**

```lepus
fn set(T value) -> int64;
```

**行为**

以 value 的值副本和类型编号替换盒子内容。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`int64`。以 value 的值副本和类型编号替换盒子内容。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.set(value);
```

**源码**：[source/semantics/boxing.cpp:1073](../../source/semantics/boxing.cpp#L1073)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-373"></a>

### Any::getValue（374）

**声明**

```lepus
fn getValue() -> T;
```

**行为**

按接收上下文要求的类型取出拥有值，类型不匹配时报错。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`T`。按接收上下文要求的类型取出拥有值，类型不匹配时报错。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.getValue();
```

**源码**：[source/semantics/boxing.cpp:164](../../source/semantics/boxing.cpp#L164)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-374"></a>

### Any::getReference（375）

**声明**

```lepus
fn getReference() -> T &mut;
```

**行为**

按上下文要求的类型借用盒子内的值，引用受盒子生命周期约束。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`T &mut`。按上下文要求的类型借用盒子内的值，引用受盒子生命周期约束。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.getReference();
```

**源码**：[source/semantics/boxing.cpp:164](../../source/semantics/boxing.cpp#L164)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-375"></a>

### Any::getOptional（376）

**声明**

```lepus
fn getOptional() -> Option<T &mut>;
```

**行为**

按上下文要求的类型获取可选引用，类型不匹配为 None。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`Option<T &mut>`。按上下文要求的类型获取可选引用，类型不匹配为 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.getOptional();
```

**源码**：[source/semantics/boxing.cpp:164](../../source/semantics/boxing.cpp#L164)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-376"></a>

### eq（377）

**声明**

```lepus
fn eq(T left,T right) -> bool;
```

**行为**

内建运算函数，等价于 left == right。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `left` | `T left` | 左操作数或区间左端 | 无 |
| `right` | `T right` | 右操作数或区间右端 | 无 |

**返回值**

`bool`。内建运算函数，等价于 left == right。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
eq(left, right);
```

**源码**：[source/semantics/boxing.cpp:1](../../source/semantics/boxing.cpp#L1)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-377"></a>

### ne（378）

**声明**

```lepus
fn ne(T left,T right) -> bool;
```

**行为**

内建运算函数，等价于 left != right。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `left` | `T left` | 左操作数或区间左端 | 无 |
| `right` | `T right` | 右操作数或区间右端 | 无 |

**返回值**

`bool`。内建运算函数，等价于 left != right。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
ne(left, right);
```

**源码**：[source/semantics/boxing.cpp:1](../../source/semantics/boxing.cpp#L1)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-378"></a>

### lt（379）

**声明**

```lepus
fn lt(T left,T right) -> bool;
```

**行为**

内建运算函数，等价于 left < right。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `left` | `T left` | 左操作数或区间左端 | 无 |
| `right` | `T right` | 右操作数或区间右端 | 无 |

**返回值**

`bool`。内建运算函数，等价于 left < right。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
lt(left, right);
```

**源码**：[source/semantics/boxing.cpp:1](../../source/semantics/boxing.cpp#L1)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-379"></a>

### le（380）

**声明**

```lepus
fn le(T left,T right) -> bool;
```

**行为**

内建运算函数，等价于 left <= right。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `left` | `T left` | 左操作数或区间左端 | 无 |
| `right` | `T right` | 右操作数或区间右端 | 无 |

**返回值**

`bool`。内建运算函数，等价于 left <= right。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
le(left, right);
```

**源码**：[source/semantics/boxing.cpp:1](../../source/semantics/boxing.cpp#L1)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-380"></a>

### gt（381）

**声明**

```lepus
fn gt(T left,T right) -> bool;
```

**行为**

内建运算函数，等价于 left > right。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `left` | `T left` | 左操作数或区间左端 | 无 |
| `right` | `T right` | 右操作数或区间右端 | 无 |

**返回值**

`bool`。内建运算函数，等价于 left > right。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
gt(left, right);
```

**源码**：[source/semantics/boxing.cpp:1](../../source/semantics/boxing.cpp#L1)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-381"></a>

### ge（382）

**声明**

```lepus
fn ge(T left,T right) -> bool;
```

**行为**

内建运算函数，等价于 left >= right。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `left` | `T left` | 左操作数或区间左端 | 无 |
| `right` | `T right` | 右操作数或区间右端 | 无 |

**返回值**

`bool`。内建运算函数，等价于 left >= right。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
ge(left, right);
```

**源码**：[source/semantics/boxing.cpp:1](../../source/semantics/boxing.cpp#L1)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-382"></a>

### add（383）

**声明**

```lepus
fn add(T left,U right) -> R;
```

**行为**

计算逐项相加或追加元素，具体操作取决于所属类型。

内建运算函数，等价于 left + right，结果由运算符解析决定。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `left` | `T left` | 左操作数或区间左端 | 无 |
| `right` | `U right` | 右操作数或区间右端 | 无 |

**返回值**

`R`。计算逐项相加或追加元素，具体操作取决于所属类型。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
add(left, right);
```

**源码**：[source/semantics/boxing.cpp:1231](../../source/semantics/boxing.cpp#L1231)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-383"></a>

### sub（384）

**声明**

```lepus
fn sub(T left,U right) -> R;
```

**行为**

内建运算函数，等价于 left - right。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `left` | `T left` | 左操作数或区间左端 | 无 |
| `right` | `U right` | 右操作数或区间右端 | 无 |

**返回值**

`R`。内建运算函数，等价于 left - right。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
sub(left, right);
```

**源码**：[source/semantics/boxing.cpp:1](../../source/semantics/boxing.cpp#L1)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-384"></a>

### mul（385）

**声明**

```lepus
fn mul(T left,U right) -> R;
```

**行为**

内建运算函数，等价于 left * right。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `left` | `T left` | 左操作数或区间左端 | 无 |
| `right` | `U right` | 右操作数或区间右端 | 无 |

**返回值**

`R`。内建运算函数，等价于 left * right。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
mul(left, right);
```

**源码**：[source/semantics/boxing.cpp:1](../../source/semantics/boxing.cpp#L1)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-385"></a>

### div（386）

**声明**

```lepus
fn div(T left,U right) -> R;
```

**行为**

内建运算函数，等价于 left / right。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `left` | `T left` | 左操作数或区间左端 | 无 |
| `right` | `U right` | 右操作数或区间右端 | 无 |

**返回值**

`R`。内建运算函数，等价于 left / right。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
div(left, right);
```

**源码**：[source/semantics/boxing.cpp:1](../../source/semantics/boxing.cpp#L1)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-386"></a>

### mod（387）

**声明**

```lepus
fn mod(T left,U right) -> R;
```

**行为**

内建运算函数，等价于 left % right。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `left` | `T left` | 左操作数或区间左端 | 无 |
| `right` | `U right` | 右操作数或区间右端 | 无 |

**返回值**

`R`。内建运算函数，等价于 left % right。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
mod(left, right);
```

**源码**：[source/semantics/boxing.cpp:933](../../source/semantics/boxing.cpp#L933)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-387"></a>

### index（388）

**声明**

```lepus
fn index(T &const data,int64 index) -> T;
```

**行为**

读取 key 对应的元素，供下标语法调用。

读取连续存储的第 index 项，相当于下标操作。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `data` | `T &const data` | 连续存储的首元素引用，调用者保证范围有效 | 无 |
| `index` | `int64 index` | 从 0 开始的位置 | 无 |

**返回值**

`T`。读取 key 对应的元素，供下标语法调用。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
std::core::index(data, index);
```

**源码**：[source/semantics/boxing.cpp:775](../../source/semantics/boxing.cpp#L775)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-388"></a>

### Add::leftAdd（389）

**声明**

```lepus
R leftAdd(T value);
```

**行为**

用户类型实现此运算符接口时提供 leftAdd；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`R`。用户类型实现此运算符接口时提供 leftAdd；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.leftAdd(value);
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-389"></a>

### RightAdd::rightAdd（390）

**声明**

```lepus
R rightAdd(T value);
```

**行为**

用户类型实现此运算符接口时提供 rightAdd；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`R`。用户类型实现此运算符接口时提供 rightAdd；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.rightAdd(value);
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-390"></a>

### Subtract::leftSub（391）

**声明**

```lepus
R leftSub(T value);
```

**行为**

用户类型实现此运算符接口时提供 leftSub；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`R`。用户类型实现此运算符接口时提供 leftSub；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.leftSub(value);
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-391"></a>

### RightSubtract::rightSub（392）

**声明**

```lepus
R rightSub(T value);
```

**行为**

用户类型实现此运算符接口时提供 rightSub；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`R`。用户类型实现此运算符接口时提供 rightSub；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.rightSub(value);
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-392"></a>

### Multiply::leftMul（393）

**声明**

```lepus
R leftMul(T value);
```

**行为**

用户类型实现此运算符接口时提供 leftMul；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`R`。用户类型实现此运算符接口时提供 leftMul；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.leftMul(value);
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-393"></a>

### RightMultiply::rightMul（394）

**声明**

```lepus
R rightMul(T value);
```

**行为**

用户类型实现此运算符接口时提供 rightMul；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`R`。用户类型实现此运算符接口时提供 rightMul；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.rightMul(value);
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-394"></a>

### Divide::leftDiv（395）

**声明**

```lepus
R leftDiv(T value);
```

**行为**

用户类型实现此运算符接口时提供 leftDiv；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`R`。用户类型实现此运算符接口时提供 leftDiv；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.leftDiv(value);
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-395"></a>

### RightDivide::rightDiv（396）

**声明**

```lepus
R rightDiv(T value);
```

**行为**

用户类型实现此运算符接口时提供 rightDiv；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`R`。用户类型实现此运算符接口时提供 rightDiv；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.rightDiv(value);
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-396"></a>

### Modulo::leftMod（397）

**声明**

```lepus
R leftMod(T value);
```

**行为**

用户类型实现此运算符接口时提供 leftMod；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`R`。用户类型实现此运算符接口时提供 leftMod；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.leftMod(value);
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-397"></a>

### RightModulo::rightMod（398）

**声明**

```lepus
R rightMod(T value);
```

**行为**

用户类型实现此运算符接口时提供 rightMod；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`R`。用户类型实现此运算符接口时提供 rightMod；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.rightMod(value);
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-398"></a>

### Equal::leftEqual（399）

**声明**

```lepus
R leftEqual(T value);
```

**行为**

用户类型实现此运算符接口时提供 leftEqual；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`R`。用户类型实现此运算符接口时提供 leftEqual；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.leftEqual(value);
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-399"></a>

### RightEqual::rightEqual（400）

**声明**

```lepus
R rightEqual(T value);
```

**行为**

用户类型实现此运算符接口时提供 rightEqual；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`R`。用户类型实现此运算符接口时提供 rightEqual；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.rightEqual(value);
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-400"></a>

### NotEqual::leftNotEqual（401）

**声明**

```lepus
R leftNotEqual(T value);
```

**行为**

用户类型实现此运算符接口时提供 leftNotEqual；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`R`。用户类型实现此运算符接口时提供 leftNotEqual；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.leftNotEqual(value);
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-401"></a>

### RightNotEqual::rightNotEqual（402）

**声明**

```lepus
R rightNotEqual(T value);
```

**行为**

用户类型实现此运算符接口时提供 rightNotEqual；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`R`。用户类型实现此运算符接口时提供 rightNotEqual；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.rightNotEqual(value);
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-402"></a>

### Less::leftLess（403）

**声明**

```lepus
R leftLess(T value);
```

**行为**

用户类型实现此运算符接口时提供 leftLess；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`R`。用户类型实现此运算符接口时提供 leftLess；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.leftLess(value);
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-403"></a>

### RightLess::rightLess（404）

**声明**

```lepus
R rightLess(T value);
```

**行为**

用户类型实现此运算符接口时提供 rightLess；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`R`。用户类型实现此运算符接口时提供 rightLess；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.rightLess(value);
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-404"></a>

### LessOrEqual::leftLessEqual（405）

**声明**

```lepus
R leftLessEqual(T value);
```

**行为**

用户类型实现此运算符接口时提供 leftLessEqual；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`R`。用户类型实现此运算符接口时提供 leftLessEqual；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.leftLessEqual(value);
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-405"></a>

### RightLessOrEqual::rightLessEqual（406）

**声明**

```lepus
R rightLessEqual(T value);
```

**行为**

用户类型实现此运算符接口时提供 rightLessEqual；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`R`。用户类型实现此运算符接口时提供 rightLessEqual；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.rightLessEqual(value);
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-406"></a>

### Greater::leftGreater（407）

**声明**

```lepus
R leftGreater(T value);
```

**行为**

用户类型实现此运算符接口时提供 leftGreater；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`R`。用户类型实现此运算符接口时提供 leftGreater；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.leftGreater(value);
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-407"></a>

### RightGreater::rightGreater（408）

**声明**

```lepus
R rightGreater(T value);
```

**行为**

用户类型实现此运算符接口时提供 rightGreater；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`R`。用户类型实现此运算符接口时提供 rightGreater；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.rightGreater(value);
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-408"></a>

### GreaterOrEqual::leftGreaterEqual（409）

**声明**

```lepus
R leftGreaterEqual(T value);
```

**行为**

用户类型实现此运算符接口时提供 leftGreaterEqual；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`R`。用户类型实现此运算符接口时提供 leftGreaterEqual；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.leftGreaterEqual(value);
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-409"></a>

### RightGreaterOrEqual::rightGreaterEqual（410）

**声明**

```lepus
R rightGreaterEqual(T value);
```

**行为**

用户类型实现此运算符接口时提供 rightGreaterEqual；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`R`。用户类型实现此运算符接口时提供 rightGreaterEqual；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.rightGreaterEqual(value);
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-410"></a>

### And::leftBitAnd（411）

**声明**

```lepus
R leftBitAnd(T value);
```

**行为**

用户类型实现此运算符接口时提供 leftBitAnd；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`R`。用户类型实现此运算符接口时提供 leftBitAnd；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.leftBitAnd(value);
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-411"></a>

### RightAnd::rightBitAnd（412）

**声明**

```lepus
R rightBitAnd(T value);
```

**行为**

用户类型实现此运算符接口时提供 rightBitAnd；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`R`。用户类型实现此运算符接口时提供 rightBitAnd；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.rightBitAnd(value);
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-412"></a>

### Or::leftBitOr（413）

**声明**

```lepus
R leftBitOr(T value);
```

**行为**

用户类型实现此运算符接口时提供 leftBitOr；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`R`。用户类型实现此运算符接口时提供 leftBitOr；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.leftBitOr(value);
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-413"></a>

### RightOr::rightBitOr（414）

**声明**

```lepus
R rightBitOr(T value);
```

**行为**

用户类型实现此运算符接口时提供 rightBitOr；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`R`。用户类型实现此运算符接口时提供 rightBitOr；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.rightBitOr(value);
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-414"></a>

### Xor::leftBitXor（415）

**声明**

```lepus
R leftBitXor(T value);
```

**行为**

用户类型实现此运算符接口时提供 leftBitXor；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`R`。用户类型实现此运算符接口时提供 leftBitXor；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.leftBitXor(value);
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-415"></a>

### RightXor::rightBitXor（416）

**声明**

```lepus
R rightBitXor(T value);
```

**行为**

用户类型实现此运算符接口时提供 rightBitXor；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`R`。用户类型实现此运算符接口时提供 rightBitXor；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.rightBitXor(value);
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-416"></a>

### ShiftLeft::leftShiftLeft（417）

**声明**

```lepus
R leftShiftLeft(T value);
```

**行为**

用户类型实现此运算符接口时提供 leftShiftLeft；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`R`。用户类型实现此运算符接口时提供 leftShiftLeft；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.leftShiftLeft(value);
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-417"></a>

### RightShiftLeft::rightShiftLeft（418）

**声明**

```lepus
R rightShiftLeft(T value);
```

**行为**

用户类型实现此运算符接口时提供 rightShiftLeft；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`R`。用户类型实现此运算符接口时提供 rightShiftLeft；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.rightShiftLeft(value);
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-418"></a>

### ShiftRight::leftShiftRight（419）

**声明**

```lepus
R leftShiftRight(T value);
```

**行为**

用户类型实现此运算符接口时提供 leftShiftRight；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`R`。用户类型实现此运算符接口时提供 leftShiftRight；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.leftShiftRight(value);
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-419"></a>

### RightShiftRight::rightShiftRight（420）

**声明**

```lepus
R rightShiftRight(T value);
```

**行为**

用户类型实现此运算符接口时提供 rightShiftRight；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`R`。用户类型实现此运算符接口时提供 rightShiftRight；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.rightShiftRight(value);
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-420"></a>

### Negate::negate（421）

**声明**

```lepus
R negate(T value);
```

**行为**

用户类型实现此运算符接口时提供 negate；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`R`。用户类型实现此运算符接口时提供 negate；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.negate(value);
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-421"></a>

### BitNot::bitNot（422）

**声明**

```lepus
R bitNot(T value);
```

**行为**

用户类型实现此运算符接口时提供 bitNot；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`R`。用户类型实现此运算符接口时提供 bitNot；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.bitNot(value);
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-422"></a>

### Positive::positive（423）

**声明**

```lepus
R positive(T value);
```

**行为**

用户类型实现此运算符接口时提供 positive；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`R`。用户类型实现此运算符接口时提供 positive；R 为运算结果类型，T 为操作数类型，左右方向由接口名决定。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.positive(value);
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-423"></a>

### Hash::hash（424）

**声明**

```lepus
fn hash(T value) -> uint64;
```

**行为**

返回输入值的哈希值，由实现者保持与相等性的一致性。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `value` | `T value` | 输入值或写入的新值 | 无 |

**返回值**

`uint64`。返回输入值的哈希值，由实现者保持与相等性的一致性。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.hash(value);
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-424"></a>

### Copy::copy（425）

**声明**

```lepus
T copy();
```

**行为**

返回独立的值副本。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`T`。返回独立的值副本。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.copy();
```

**源码**：[source/lepus_generic.cpp:2809](../../source/lepus_generic.cpp#L2809)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-425"></a>

### ExplicitConvert::explicitConvert（426）

**声明**

```lepus
fn explicitConvert() -> T;
```

**行为**

由用户类型提供显式目标类型转换。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`T`。由用户类型提供显式目标类型转换。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.explicitConvert();
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-426"></a>

### ImplicitConvert::implicitConvert（427）

**声明**

```lepus
fn implicitConvert() -> T;
```

**行为**

由用户类型提供隐式目标类型转换。

**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`T`。由用户类型提供隐式目标类型转换。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.implicitConvert();
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-427"></a>

### Index::index（428）

**声明**

```lepus
fn index(T key) -> R;
```

**行为**

读取 key 对应的元素，供下标语法调用。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `key` | `T key` | 查找键或下标 | 无 |

**返回值**

`R`。读取 key 对应的元素，供下标语法调用。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.index(key);
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-428"></a>

### Iterator::iterator（429）

**声明**

```lepus
fn iterator(int64 index) -> Option<R>;
```

**行为**

读取指定迭代位置；无元素时返回 None。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `index` | `int64 index` | 从 0 开始的位置 | 无 |

**返回值**

`Option<R>`。读取指定迭代位置；无元素时返回 None。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.iterator(index);
```

**源码**：[source/lepus_generic.cpp:827](../../source/lepus_generic.cpp#L827)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-429"></a>

### Result::mapErr（430）

**声明**

```lepus
fn mapErr<F>(F fn(E) mapper) -> Result<T,F>;
```

**行为**

仅在失败时调用 mapper 转换错误类型，成功值保持不变。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `mapper` | `F fn(E) mapper` | 转换回调，签名决定输入和输出类型 | 无 |

**返回值**

`Result<T,F>`。仅在失败时调用 mapper 转换错误类型，成功值保持不变。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.mapErr(mapper);
```

**源码**：[source/std/core.lep:2](../../source/std/core.lep#L2)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-430"></a>

### Option::okOr（431）

**声明**

```lepus
fn okOr<E>(E error) -> Result<T,E>;
```

**行为**

将 None 转为给定错误，error 按普通实参规则求值。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `error` | `E error` | 缺失时产生的错误值。 | 无 |

**返回值**

`Result<T,E>`。将 None 转为给定错误，error 按普通实参规则求值。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.okOr(error);
```

**源码**：[source/std/core.lep:3](../../source/std/core.lep#L3)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-431"></a>

### Option::okOrElse（432）

**声明**

```lepus
fn okOrElse<E>(E fn() factory) -> Result<T,E>;
```

**行为**

只在 None 时调用错误工厂，成功分支不调用。

**参数**

| 参数 | 类型／声明 | 含义 | 默认值 |
| --- | --- | --- | --- |
| `factory` | `E fn() factory` | 缺失时才调用的无参数错误工厂。 | 无 |

**返回值**

`Result<T,E>`。只在 None 时调用错误工厂，成功分支不调用。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.okOrElse(factory);
```

**源码**：[source/std/core.lep:3](../../source/std/core.lep#L3)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

<a id="api-432"></a>

### BarePtr::castTo（433）

**声明**

```lepus
unsafe fn castTo<U>() -> BarePtr<U>;
```

**行为**



**参数**

无显式参数。实例方法使用当前接收者。

**返回值**

`BarePtr<U>`。

**错误与边界**

遵循本页“公共约定与错误边界”。

**调用形式**

```lepus
obj.castTo<U>();
```

**源码**：[source/std/core.lep:4](../../source/std/core.lep#L4)（编译器内建，签名为等价调用形式）。

**完整示例**：[example/samples/std_core.lep](../../example/samples/std_core.lep)。

## 补充完整示例

[example/samples/std_read_lines.lep](../../example/samples/std_read_lines.lep)。

```lepus
fn main() {
    String first=readLine();
    String rest=readLines(3);
    println("[{}]",first);
    println("[{}]",rest);
    assert(readLines(0)=="");
    assert(readLine()=="");
}
```

## 补充完整示例

[example/samples/iter_pipeline.lep](../../example/samples/iter_pipeline.lep)。

```lepus
int64 observed = 0;
fn addRefs((int64 &const,int64 &const) value) -> int64 { return value[0] + value[1]; }
fn smallRef(int64 &const value) -> bool { return value < 3; }
fn reversedLocal() -> Iter<int64 &const> { List<int64> values; values.push(2); values.push(4); return values.iter().rev(); }
fn prefixLocal() -> Iter<int64 &const> { List<int64> values; values.push(2); values.push(4); let mut split = values.iter().peekingTakeWhile(smallRef); return split[0]; }
struct IterRecord { String text; int64 number; };
fn updateRecord(IterRecord &mut value) { value.text = value.text + "!"; value.number = value.number + 1; }
fn replaceText(String &mut value) { value = "changed"; }
fn textLength(String &const value) -> int64 { return len(value); }
fn madeList() -> List<int64> { List<int64> result; result.push(2); result.push(3); return result; }
fn localBorrow() -> Iter<int64 &const> { List<int64> result; result.push(6); return result.iter(); }
fn squared(int64 value) -> int64 { return value * value; }
fn even(int64 value) -> bool { return value % 2 == 0; }
fn positive(int64 value) -> bool { return value > 0; }
fn belowFour(int64 value) -> bool { return value < 4; }
fn observe(int64 value) { observed = observed + value; }
fn sum(int64 acc, int64 value) -> int64 { return acc + value; }
fn label(int64 value) -> String { return format("n{}", value); }
fn read(int64 &const value) -> int64 { return value; }
fn bump(int64 &mut value) { value = value + 10; }
fn doubledEven(int64 value) -> Option<int64> {
    if (value % 2 == 0) { return Option<int64>::Value(value * 2); }
    return Option<int64>::None;
}
fn firstThree(int64 value) -> Option<int64> {
    if (value < 4) { return Option<int64>::Value(value); }
    return Option<int64>::None;
}
fn running(int64 &mut acc, int64 value) -> Option<int64> { acc = acc + value; return Option<int64>::Value(acc); }
fn checkedSum(int64 acc, int64 value) -> Result<int64, Error> {
    if (value == 3) { return Result<int64, Error>::Fail(MessageError::from("three")); }
    return Result<int64, Error>::Ok(acc + value);
}
struct Flaky {
    int64 calls; } impl IterNext<int64> for Flaky {}; impl Flaky {
    fn next() -> Option<int64> {
        self.calls = self.calls + 1;
        if (self.calls == 2) { return Option<int64>::Value(9); }
        return Option<int64>::None;
    }
    fn sizeHint() -> (int64,Option<int64>) { return (0,Option<int64>::None); }
};
fn main() {
    let mut values = intIter(1, 5);
    let hint = values.sizeHint();
    assert((hint[0]) == (4));
    assert(((hint[1]).unwrap()) == (4));
    assert((values.next().unwrap()) == (1));
    assert((values.nth(1).unwrap()) == (3));
    assert((values.count()) == (1));
    assert((values.next().isNone()) == (true));
    assert((intIter(1,5).last().unwrap()) == (4));
    assert((intIter(1,5).all(positive)) == (true));
    assert((intIter(1,5).any(even)) == (true));
    assert((intIter(1,5).find(even).unwrap()) == (2));
    let lazy = intIter(1,6).inspect(observe).map(squared).filter(even).take(2);
    assert((observed) == (0));
    let selected = lazy.collect();
    assert((observed) == (10));
    assert((selected.len()) == (2));
    assert((selected[0]) == (4));
    assert((selected[1]) == (16));
    assert((intIter(1,5).fold(0, sum)) == (10));
    assert((intIter(1,7).filterMap(doubledEven).count()) == (3));
    assert((intIter(1,7).findMap(doubledEven).unwrap()) == (4));
    assert((intIter(1,7).mapWhile(firstThree).count()) == (3));
    assert((intIter(1,7).takeWhile(belowFour).count()) == (3));
    assert((intIter(1,7).skipWhile(belowFour).next().unwrap()) == (4));
    assert((intIter(1,7).skip(2).take(2).fold(0,sum)) == (7));
    assert((intIter(0,10).stepBy(2).last().unwrap()) == (8));
    assert((intIter(1,4).rev().next().unwrap()) == (3));
    assert((intIter(1,3).cycle().take(7).fold(0,sum)) == (10));
    assert((repeat<int64>(3).take(4).fold(0,sum)) == (12));
    assert((intIter(1,3).chain(intIter(3,5)).fold(0,sum)) == (10));
    assert((intIter(1,4).sameItems(intIter(1,4))) == (true));
    assert((intIter(1,4).sameItems(intIter(1,5))) == (false));
    let indexed = intIter(5,7).enumerate().next().unwrap();
    assert((indexed[0]) == (0));
    assert((indexed[1]) == (5));
    let zipped = intIter(1,4).zip("ab".chars()).collect();
    assert((zipped.len()) == (2));
    assert(((zipped[1])[0]) == (2));
    assert(((zipped[1])[1]) == ('b'));
    let split = intIter(1,7).peekingTakeWhile(belowFour);
    let mut first = split[0]; let mut rest = split[1];
    assert((first.count()) == (3));
    assert((rest.next().unwrap()) == (4));
    assert((rest.next().unwrap()) == (5));
    let scanned = intIter(1,5).scan(0,running).collect();
    assert((scanned[3]) == (10));
    let failed = intIter(1,5).tryFold(0,checkedSum);
    assert((failed.isErr()) == (true));
    assert((failed.error().toString()) == ("three"));
    Flaky state;
    let mut nonFused = fromState<int64,Flaky>(state);
    assert((nonFused.next().isNone()) == (true));
    assert((nonFused.next().unwrap()) == (9));
    let mut fused = fromState<int64,Flaky>(state).fuse();
    assert((fused.next().isNone()) == (true));
    assert((fused.next().isNone()) == (true));
    let mut empty : List<int64>;
    assert((empty.intoIter().count()) == (0));
    for (int64 round = 0; round < 4; round = round + 1) {

        let mut source : List<int64>; source.push(1); source.push(2); source.push(3);
        {
            let mut readonly = source.iter();
            assert((readonly.map(read).fold(0,sum)) == (6));
            let collectedRefs = readonly.collect();
            assert((collectedRefs[0]) == (1));
            assert((readonly.zip(source.iter()).map(addRefs).fold(0,sum)) == (12));
            let mut mutable = source.iterMut();
            mutable.forEach(bump);
            assert((source[0]) == (11));
            assert((source[2]) == (13));
            int64 &const saved = readonly.next().unwrap();
            assert((saved) == (11));
        }
        source.push(4);
        let mut owned = source.intoIter();
        assert((source.len()) == (0));
        assert((owned.map(label).collect()[0]) == ("n11"));
        assert((owned.count()) == (4));
        let mut set = {3,1,3};
        assert((set.intoIter().fold(0,sum)) == (4));
        assert((set.len()) == (0));
        let mut map = {"a":"one","b":"two"};
        let entries = map.intoIter().collect();
        assert((map.len()) == (0));
        for (Pair<String, String> entry in entries) {
            assert((entry.first == "a" && entry.second == "one")
            || (entry.first == "b" && entry.second == "two"));
        }
        let mut words : List<String>; words.push("one"); words.push("two");
        {
            let mut textRefs = words.iterMut(); textRefs.forEach(replaceText);
            assert((words[0]) == ("changed"));
            assert((words.iter().map(textLength).fold(0,sum)) == (14));
        }
        let mut records : List<IterRecord>; IterRecord record; record.text = "record"; record.number = 4; records.push(record);
        { let mut refs = records.iterMut(); refs.forEach(updateRecord); }
        assert(((records[0]).text) == ("record!"));
        assert(((records[0]).number) == (5));
        let text = intIter(1,4).map(label).collect();
        assert((text[2]) == ("n3"));

    }
    int64 raw[3]; raw[0] = 7; raw[1] = 8; raw[2] = 9;
    assert((fromSpan<int64>(&raw[0],3).map(read).fold(0,sum)) == (24));
    int64 total = 0;
    for (int64 item in intIter(1,4).map(squared)) { total = total + item; }
    assert((total) == (14));
    assert(((1..5).intoIter().fold(0,sum)) == (10));
    assert((intIter(5,1,-1).fold(0,sum)) == (14));
    assert((madeList().intoIter().fold(0,sum)) == (5));
    assert((madeList().iter().map(read).fold(0,sum)) == (5));
    let kept = localBorrow();
    assert((kept.map(read).fold(0,sum)) == (6));
    let reversedRefs = reversedLocal();
    assert((reversedRefs.map(read).fold(0,sum)) == (6));
    let prefixRefs = prefixLocal();
    assert((prefixRefs.map(read).fold(0,sum)) == (2));
    assert((intIter(1,1).cycle().next().isNone()) == (true));
    assert((intIter(1,5).take(0).count()) == (0));
    let extreme = intIter(-(int64)9223372036854775807 - (int64)1, 9223372036854775807);
    let extremeHint = extreme.sizeHint();
    assert((extremeHint[0]) == (0));
    assert(((extremeHint[1]).isNone()) == (true));
    assert((intIter(9223372036854775806, 9223372036854775807, 2).count()) == (1));
    assert((intIter(-(int64)9223372036854775807, -(int64)9223372036854775807 - (int64)1, -2).count()) == (1));
    println("iterator pipelines OK");
}
```
