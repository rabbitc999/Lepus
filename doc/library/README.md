# 库函数 API 参考手册

<!-- LANGUAGE NAVIGATION -->
[English（中文原文）](README.md) · **简体中文**
<!-- END LANGUAGE NAVIGATION -->

采用 C/C++ 参考手册常见的组织方式：模块 → 类型 → 函数/重载，逐项列出声明、参数、返回值、行为、边界及调用形式。语法仍为 Lepus，不是 C++。

覆盖当前发行版自带的 `std::core`、`std`、`std::*`；编译器注入的算法和核心容器另有来源标记。`__` 前缀胶水是实现细节，不作为应用 API。底层 C++ 依赖库与宿主 C ABI 见[宿主集成](../08-host-integration.md)。

## 阅读约定

签名中 `static` 使用 `类型::方法`，实例方法使用 `对象.方法`。重载分别编号；泛型参数必须满足源码接口约束。`T`、`U`、`R` 等为类型参数，不能直接作为完整程序的具体类型。内建函数用等价调用签名表示，其参数检查由编译器完成。

参数为值时遵循值语义；`&const` 只读借用，`&mut` 可写借用。修改/释放资源会影响依赖它的借用；`&const` 不能调用 `drop`。显式释放统一使用 `value.drop();`，底层释放非幂等；编译器合并已知重复操作，释放后仍不能读取。

每项的“调用形式”展示如何排列参数，参数名代表调用者已准备的值，不能单独运行。模块页链接的 `.lep` 是带入口的完整参考代码；有输入、线程或外部服务条件时以示例说明为准。错误条件既包括库显式返回的 Option/Result，也包括断言、宿主检查和借用检查诊断。

## 模块目录

| 模块 | 内容 | 函数重载数 | 宏数 |
| --- | --- | ---: | ---: |
| [`std::core`](std-core.md) | 核心库 | 433 | 2 |
| [`std::algorithms`](std-algorithms.md) | 通用算法 | 28 | 0 |
| [`std::gui`](std-gui.md) | 桌面图形界面 | 206 | 0 |
| [`std::audio`](std-audio.md) | 音频播放 | 7 | 0 |
| [`std::xml`](std-xml.md) | XML 文档 | 8 | 0 |
| [`std::crypto`](std-crypto.md) | 密码学 | 4 | 0 |

## 查找与维护

[全部符号索引](symbols.md)按限定名排序，适合浏览器搜索；[API 清单](api-index.json)记录每个重载、源码和锚点。

参考页由 `python tools/library_reference.py` 根据声明和人工说明生成。`python tools/library_reference.py --check` 检查当前源码与入库页面是否一致；新增 API 后须同步补充行为、参数与示例。示例验证见 `python tests/lepus_library_reference.py`。

[类型与字段清单](symbol-index.json)记录类型分类、字段类型、说明及源码位置，供编辑器与文档共用。
