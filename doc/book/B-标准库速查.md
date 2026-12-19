# 附录 B 标准库速查

<!-- LANGUAGE NAVIGATION -->
[English](en/B-standard-library.md) · **简体中文**
<!-- END LANGUAGE NAVIGATION -->

当前发行版只保留核心库 `std::core`（迭代器已并入其中）与编译器注入的 `std::algorithms`。查库时从要处理的数据和希望得到的结果出发，再核对模块名、签名、失败约定和资源归属。完整声明见[库函数 API 参考](../library/README.md)。

## B.1 先看一个例子

<!-- verify-book -->
```lepus
fn main() {
    let mut sum : int64 = 0;
    for (int64 v in intIter(1, 5))
    {
        sum += v;
    }
    println("sum={}", sum);
}
```

`intIter(1, 5)` 产生 1、2、3、4，循环归约得到 10。惰性迭代器已并入 `std::core`，无需 import；模块可用不等于自动执行业务操作。

## B.2 核心模块 `std::core`（不用 import）

| 能力 | 用法 |
| --- | --- |
| 输出 | `println(fmt, …)`、`format(fmt, …)` |
| 断言 | `assert(cond)` |
| 取长度 | `len(x)`（字符串 / 容器） |
| 字符串 | `std::core::String` |
| 容器 | `List<T>`、`Map<K, V>`、`Set<T>`、`Pair<K, V>` |
| 可选值与错误 | `Option<T>`、`Result<T, E>`；文本错误使用 `MessageError` |
| 类型擦除盒子 | `Any`（第 13 章的运行期多态） |
| 输入 | `inputInt()`、`inputUInt()`、`inputFloat()`、`inputBool()`、`inputChar()` |
| 惰性迭代器 | `Iter<T>`、`intIter`、`map` / `filter` / `collect` 链、`IterNext<T>` |
| 并发与任务 | `spawn` / `spawnWith`、`channel`、`Arc` / `Weak` / `Atomic` / `RwLock` / `Mutex`、`Send` / `Sync` |

本发行版不含任意精度整数、十进制大数和反射能力；并发原语位于 `std::core`，不再提供独立的 `std::thread` / `std::concurrency` / `std::clock` / `std::event` 模块。详见第 21 章与[任务、通道与共享状态](../30-thread-concurrency.md)。

## B.3 保留模块速查

| 模块 | 能干什么 |
| --- | --- |
| [`std::algorithms`](../library/std-algorithms.md) | 排序、查找、折叠、映射、过滤、计数和聚合；回调遵循函数值的借用与生命周期规则 |

迭代器适配器（`map` / `filter` / `collect` 等）现在是 `std::core` 的一部分，无需 import。

## B.4 三条容易踩的约定

**一、资源按类型的生命周期管理。** 拥有型对象按 `Drop` 约定自动释放，提前释放使用类型提供的接口。独占资源不能随意复制；转移所有权写 `move value`。

**二、字节与码点分清。** `String` 的长度和切片端点按字节计算，切片可以截取多字节编码的一部分；普通字符串下标要求 UTF-8 字符边界。按 Unicode 码点处理时使用 String 的显式码点接口。

**三、模块可用性取决于构建配置。** 宿主服务、链接资产和外部库按目标平台准备。详见 [LLVM 构建参考](../38-build.md)。

## B.5 细节去哪儿查

| 你想查 | 去哪 |
| --- | --- |
| 某个函数的确切签名、默认值、返回与错误 | [库函数 API 参考](../library/README.md) 与[全部函数索引](../library/symbols.md) |
| 按能力域通读一遍标准库 | [07 标准库概览](../07-stdlib-overview.md) |
| 标准库源码（每个模块头部都有能力说明） | [`source/std/`](../../source/std) 下的 `source/std/<名字>.lep` |
| 宿主侧 C ABI 服务与适配 | [`source/abi/`](../../source/abi) 下按功能组织的 `abi_*` 服务及集合适配 |
| 可直接运行的标准库样例 | [`example/samples/`](../../example/samples/) |

## B.6 组合与验证

选择模块后检查输入类型、返回的 Result／Option、资源关闭及目标平台条件。先运行最小正常例程，再验证一个失败路径；跨模块组合时重新检查所有权与借用关系。接口错误匹配见[第 14 章](14-错误处理.md)。
