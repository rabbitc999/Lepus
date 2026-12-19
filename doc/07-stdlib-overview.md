# 07 标准库概览

<!-- LANGUAGE NAVIGATION -->
[English](en/07-stdlib-overview.md) · **简体中文**
<!-- END LANGUAGE NAVIGATION -->

当前发行版只保留核心库 `std::core`，迭代器已并入其中；编译器注入的 `std::algorithms` 按文档约定使用。逐项查询函数的声明、参数、默认值、返回值、错误边界和完整程序，见 [库函数 API 参考](library/README.md) 与 [全部函数索引](library/symbols.md)。

`std::core` 自动加载，无需 import；显式写 `import std::core;` 也有效。编译器注入的 `std::algorithms` 同样无需导入源文件。其余标准库模块均不随本发行版提供。

标准库失败返回统一使用 `Result<T, Error>`，文本错误以 `MessageError::from(text)` 构造后装入 Error。自定义 `Result<T, E>` 仍可保留具体 E；当 E 实现 Error 时，`?` 支持向返回 `Result<U, Error>` 的函数传播。

```lepus
fn main() {
    let values = intIter(1, 5).map((int64 x) => x * 2).collect();
    println("{}", values.len());
}
```

---

## 1. 核心模块 `std::core`（自动加载）

可以直接写 `String`、`List<T>`，也可以写 `std::core::String`、`std::core::List<T>`。显式写 `import std::core;` 也是有效的。

| 能力 | 例子 |
| --- | --- |
| 输出与格式化 | `println(fmt, …)`、`format(fmt, …)` |
| 断言 | `assert(cond)` |
| 长度 | `len(x)`（字符串 / 容器） |
| 字符串 | `std::core::String`，下标与切片按 UTF-8 字节 |
| 容器 | `List<T>`、`Map<K,V>`、`Set<T>` |
| 类型擦除盒子 | `std::core::Any`（运行期多态用） |
| 资源句柄 | `File`、`Process` 由宿主胶水提供 |
| 惰性迭代器 | `Iter<T>`、`intIter`、`map` / `filter` / `collect` 链、`IterNext<T>` |
| 并发与任务 | `spawn` / `spawnWith`、`channel`、`Arc` / `Weak` / `Atomic` / `RwLock` / `Mutex`、`Send` / `Sync` |

本发行版不含任意精度整数、十进制大数和反射能力；并发原语位于 `std::core`，不再提供独立的 `std::thread` / `std::concurrency` / `std::clock` / `std::event` 模块。详见[任务、通道与共享状态](30-thread-concurrency.md)。

---

## 2. 保留模块

| 模块 | 内容 |
| --- | --- |
| `std::core` | 自动加载的字符串、容器、格式化、断言、核心资源句柄与惰性迭代器 |
| `std::algorithms` | 编译器注入的 `foldValue`、`sortValue`、`zipValue` 等通用算法 |

迭代器适配器（`map` / `filter` / `collect` 等）现在是 `std::core` 的一部分，无需 import。`Iter` 的点调用由编译器转成同名自由函数，例如 `cursor.map(mapper)` 等价于 `map(cursor, mapper)`。

---

## 3. 使用约定

**按资源类型管理生命周期。** 文件、进程句柄遵守各自关闭协议，可显式关闭或由类型的作用域清理处理。

**除核心 `std::core` 和注入的 `std::algorithms` 外，没有其它标准库模块。**

模块能力由目标宿主提供的胶水、系统库及实际构建配置决定。嵌入式 Linux 使用普通 Linux 宿主，不额外设置模块禁用模式。详见[部署说明](06-deployment.md)。

---

## 4. 完整 API 去哪查

- [`source/std/`](../source/std) —— 保留模块源码，`source/std/<名字>.lep`
- [`source/abi/`](../source/abi) —— 宿主侧 C ABI 服务及必要的 C++ 适配；`aot_modules.inc` 组织 LLVM 构建按需绑定
- [`example/samples/`](../example/samples/) —— 按特性组织的可运行样例
- [`doc/library/`](library/README.md) —— 按模块分页的库函数参考

---

## 5. 下一步

| 你想 | 去哪 |
| --- | --- |
| 让 Lepus 调你的 C/C++ 代码 | [宿主集成与 C ABI](08-host-integration.md) |
| 查标准库之外的能力边界 | [语言参考](04-language-reference.md) |
| 看某个特性的可运行样例 | [`example/samples/`](../example/samples/) |
