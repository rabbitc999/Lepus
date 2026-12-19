# 08 宿主集成与 C ABI

<!-- LANGUAGE NAVIGATION -->
[English](en/08-host-integration.md) · **简体中文**
<!-- END LANGUAGE NAVIGATION -->

Lepus 普通执行从语义检查后的 AST 直接生成 LLVM IR，再经 LLVM O3 生成原生代码。和 C 打交道有两个方向——
**Lepus 调 C 动态库**，和**C 宿主调 Lepus 编出来的原生库**。两个方向都走平台 C ABI：中间没有字节码容器，
这两种互操作由生成代码完成封送。扩展宿主内核时，还可以使用下面的 C 函数表接口。

## C 宿主函数表

公开头为 `source/abi/lepus_abi.h`，标准库宿主入口的集中注册另见 `lepus_standard.h`。头文件可由 C11 编译器独立包含。运行时实现可以使用 C++，公开边界使用 C 结构、固定宽度槽、字节缓冲和不透明句柄。完整例子见 [C 宿主程序](../example/host-c-api/main.c)及其[构建说明](../example/host-c-api/README.md)。

先用 `lepus_abi_registry_create` 创建拥有的函数表，再构造 `LepusAbiModuleDescriptor`。其中的 ABI 描述由模块自己的编译器调用 `lepus_abi_local_info` 生成；宿主检查版本、目标架构／平台、调用约定、布局和必需能力。Windows x86 的公开入口显式使用 C 调用约定，ARM32 描述区分普通与硬浮点 ABI。

`lepus_abi_registry_register` 原子登记整模块。名称会复制，入口代码仍须存活；重名、稳定符号冲突或任何分配失败都不会留下部分入口，也不复制已有回调状态。拥有的 C 函数表使用宿主堆，不借用登记时的语言临时 arena。`lepus_abi_registry_seal` 封存同一张运行时表，C 和私有实现的注册／移除路径都遵循封存状态。封存后可并发查询，入口自身的共享状态仍按其线程约定处理。

`lepus_abi_registry_call` 检查实参数量、数组、类别和返回值，恢复输入帧并在失败时清空部分输出；`lepus_abi_registry_resolve` 只返回直接 C 入口。实参按整数或 double 位模式编码，带状态的 `lepus_abi_argument_integer`／`lepus_abi_argument_real` 拒绝类别不符，入口应在读取失败后返回。纯标量例子允许 `frame.runtime` 为空；访问语言堆、记录或函数值需要运行时提供的上下文，不能自行构造不透明句柄。`@Native` 外部调用继续按其真实 C 原型封送，并不自动接收这个内部调用帧。

`lepus_abi_read`／`lepus_abi_write` 访问受检查的逻辑地址；它们检查范围与存活，不产生新的类型化所有权。`lepus_abi_string` 创建拥有的 String，未转交语言调用方时用 `lepus_abi_string_release` 成对释放描述符与缓冲区。`lepus_abi_bytes` 同时识别长度头和容量描述符，借用视图只有效到下一次可能分配、扩容、释放或重入之前；需要保留时先复制。原始块由 `temporary` 创建，可用 `temporary_release` 提前释放。

`LEPUS_ABI_CAP_BINARY` 表示原始字符串与字节列表服务。`lepus_abi_string_bytes` 按显式长度复制内容，保留零字节及非 UTF-8 数据；旧 `lepus_abi_string` 仍拒绝内嵌零字节。两种构造共用存储与释放协议。

`lepus_abi_list_bytes` 以空目标、零容量查询长度，再向调用方缓冲区复制；它验证元素为 `0..255` 的整数，短缓冲或非法元素不会写入目标。`lepus_abi_list_from_bytes` 创建独立拥有的 `List<uint8>`，完整构造后才发布句柄。未交还语言时，用 `lepus_abi_record_release` 配对释放；交还语言拥有值后由语言清理。模块需要这些入口时，在所需能力中声明 `LEPUS_ABI_CAP_BINARY`。


`lepus_abi_record_make_clonable` 登记 C 复制回调，使拥有记录可参与容器深复制及线程快照。回调必须返回独立记录，不得引用源运行时拥有的句柄；失败返回空，不得抛出异常。同名记录的销毁及自动复制回调必须一致，登记后不能更换。需要此服务时声明 `LEPUS_ABI_CAP_RECORD_CLONE`；旧 `lepus_abi_record_make` 创建的记录仍不支持自动复制。

记录创建成功后转移原指针；返回零时调用方仍负责原指针。克隆登记失败会清理新副本，原记录保持存活。类型名称拥有独立副本，同名类型不能更换销毁协议；销毁回调不得抛异常，代码要存活到记录释放。同步函数值调用使用 `lepus_abi_invoke`，保留捕获环境及检查，借用调用器而不复制其状态；函数句柄不是机器函数指针。

错误通过 `LepusAbiError` 的状态与有界缓冲返回。服务异常不会越过 C 边界；已有运行期错误与内存故障保留优先级，模块的首条显式诊断可以补充通用服务失败。内建入口目录并发发布完整只读表，超容量或非法目录整体失败。验证入口为 `python tests/lepus_c_api_contract.py` 与 `python tests/lepus_c_api_registry.py`。

## 从 Lepus 调用 C 动态库

每个函数一条 `@Native` 指令：

```lepus
@Native("C", "./host.dll", "hostApply")
fn hostApply(int64 fn(int64) function, int64 value) -> int64 ;
```

第三个参数是库里真实导出的符号名，声明用的是 Lepus 侧的本地名字，两者可以不同。

- **路径**按**声明所在的源文件目录**解析，导入模块里的声明同样如此；路径分隔符会归一化。
- **产物要和动态库放在同一目录**：Windows 加载器在进程启动时按 exe 目录和 `PATH` 找库。Linux 用
  `host.so`，其余照旧。
- **类型映射**：标量按值；`T &mut` / `T &const` 对应 C 的 `T *` / `const T *`；`String` 对应
  `const char *`；结构体按值且默认 C 布局，`packed` 对接 `#pragma pack`；数组用 `T[]` 且长度另给；
  `Option<T &>` 是唯一能把空指针送过边界的通道。
- **函数值可以过边界**：`int64 fn(int64)` 传到 C 侧就是 `int64_t (*)(int64_t)`，C 可以直接调用它，
  捕获环境由 Lepus 运行时带着走。完整例子见[同步回调示例](../example/native-callbacks/README.md)。

C 侧看到的只有签名，所以声明必须和真实的 C 函数逐项对上：返回类型、参数宽度、调用约定、结构体
字段顺序。

## C 宿主调用 Lepus

用 `--shared --export` 把选定的函数导出成动态库，并生成配套头文件：

```sh
lepus build app.lep --out build/app --shared --export add
```

`build/app.h` 里给出 C 声明：

```c
void lepus_init(void);
void lepus_finish(void);
int64_t f_add(int64_t p0, int64_t p1);
```

约定很短，但顺序不能错：

1. `lepus_init()` 分配运行时内存、装入数据区、执行全局初始化；
2. 调 `f_名字(...)`；
3. `lepus_finish()` 做全局清理、刷新输出、释放运行时内存。

`lepus_finish()` 之后原有句柄一律失效。导出函数只接收和返回 C 标量；需要传结构体时按值传，
需要原地修改时用 `T *` 对应的引用形参。不给 `--export` 时只有 `lepus_init` / `lepus_finish`。

`--shared` 的产物是动态库，宿主负责加载和生命周期；普通的 `lepus build app.lep` 则是自包含的可执行
文件，属于交付给最终用户的形态，见[构建产物](15-artifacts.md)。

## 同步回调

`@Native` 的函数值参数由适配器连接到同步 C 跳板，C 库调用的是与其真实原型匹配的机器回调；适配器保留
Lepus 函数值的捕获环境和错误通道。C API 模块调用运行时函数值时使用 `lepus_abi_invoke`，显式提供槽类别并
检查返回类别。运行时函数句柄**不是**通用机器函数指针，不得通过强转跳过适配器。

回调只在约定的这次同步调用期间、同一线程使用，不缓存为异步入口。回调发生 `panic` 时，受检查跳板记录
失败，C 函数返回后先执行约定的返回缓冲区释放，再传播原始运行期错误；部分返回值不会成为成功结果。

字符串、列表、映射等拥有资源的值不在这套机制里自动转移所有权：要跨边界就显式设计接口，用标量、
引用或自己管理的缓冲区。

## 调试与边界

- 调试构建用 `--debug` 保留原生符号与源码行、降低优化级别，配合 GDB 使用，见[原生调试](43-native-debugging.md)。
- `--memory-size` 决定运行时堆容量；子进程边界与线程见[运行边界](17-capabilities.md)。
- 原生产物与宿主共享进程权限：`@Native` 调进来的 C 代码与宿主同权限运行，边界安全由接口设计负责。

参见[工具链](09-toolchain.md)、[LLVM 构建](38-build.md)与[同步回调示例](../example/native-callbacks/README.md)。

`lepus_abi_record_probe` 借用类型匹配的存活记录；零句柄、未知类型、失效句柄或类型不匹配返回空，不覆盖已有错误。它用于可失败的有效性查询，仍要求有效调用帧，并沿用记录借用期。需要此服务时声明 `LEPUS_ABI_CAP_RECORD_PROBE`。严格借用仍用 `lepus_abi_record_borrow`，后者对无效记录报告错误。

`lepus_abi_list_append_text` 将借用字节直接复制为一个独立的 `List<String>` 元素，保留零字节，不经过通用原生值封装。调用方须传入匹配的列表类型；运行时核对句柄、活动迭代借用和输入长度，完整构造元素后才追加。声明 `LEPUS_ABI_CAP_LIST_TEXT` 使用该服务，输入缓冲仍由调用方拥有。

`lepus_abi_list_numbers` 使用两个宿主数组接收数值：`int64_t bits[]` 保存整数或 IEEE-754 双精度位模式，`unsigned char kinds[]` 保存 `LepusAbiSlotInteger`／`LepusAbiSlotFloat`。两个指针同为空且容量为零时查询元素数；实际复制要求两个数组都足够大且不重叠。接口验证全部元素后才写入，拒绝文本、拥有值和聚合元素；没有活动元素视图时，读取保留原列表的紧凑数值布局。

`lepus_abi_list_from_numbers` 将独立宿主数组复制为拥有型列表；`kinds` 为空时全部按整数处理。bool、单字节 char、各宽度整数使用整数槽，float32 先扩展为 double。接口不自动进行目标元素类型转换，宿主应按声明的语言类型准备输入及解释输出。新列表沿用有界几何增长策略，完整构造后才发布句柄；交还语言或使用 `lepus_abi_record_release` 释放。两项服务需要 `LEPUS_ABI_CAP_LIST_NUMBERS`，没有新增列表类型或另一套集合注册表。

`lepus_abi_list_append_numbers` 将独立宿主数值数组批量追加到现有列表，保留列表身份、原有元素和存储布局。输入数组不得指向运行时借用视图或目标缓冲；活动迭代租约、元素视图、非数值元素及非法类别会被拒绝。接口先验证并预留容量，再写入全部数值；扩容沿现有容量逐次倍增。失败不改变原有元素和长度，使用同一个 `LEPUS_ABI_CAP_LIST_NUMBERS` 能力位。

`lepus_abi_record_make_textual` 为 C 记录附加默认文本协议，并可同时设置独立复制回调。`LepusAbiFormat` 先以空指针和零容量查询完整字节数，再写入调用方提供的有界缓冲；输出不含额外终止字节，允许空文本和内嵌零字节。回调不得抛异常、修改记录或调用语言代码，查询与写入期间内容应稳定。运行时拒绝不可表示的长度、回调失败和写入时增长的长度，错误沿原生调用路径传播。

使用此服务需要 `LEPUS_ABI_CAP_RECORD_TEXT`。同名类型首次登记后，销毁、复制和文本回调均不可改变；不能把已经创建的普通记录类型升级为另一套文本策略。创建失败仍由调用方销毁对象，成功后释放与快照沿用已有记录协议。C 宿主只传递对象指针、字节缓冲和函数指针。

输入项服务 `lepus_abi_input_token` 使用 `LEPUS_ABI_CAP_INPUT_TOKEN`，消费现有运行时输入游标并返回拥有型 String；EOF 返回零且不设置错误，可用位置接收器生成原有缺项诊断。成功后调用方释放字符串；分配失败可能已经消费输入。大数内核通过此服务读取输入，不另建 stdin 流或 C++ 宿主上下文。

CAS 的符号变换入口采用 C 帧和 C 拥有记录。表达式副本独立持有不可变根引用，子树可在父记录释放后存活；解析与运算仍在同一递归锁和进程级数值分配作用域内执行。公开回调只接收字节缓冲，不暴露 C++ AST 或智能指针。

集合的 63 个注册入口共用一份操作清单，以 C 帧借用参数位模式和种类，不再建立通用原生值参数列表。List、Map、Set 与迭代租约仍使用同一私有运行时存储及检查；私有内核的类型访问、回调、拥有值复制和清理协议不作为公开宿主 ABI。

聚合值封送可用 `lepus_abi_tracked_temporary` 将原始块登记到既有临时清理队列，需要 `LEPUS_ABI_CAP_TRACKED_TEMPORARY`。它沿用现有聚合返回和导出参数的生命周期，登记失败回收刚分配的块；提前 `lepus_abi_temporary_release` 会移除登记，防止地址复用后误释放。块内拥有字段仍须按语言布局另行复制／清理，不将登记解释为调用返回时立即销毁。

内置宿主演示现由 `source/abi/abi_demo.c` 提供 31 个纯 C 入口，历史 `demo_cpp_*` 名称继续兼容。类型、trait、继承与外部实现关系以普通 Lepus 声明文本保存，按完整名称检测后追加，避免未使用演示的程序改变类型编号；可空引用按标准 Option 的标签和八字节逻辑槽读取，不将逻辑地址强转为 C 指针。

## 生成的 C ABI 适配

标量外部调用可由 LLVM 直接生成。结构体、数组、引用、可空引用及同步回调采用生成的适配入口，由宿主编译器处理实际平台的 C 聚合调用约定。
这些入口接受 `LepusAbiFrame *`，通过 C 服务访问逻辑存储和调用语言函数值，再把原生结果复制到语言存储。
生成实现可使用 C++17 的私有资源管理；宿主接入仍使用 `lepus_abi.h`，不包含私有封送头。

初始化先检查声明的库符号及释放入口，再原子登记本程序的入口表。多个引用参数指向同一语言对象时共享封送副本，可写副本在调用结束时回写。
返回指针可能指向参数副本，因此复制返回值时保留参数存储；自定义拥有返回值在成功、回调失败和封送失败路径均按契约释放。
同步跳板只在当前调用、当前线程有效，调用结束后解除其语言函数值绑定。
