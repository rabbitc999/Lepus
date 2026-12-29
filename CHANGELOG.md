# Lepus 变更记录

<!-- LANGUAGE NAVIGATION -->
[English（中文原文）](CHANGELOG.md) · **简体中文**
<!-- END LANGUAGE NAVIGATION -->

版本号写在 [`VERSION`](VERSION) 里，格式 `MAJOR.MINOR.PATCH`。当前语言版本为 **1.0.0** 版本使用三段编号，不兼容变更升主版本，兼容功能新增升次版本，修复升补丁版本；所有变更均须记入本文件（改 [`tools/changelog_data.json`](tools/changelog_data.json) 后跑 `--build`），并同步更新 [`doc/21-semantics-frozen.md`](doc/21-semantics-frozen.md) 与 `AGENTS.md`。发行 VS Code 扩展包与编译器使用相同版本；历史开发基线采用三段 0.x.x 编号。较长的开发记录可拆为补丁版本分段，这些分段不重新标记历史二进制、测量结果或既有 tag；其余历史版本保留简要摘要。


## 1.0.0 — Lepus 首个正式版本

- match 区间模式采用 (a,b)/(a,=b)/(=a,b)/(=a,=b) 端点显式写法，端点前的 = 表示包含该端点；for-in 支持 a..b 与 a..=b 区间字面量；布尔区间判断 `x in (a,b)` 有四种写法，左侧只求值一次后做两次端点比较，可直接用于 if、while、assert 与 match 守卫，括号里也接受 a..b / a..=b 区间字面量；常量反向区间在编译期报错。
- 编译期注解采用 `@` 语法`@Borrow`、`@StaticSource`（返回值目标用保留名 `ret`）、`@OperatorDerive(接口)`、`@OperatorRight(接口)`、`@MoveOnly`、`@CopyOnly`、`@Native`、`@Export`；宏泛型结果来源使用保留名 `res`。原生 LSP 与 Python LSP 提供编译期注解补全，VS Code 高亮与之对应。
- VS Code 语义着色在首次打开时即正常刷新，模块限定宏支持着色、补全与悬停；构建目标选择与书稿保持一致。
- Linux 交叉编译目标覆盖 i686、ARMv7 硬浮点、RV32GC、RV64GC、MIPS32 小端和 MIPS64 小端，提供对应的运行时 SDK、目标汇编、原生对象校验和 VS Code 目标选择。
- 原生 LSP 支持代码块折叠；VS Code 同时支持嵌套花括号与宏指令块折叠。
- 只提供 LLVM 原生执行路径`run` 启用运行检查，`build` 关闭运行检查并生成发布产物；不包含解释器、字节码交付与百分号预处理。
- 支持泛型、闭包、卫生宏与所有权检查，提供扩展的 `for`、枚举载荷自动包装与借用契约。
- 宏展开期提供只读绑定 `$let`、宏外条件编译和构建标志简写 `$!A`；嵌套条件下常量作用域与构建标志初始化保持一致，支持编译期 f 字符串插值，花括号浮点格式默认精度为八位小数。第 22 章包含编译期试除法筛选素数的例程。
- 支持泛型的透明类型别名；标准库 `Result` 的失败变体为 `Fail`，`std::core` 提供 `StdResult<T>`；LSP 支持跨模块别名跳转、展开预览和限定枚举变体补全。
- 核心库 `std::core` 自动加载，提供 GUI、音频、XML 和密码学模块，以及统一 C ABI 与同步回调。
- 提供 VS Code 语言服务与 GDB 原生调试，配套双语教程、中文书稿与离线手册；LSP 并行前处理独立导入，在局部语法错误时保留未受影响的类型提示并定期清理非当天缓存；插值表达式支持语义着色和精确范围的定义链接；支持移动匹配的载荷转移、递归 Box 遍历与 Rc、Arc 等拥有句柄的安全解构。
- 提供 Windows x64 静态和外置 LLVM 构件、MSI 与 VSIX，以及 Ubuntu 22.04 x64 和 CentOS Stream 9 x64 安装包；Ubuntu 22.04 ARM64 包提供前端和 LSP。
- 标准库只保留核心库 `std::core`（惰性迭代器与并发原语已并入其中，无需 import）与编译器注入的 `std::algorithms`；不提供其余独立标准库模块（含 `std::thread`、`std::concurrency`、`std::clock`、`std::event`），不含 BigInteger/BigDecimal 内建类型、大数后端、CAS 及相关 ABI，也不含运行期与编译期反射能力。线程运行时默认启用，`std::core` 提供 `spawn`/`spawnWith` 任务、`channel` 有界通道、`Arc`/`Weak`/`Atomic`/`RwLock`/`Mutex` 共享状态、`Send`/`Sync` 标记与 `&arc` 等持有修饰符，`--no-threads` 可关闭线程执行；内嵌资产、样例、测试、库参考与中英文文档按该范围组织，第 21 章为并发教程。
- 使用 `trait` 关键字，trait 归属统一写作 `impl Trait for Type { ... }`，trait 支持抽象方法、默认方法、继承、关联类型与泛型，结构体/枚举不在声明处列出 trait；`impl` 实现块可直接提供方法体，覆盖多 trait 共享签名、缺失/多余成员、重复实现、同名异签名冲突、标记 trait 否定实现、trait 对象安全与 Send/Sync 显式实现优先级校验。