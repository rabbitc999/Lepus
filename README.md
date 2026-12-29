# Lepus 语言

<!-- LANGUAGE NAVIGATION -->
**English** · [简体中文](README.cn.md)
<!-- END LANGUAGE NAVIGATION -->

<img src="doc/images/lepus-logo.png" alt="Lepus 玉兔 Logo" width="120" align="right" />

Lepus 是一门静态类型语言，直接编译成原生可执行文件。赋值、传参和返回默认都会复制一份值；想让两处共享同一个东西，需要明确写出引用（`T &const` 只读，`T &mut` 可写）或者选择移动。语言里安全模式下没有指针，也不能做地址运算，所以不用操心空指针解引用和地址算术带来的问题。

Lepus 也没有垃圾回收器。一个值离开作用域时，它占用的资源会立刻释放，时机由编译器安排，不需要等回收器来收尾。名字有没有定义、类型对不对、引用能不能这样用、活得够不够久，全部在编译期检查；卫生宏在语义分析阶段展开，不会误抓外层的同名变量。

核心库 `std::core` 会自动加载，常用的字符串、列表、映射、集合、迭代器、文件与进程、网络和并发工具都在里面，编译器还会注入 `std::algorithms`。想看具体有哪些函数，可以翻[标准库概览](doc/en/07-stdlib-overview.md)或[库函数 API 参考](doc/library/README.md)。

## 先看一段代码

```lepus
struct Item { int64 value; };

fn main() {
    List<Item> items;
    Item item;
    item.value = 7;
    items.push(item);
    println("{}", items.len());
}
```

`Item` 放进 `items` 时复制了一份，所以之后改 `item` 不会影响列表里的那一份。`println` 来自自动加载的核心库，不用先写 `import`。想试更多写法，可以从[语言速览](doc/en/02-language-tour.md)的十四段小程序开始。

## 为什么叫 Lepus

Lepus 五个字母各对应一项语言特性，其中 C 和 L 大写

| 字母 | 英文含义 | 对应的语言特性 |
| --- | --- | --- |
| **C** | **Copy** | 值默认独立复制；需要共享时显式取引用或移动，行为不变时复制可以省掉 |
| **h** | **Hygienic** | 卫生宏不会意外捕获调用处的同名变量，形参的求值规则也写得很清楚 |
| **a** | **Any** | `Any` 保留值的具体类型，同时仍遵守所有权和引用来源规则 |
| **L** | **Lifetime** | 编译期检查引用来自哪里、能活多久；`unsafe` 和调用外部代码另有前提 |
| **i** | **Interface** | 泛型、trait 与具体类型匹配；能确定目标的调用可以静态分派或内联 |

命名由来和对应的验证入口见[名称与相关能力](doc/en/37-name-freeze.md)。

## 编译和运行

`lepus` 是统一的命令行入口，最常用的两个子命令是 `run` 和 `build`。

`run` 会把程序编译成带运行检查的原生机器码并立刻执行，适合边写边试。`build` 默认导出发布用的原生程序，关闭运行检查、交给 LLVM 做 O3 优化，产物可以直接交付。两者都从检查完的 AST 直接生成 LLVM IR，再由 LLVM 优化并生成目标机器码；老流程里的四元式生成、写盘和重读在正常运行与导出时不会走。

![Lepus 编译流程，源码、模块加载、解析、语义期宏展开、借用检查、已检查 AST 与 LLVM 构建](doc/images/lepus-compilation.png)

```sh
./lepus run example/samples/hello.lep
./lepus build example/samples/hello.lep --out build/hello
```

内置 LLVM 的编译器在进程内完成优化、机器码生成和 LLD 链接；外置 LLVM 版本使用 `library/llvm/` 里的工具链，或者用 `--llvm` 指定 clang。需要单独看 LLVM IR 时可以加 `--emit-llvm`。生成的程序不需要额外带 LLVM DLL，但程序自己用到的 C ABI 动态库仍要按链接方式一起交付。完整选项见 [LLVM 构建](doc/en/38-build.md)，分步操作见书稿[第 26 章 发布构建](doc/book/en/26-aot-export.md)。

![Lepus 发布构建流程，已检查 AST、LLVM IR、内置或外置 LLVM、目标链接与交付](doc/images/lepus-aot.png)

## 从源码构建

在仓库根目录运行一键构建脚本最省事

```sh
sh build.sh
```

它会依次生成内嵌资产、编译静态内置 LLVM 的编译器、在条件允许时打包 VSIX 和编译书稿，最后把产物汇总到 `dist/`。脚本内部会设置 `LEPUS_STATIC_LLVM=1`，不会下载或调用 HareParse。

如果想自己分步来，直接运行 `make` 编译，最后用 `sh check.sh` 跑一遍正常样例和错误样例

```sh
make
sh check.sh
```

`source/lepus_parser.cpp`、`source/lepus_parser.hpp`、`source/lepus_parser_user.h` 和 `source/lepus_main.cpp` 是 HareParse 生成的解析器与驱动代码，已随源码纳入版本管理，日常构建与 CI 不会重新生成。只有主动调整下面这些生成源时才需要手动执行 `sh gen.sh`，再把更新后的生成代码一并提交

- `source/lepus.gram` 和 `source/lepus_token.gram`（文法与词法声明）
- `source/lepus_semantics.cpp` 与 `source/semantics/*.cpp`（会被展开进 `lepus_parser.cpp`）
- `source/lepus_driver.cpp`（会被展开进 `lepus_main.cpp`）

`gen.sh` 不会下载或构建 HareParse，它会在仓库根目录 `./HareParse[.exe]` 和相邻的 `../HareParse/build/bin/` 找生成器，也可以直接用 `ENGINE=<路径>` 指定。生成的解析器文件统一放在 `source/`，对象文件和解析器静态库放在 `build/lepus-frontend/`。SQLite 和 miniz 按锁定版本在构建时下载，源码树里不保存副本，详见[在线构建依赖](doc/en/42-build-dependencies.md)。

## 常用命令

```sh
./lepus run example/samples/hello.lep   # 编译并运行
./lepus build example/samples/hello.lep --out build/hello  # 导出原生程序
./lepus new hello-lepus                 # 新建一个应用工程
./lepus help                            # 查看全部子命令
```

在 Windows 上这个程序叫 `Lepus.exe`；在 Git Bash 或 MSYS 里写 `./lepus` 就能找到它。工程可以用 `lepus.toml` 配置入口文件和运行方式，命令行参数优先

```toml
[lepus]
run = "run"
main = "src/main.lep"
```

`[lepus] main` 指定工程主文件。不传源文件时用它当入口，传了源文件就按单文件编译，不再看这个配置。更多子命令、选项和报错格式见[工具链使用](doc/en/09-toolchain.md)。

## 调试与报错

VS Code 通过 GDB/MI 调试带 DWARF 源码行和变量信息的原生程序，支持源码断点、继续、单步进入／越过／跳出，也能查看调用栈、参数、局部变量和表达式。开发调试保留符号并使用 O0；`--debug-optimized` 或 VS Code 的 `debugMode: "optimized"` 会保留 DWARF 并启用 O3／LTO，可以看到内联调用帧。见[构建调试](doc/en/43-native-debugging.md)。

语法错误会给出文件、行号、列号，回显出错那一行，并用波浪号标出出错的位置

```text
语法错误：example/samples-error/syntax_extern_impl_removed.lep 第 2 行第 8 列：期望 标识符 / 常量(const) / 可变(mut) / 新建(new) 等 17 个之一，实际是 实现(impl)
 2 | extern impl Value : Some = binding;
   |        ~~~~
```

波浪号的宽度就是出错那个词的长度；制表符按 4 列铺平，中文按 2 列算，列号不会错位。如果错误出在 `import` 引入的模块里，诊断会指向真正写错的那个文件，而不是展开后的主文件。报错里显示的是人看得懂的词（比如 `分号(;)`、`标识符`），不再露出 `SEMI`、`VARIABLE` 这类内部名字。语法诊断可以跟随显示语言（`LEPUS_LANG=zh|en` 或 `--lang`）；语义错误目前仍使用中文文案。

## 接下来看什么

| 文档 | 适合谁 | 讲什么 |
| --- | --- | --- |
| [文档入口](doc/en/README.md) | 所有人 | 按你想做什么跳转到对应文档 |
| [01 快速开始](doc/en/01-quickstart.md) | 第一次用的人 | 安装、第一个程序、常用命令 |
| [02 语言速览](doc/en/02-language-tour.md) | 有经验的开发者 | 十四段可运行片段快速看一遍语法 |
| [03 核心概念](doc/en/03-core-concepts.md) | 想深入理解的人 | 值语义、非空引用、没有 GC 的资源管理 |
| [04 语言参考](doc/en/04-language-reference.md) | 日常写代码的人 | 按主题查语法、语义和常见错误 |
| [05 交付安全](doc/en/05-delivery-security.md) | 需要对外交付的团队 | 交付形态、操作顺序、逆向成本与边界 |
| [06 跨平台部署](doc/en/06-deployment.md) | 做部署的人 | 桌面与嵌入式 Linux 部署、资源与边界 |
| [07 标准库概览](doc/en/07-stdlib-overview.md) | 想知道能用什么的人 | 核心库能力速查 |
| [库函数 API 参考](doc/library/README.md) | 查函数签名的人 | 声明、重载、参数、返回值、错误边界和示例 |
| [08 宿主集成与 C ABI](doc/en/08-host-integration.md) | 做集成的人 | `abi` 块、宿主胶水、类型映射、可空引用 |
| [09 工具链使用](doc/en/09-toolchain.md) | 每天用 `lepus` 的人 | 场景命令、选项、`lepus.toml`、调试 |
| [17 当前能力](doc/en/17-capabilities.md) | 评估与集成人员 | 已实现的能力、默认配置与平台边界 |
| [10 路线图](doc/en/10-roadmap.md) | 贡献者与长期用户 | 短中长期目标，以及明确不做的事 |

英文版在 [`doc/en/`](doc/en/README.md)，维护对应的功能说明；未提供完整译文的底层规格从英文入口链接中文版。中文版优先维护，中英文共有的代码片段保持一致。

配套资源

- [`example/samples/`](example/samples/) 放可运行的正式样例，期望输出在 [`example/expected/`](example/expected/)。
- [`example/samples-error/`](example/samples-error/) 放预期报错的样例，期望诊断在 [`example/expected-error/`](example/expected-error/)。
- [`doc/examples/`](doc/examples/) 放需要配套工程布局的示例，比如 ABI 和 SQLite。
- [完整语法参考（EBNF）](doc/14-grammar-ebnf.md) 是文法的权威形式。

## 仓库里有什么

```text
lepus/
├── source/                     编译器、运行时和标准库源码
│   ├── lepus.gram / lepus_token.gram   文法与词法声明
│   ├── lepus_semantics.cpp / semantics/  语义检查与降级
│   ├── ircode/                 四元式核心与共享运行时
│   ├── abi/ runtime_c/         宿主胶水与 C 运行时
│   ├── std/                    标准库模块（.lep）
│   ├── lsp/ editor/            原生语言服务与编辑器集成
│   ├── allocator/ console/ lztext/ json/ toml/   分配器与基础组件
│   └── generator/              生成独立编译器工程的入口
├── library/                    外部宿主与可选原生扩展
│   ├── llvm/                   LLVM 工具链准备脚本与许可
│   ├── ipage/                  模型与 SQL 适配
│   └── crypto/ desktop_gui/ xml/   可选原生模块
├── doc/                        使用文档、库 API 参考与中文书稿
│   ├── en/                     英文版文档与书稿
│   └── book/                   中文书稿（含 LaTeX 生成脚本）
├── example/                    样例、错误样例与示例工程
├── tests/                      回归与验收脚本
├── tools/                      构建、资产生成与打包脚本
├── gen.sh / build.sh / check.sh    手动再生成、一键构建与样例自检
└── Makefile / local.mk / features.mk   构建规则
```

## 当前边界

Lepus 只提供原生执行路径，没有解释器，也不再导出字节码；运行和导出都经过 LLVM 生成机器码。当前发行版的标准库由自动加载的 `std::core` 和编译器注入的 `std::algorithms` 组成，不提供任意精度整数、十进制大数或运行期反射。桌面端和受支持的嵌入式 Linux 宿主共用 `source/ircode/` 中的运行时核心，要求 C++17 和操作系统服务，不承诺裸机支持。类型、所有权和运行期规则由语言定义，宿主平台、导出目标与外部库要求需要另行核对；已实现能力、默认配置和平台限制见[能力说明](doc/en/17-capabilities.md)，版本号以 [`VERSION`](VERSION) 为准。

编译器前端由本仓库的 `source/lepus.gram` 经 [HareParse](https://github.com/rabbitc999/HareParse) 生成。[HareParse 仓库](https://github.com/rabbitc999/HareParse) 支持用 `--lang lepus` 生成 Lepus 源码解析器与分析报告 `RESULT.md`，常用模式包括 LL(1)、SLR(1)、LALR(1)、LR(1) 和 IELR(1)，分别通过 `--mode ll1`、`slr`、`lalr`、`lr1` 或 `ielr` 选择。本项目的编译器前端使用 C++17 输出目标和 IELR(1)，手动再生成的配置见 `gen.sh`。

## 许可证

MIT License，见 [LICENSE](LICENSE) 与 [NOTICE](NOTICE)；第三方组件保留各自的许可证与署名。