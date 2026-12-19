# 13 示例项目

<!-- LANGUAGE NAVIGATION -->
[English](en/13-projects.md) · **简体中文**
<!-- END LANGUAGE NAVIGATION -->

示例按功能列出源码位置、运行命令、验证入口与前置条件。

所有命令都**在仓库根目录**执行（Windows 上是 `Lepus.exe`，下面统一写 `lepus`）。

---

## 1. 一眼看全

| 示例 | 位置 | 演示什么 | 前置 |
| --- | --- | --- | --- |
| [海龟绘图](#31-海龟绘图-turtle_winapi) | [`doc/examples/turtle_winapi/`](examples/turtle_winapi/) | `abi` 块 + 动态库 + GDI 画布 | Windows + MinGW |
| [计算器（两种 AST）](#51-计算器两种-ast) | [`example/calculator/`](../example/calculator/) | 递归下降解析、值语义下的递归拥有 | 无 |
| [C ABI 配套示例](#55-c-abi-配套示例) | [`doc/examples/abi_buffers/`](examples/abi_buffers/)、[`abi_dynamic/`](examples/abi_dynamic/) | 静态缓冲与动态库两种绑定方式 | C 编译器 |
| [同步回调](../example/native-callbacks/README.md) | [`example/native-callbacks/`](../example/native-callbacks/) | LLVM 构建 下 C 调用 Lepus 函数值：具名函数、闭包、引用与重入 | C 编译器 |
| [编辑器语言服务器](#62-编辑器语言服务器与-vs-code-插件) | [`source/lsp/`](../source/lsp)、[`vscode/`](../vscode/) | 宏配对检查、语义高亮、真诊断 | 无 / VS Code |

---

## 2. 示例组织

应用示例演示完整程序；能力示例演示单个语言或标准库功能。各节列出运行方法、验证脚本和依赖条件。

---

## 3. 桌面绘图与游戏

桌面示例需要可用的交互桌面；无头验证方式见各示例说明。

<a id="31-海龟绘图-turtle_winapi"></a>

### 3.1 海龟绘图（turtle_winapi）F

**怎么跑**：

```powershell
python tests/lepus_desktop.py --turtle-only
Set-Location .\build\lepus-turtle-winapi
.\demo.exe            # 绘制 Koch 雪花；关窗退出
.\demo.exe close      # 绘制并保存后直接关闭（自动验收用）
```

程序在当前目录写出 `turtle.bmp`。

**边界**：需要 Windows 与可用的交互桌面；DLL 必须与 exe 同目录。
若 Lepus 声明、C 函数签名或调用约定不一致，属于 C ABI 边界错误——
背景见[宿主集成](08-host-integration.md)。

---

## 5. 语言与库能力示例

### 5.1 计算器（两种 AST）

**演示什么**：同一个表达式解释器（词法分析、递归下降解析、指令生成、栈机执行、
逐行错误报告）用**两种 AST 表示**各写一遍：扁平版 `List<Node>` + 子节点索引表，
嵌套版枚举载荷持有 `List<Expr>`。后者用来验证值语义下递归拥有局部变量的复制与清理。

**怎么跑**：

默认输入的 12 行里 7 行成功、5 行报应用错误（含除零、语法错误、未定义变量，
以及 `min(x, y, z)` 参数过多）。

### 5.2 模块编译

**怎么跑**：

**怎么验证**：`python tests/lepus_module_compilation.py`。
相关选项（`--separate-modules` / `--module-cache`）见[跨平台部署](06-deployment.md)。

### 5.3 C ABI 配套示例

**演示什么**：两种绑定姿势。[`abi_buffers/`](examples/abi_buffers/) 传静态缓冲，
[`abi_dynamic/`](examples/abi_dynamic/) 走运行期加载的动态库。两份都是 `native.c` + `demo.lep`
的小组合，适合当自己写绑定时对着抄的最小骨架。

**怎么验证**：`python tests/lepus_abi_values.py`。
类型映射与 `abi` 块语法见[宿主集成与 C ABI](08-host-integration.md)。

---

## 6. 工具链配套

### 6.1 嵌入式 Linux 宿主

在目标机器上用 `lepus build` 生成原生可执行文件，静态链接运行时，交付时只需二进制本身
（用了 `@Native` 外部库再带上动态库）。交叉编译、资源预算与执行边界见
[部署说明](06-deployment.md)及[书稿原生产物部署章节](book/26-发布构建.md)。

### 6.2 编辑器语言服务器与 VS Code 插件

**演示什么**：两条互补的路子。工具链自带的 `lepus lsp`（内嵌在编译器里，跑真前端，
给真实错误码与精确位置）负责完整前端；[`source/lsp/`](../source/lsp) 这个 C++17 小程序**不依赖编译器**，
离线检查 `$macro` / `$replace` / `$for` 的配对、参数、调用与嵌套，另给语义高亮。

**怎么跑**：

```sh
lepus lsp                      # 工具链自带
make -C lsp                    # 独立的宏编辑器语言服务器
```

VS Code 插件在 [`vscode/`](../vscode/)，语法高亮、补全、跳转与断点调试见其
[README](../vscode/README.md)。

**怎么验证**：`python tests/lepus_lsp_api.py`、`python tests/lepus_lsp_symbols.py`、
`python tests/lepus_native_lsp_parity.py`。

---

## 7. 回归入口速查

| 命令 | 覆盖 |
| --- | --- |
| `sh check.sh` | `example/samples/` 全部样例 + 预期输出比对 |
| `python tests/lepus_desktop.py [--turtle-only]` | 海龟绘图的 WinAPI 产物 |
| `python tests/lepus_recursive_ownership.py` | 计算器的两种 AST 表示 |
| `python tests/lepus_abi_values.py` | C ABI 配套示例 |

需要图形环境或数据库的检查属于专项回归：桌面绘图需要 Windows 与 MinGW，外部数据库示例需要对应服务和客户端库。

---

## 8. 下一步

| 你想 | 去哪 |
| --- | --- |
| 自己写一个能部署的程序 | [交付安全](05-delivery-security.md) → [跨平台部署](06-deployment.md) |
| 把 Lepus 接到 C/C++ 宿主 | [宿主集成与 C ABI](08-host-integration.md) |
| 跟着书从零学语言 | [《Lepus 程序设计语言》](book/README.md) |
| 查某个库函数 | [库函数参考](library/README.md) |
| 查命令行与工程配置 | [工具链使用](09-toolchain.md) |
