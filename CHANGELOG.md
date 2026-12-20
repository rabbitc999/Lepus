# Lepus 变更记录

<!-- LANGUAGE NAVIGATION -->
[English（中文原文）](CHANGELOG.md) · **简体中文**
<!-- END LANGUAGE NAVIGATION -->

版本号写在 [`VERSION`](VERSION) 里，格式 `MAJOR.MINOR.PATCH`。当前语言版本为 **1.0.1**：版本使用三段编号，不兼容变更升主版本，兼容功能新增升次版本，修复升补丁版本；所有变更均须记入本文件（改 [`tools/changelog_data.json`](tools/changelog_data.json) 后跑 `--build`），并同步更新 [`doc/21-semantics-frozen.md`](doc/21-semantics-frozen.md) 与 `AGENTS.md`。发行 VS Code 扩展包与编译器使用相同版本；历史开发基线采用三段 0.x.x 编号。较长的开发记录可拆为补丁版本分段，这些分段不重新标记历史二进制、测量结果或既有 tag；其余历史版本保留简要摘要。


## 1.0.1 — 编译器构建与门禁修正

- 清理编译器与运行时的未引用死代码，保持 LLVM 原生构建与运行时行为不变。
- 修复 CI 门禁：重新生成库参考文档中的源码行号，并将新增的 arc、atom、cell、rwlock、trait、weak 关键字同步到 Python 补全、原生语言服务、编辑器高亮和书稿高亮。
- 发布 Windows x64 静态内置 LLVM 与外置 LLVM 编译器版本。


## 1.0.0 — Lepus 首个正式版本

- match 区间模式改为 (a,b)/(a,=b)/(=a,b)/(=a,=b) 端点显式写法（端点前的 = 表示包含该端点），for-in 支持 a..b 与 a..=b 区间字面量；新增布尔区间判断 `x in (a,b)` 系四种写法，等价于把左侧求值一次后做两次端点比较，可直接用于 if、while、assert 与 match 守卫，括号里也接受 a..b / a..=b 区间字面量；常量反向区间在编译期报错。同步文档与书稿。
- 编译器指令统一为编译期注解：`#borrow`/`#static`/`#ret` 改为 `@Borrow`/`@StaticSource`（返回值目标用保留名 `ret`），`#No<接口>Replace`/`#NoRight<接口>` 改为 `@OperatorDerive(接口)`/`@OperatorRight(接口)`，`#NonCopyable` 改为 `@MoveOnly`，形参 `#MoveOnly`/`#CopyOnly` 改为 `@MoveOnly`/`@CopyOnly`，`#abi`/`#export` 改为 `@Native`/`@Export`，宏泛型结果来源 `T:#res` 改为 `T:res`（`res` 在宏定义内为保留名）。旧 `#` 指令语法不再支持；原生 LSP 与 Python LSP 提供编译期注解补全，VS Code 高亮同步更新。
- 修复 VS Code 首次打开时的语义着色刷新，完善模块限定宏的着色、补全和悬停，并同步构建目标选择与书稿。
- 扩展 Linux 交叉编译目标至 i686、ARMv7 硬浮点、RV32GC、RV64GC、MIPS32 小端和 MIPS64 小端，同步运行时 SDK、目标汇编、原生对象校验和 VS Code 目标选择。
- 原生 LSP 新增代码块折叠，VSCode 同时支持嵌套花括号与宏指令块折叠。
- 统一使用 LLVM 原生执行。`run` 默认启用运行检查，`build` 默认关闭运行检查并生成发布产物。移除旧解释执行、字节码交付和百分号预处理。
- 完善泛型、闭包、卫生宏与所有权检查，扩展 `for`、枚举载荷自动包装和借用契约。
- 增加宏展开期只读绑定 `$let`、宏外条件编译和构建标志简写 `$!A`。修复嵌套条件下常量作用域与构建标志初始化，支持编译期 f 字符串插值，统一花括号浮点格式的默认精度为八位小数，并更新样例和书稿。第 22 章新增编译期试除法筛选素数的例程。
- 增加支持泛型的透明类型别名，标准库 `Result` 的失败变体命名为 `Fail`。`std::core` 提供 `StdResult<T>`。LSP 支持跨模块别名跳转、展开预览和限定枚举变体补全。
- 核心标准库统一为自动加载的 `std::core`。新增 GUI、音频、XML 和密码学模块，完善统一 C ABI 与同步回调。
- 完善 VS Code 语言服务和 GDB 原生调试，同步双语教程、中文书稿与离线手册。LSP 并行前处理独立导入，在小改动造成语法错误时恢复未受影响的类型提示，并定期清理非当天缓存。 插值表达式内支持语义着色和精确范围的定义链接。修复移动匹配的载荷转移，支持递归 Box 遍历与 Rc、Arc 等拥有句柄的安全解构。
- 发布 Windows x64 静态和外置 LLVM 构件、MSI 与 VSIX，以及 Ubuntu 22.04 x64 和 CentOS Stream 9 x64 安装包。Ubuntu 22.04 ARM64 包提供前端和 LSP。
- 发行版裁剪：标准库只保留核心库 `std::core`（惰性迭代器与并发原语已并入其中，无需 import）与编译器注入的 `std::algorithms`；移除其余独立标准库模块（含 `std::thread`、`std::concurrency`、`std::clock`、`std::event`）。移除 BigInteger/BigDecimal 内建类型及大数后端、CAS 与相关 ABI；移除运行期与编译期反射能力。线程运行时保留并默认启用，`std::core` 提供 `spawn`/`spawnWith` 任务、`channel` 有界通道、`Arc`/`Weak`/`Atomic`/`RwLock`/`Mutex` 共享状态、`Send`/`Sync` 标记与 `&arc` 等持有修饰符；`--no-threads` 可关闭线程执行。同步清理内嵌资产、样例、测试、库参考与中英文文档，并恢复第 21 章并发教程。
- 将 `interface` 关键字改名为 `trait`，并把 trait 归属统一收口到 `impl Trait for Type { ... }`：trait 支持抽象方法、默认方法、继承、关联类型与泛型，结构体/枚举不再在声明处列出 trait（旧写法与旧 `interface` 关键字给出专用迁移诊断）；`impl` 实现块可直接提供方法体，补齐多 trait 共享签名、缺失/多余成员、重复实现、同名异签名冲突、标记 trait 否定实现、trait 对象安全与 Send/Sync 显式实现优先级校验，并同步迁移样例、错误期望、测试、书稿、库参考与文档。
