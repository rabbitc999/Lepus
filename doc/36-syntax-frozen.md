# 39 语法冻结清单

<!-- LANGUAGE NAVIGATION -->
[English（中文原文）](36-syntax-frozen.md) · **简体中文**
<!-- END LANGUAGE NAVIGATION -->

本页列**已经冻住、可以依赖**的源码写法，以及改语法时必须一起动的地方。
权威定义始终是 [`source/lepus.gram`](../source/lepus.gram) 与词法声明
[`source/lepus_token.gram`](../source/lepus_token.gram)；语义规则见[语义契约与兼容边界](21-semantics-frozen.md)，
逐条 EBNF 见[语法参考](14-grammar-ebnf.md)。三者冲突时以文法文件为准，本页只做冻结范围的索引与验收清单。

本版统一使用花括号宏块，旧版本的宏示例需要迁移。

## 1 "冻结"指什么

- **冻结**：已写进文法、样例、书稿与语言参考的写法，形状与含义不再变。已有程序不用改写就能继续编译；
  新增能力只能加在未被占用的位置（新关键字、新后缀、新指令），不重新解释已有 token。
- **不冻结**：诊断文案与列号细节（只保证码值与位置）、内部节点名与四元式文本、生成器内部临时名
  （`__temp_t<n>`、`__lepus_*`）、宏展开后的内部名字、优化后的指令序列。依赖这些的输出随时可能变。
- **分工**：本页管"字怎么拼、结构长什么样"；[21 语义契约](21-semantics-frozen.md) 管"值怎么流、什么时候释放"。

## 2 词法层

| 项目 | 冻结写法 | 位置 |
| --- | --- | --- |
| 标识符 | `[A-Za-z_][A-Za-z0-9_]*`，区分大小写，不支持 `$`（`$` 只属于宏调用名） | `%identifier` |
| 空白 | 空格、制表、`\r`、`\n`；不缩进敏感 | `%space` |
| 注释 | `// 行注释`、`/* 块注释 */`；注释与字符串里的文字不当作关键字 | `%trivia` |
| 十进制整数 | `[0-9]+`；超出 `int64` 报越界，唯一例外是紧跟在 `-` 之后的 `9223372036854775808` | `NUMBER` |
| 浮点 / 无符号 / 十六进制 / 二进制 | `1.5` / `1.5e3` / `1.5f` / `42u` / `0xFF` / `b1010` | `FLIT` `ULIT` `HEXLIT` `BINLIT` |
| 字符串 / 字符 | `"..."`（支持转义）、`'x'`；`f"..."` 在词法期归一化为插值标记 | `STRING` `CHRLIT` `FSTRING` |
| 泛型实参边界 | 源码写 `List<int64>`，词法后处理在类型实参处标记角括号 Token，保留原始源码位置 | `TYPE_ARGS_BEGIN` / `TYPE_ARGS_END` |

内部标记（`@annotation`、`@!macrobody`、`@!macroparse_*`、`@!<`、`__lepus_fstring`、`__typeTag`）
由预处理与归一化层产生，**不是**用户可以书写的语法。

## 3 关键字冻结表

关键字逐个登记为 `%token 名字 "字面量"`，共四组同步维护（文法、原生语言服务、`lepusdev` 补全、VS Code 高亮）。

| 组 | 词 |
| --- | --- |
| 内建类型 | `int8` `int16` `int32` `int64` `uint8` `uint16` `uint32` `uint64` `float32` `float64` `bool` `char` `void` |
| 字面量与通配 | `true` `false` `_` |
| 声明与修饰 | `let` `const` `mut` `static` `inline` `export` `copy` `move` |
| 类型定义 | `struct` `enum` `trait` `opcode` `impl` `type` |
| 模块 | `module` `import` |
| 控制流 | `if` `elif` `else` `while` `for` `in` `loop` `match` `break` `continue` `return` `yield` `defer` `scope` |
| 内存与资源 | `new` `drop` `unsafe` `cast` |
| 函数值 | `fn` |
| 编译期注解 | `@Native` `@Export` `@MoveOnly` `@CopyOnly` `@OperatorDerive(trait)` `@OperatorRight(trait)` |
| 生命周期契约 | `@Borrow` `@StaticSource` 保留名 `ret` | 写在函数声明前；保留名 `ret` 指返回值 |
| 宏语法词 | `$macro` `$replace` `$match` `$else` `$elif` `$else_if` `$regex` `$for` `$while` `$loop` `$break` `$continue` `$let` `$set` `$if` `$implement`，匹配类别 `is` `expr` `ident` `type` `block` `stmt` `pattern`；宏泛型推导来源保留名 `res` |

约定：

- `let` 是**唯一**的类型推导声明关键字；`auto` 不是关键字，按普通标识符处理。
- 分配统一使用 `new`，`heap` 不再是关键字；`_` 只作匹配兜底与占位，不参与命名。
- 宏调用名保留 `$` 前缀，名称允许 ASCII 大小写字母及下划线开头，后续还可包含数字，区分大小写；`$Macro` 与 `$macro_name` 都是合法的宏调用名。
- `is` 与匹配类别词用于宏的类别检查，类别也可标注在宏形参上；`type` 同时用于宿主类型与关联类型声明。宏语法详见[字面量、运算符与宏](25-literals-operators-macros.md)。

## 4 标点与优先级

运算符优先级由 `%left` / `%right` 的**声明顺序**决定（先声明先结合），可书写运算符从低到高：

```text
||  &&  |   ^   &   == !=   < <= > >=   << >>   + -   * / %   ~   !
```

`%left AT ANNOTATION` / `%left LPAREN` / `%left LBRACKET LBRACE` 这几条只用于消解归约冲突，
不是用户可以书写的优先级；注解 `@名字` 与括号、字面量的位置由产生式约束。

其余冻结的记号：`++` `--` `=` `+=` `-=` `*=` `/=` `%=` `&=` `|=` `^=` `<<=` `>>=` `->` `...` `..` `.`
`::` `=>` `?` `(` `)` `{` `}` `[` `]` `;` `,` `:`。

- `->` 用于指针成员访问；普通成员访问使用 `.`。函数类型与匿名函数的显式返回类型写在 `fn` 前。
- `...` 用于变长形参、函数类型参数与宏参数片段；`..` 只在宏参数里作变长片段标记，两者不能互换。
- `?` 是**后缀**传播运算符，必须紧跟表达式，不能前置。
- `::` 用于模块与类型限定（`Result<int32, int32>::Ok`、`std::core::String`）。

## 5 冻住的结构形状

| 结构 | 冻结写法 | 备注 |
| --- | --- | --- |
| 入口 | `fn main()`，可无参或接收 `List<String>` | 返回类型必须是 `void`；LLVM 构建 动态库可省略入口 |
| 模块与导入 | `module 名字;` / `import 模块::名字;` | 每条独立一行 |
| 结构体 | `struct 名字 { … }`，尾分号可选 | 定义时写 `struct`，引用类型时只写名字；声明处只写字段，方法写在 `impl` 块中 |
| 枚举 | `enum 名字 { 变体, 变体(类型) }` | 带载荷变体用括号 |
| trait | `trait 名字 { 函数声明; }`，可 `: 基 trait` | 字段声明被拒绝；成员为抽象方法、默认方法与关联类型声明 |
| 固有实现 | `impl 类型 { 成员 }` | 只含固有方法、静态方法、构造器与关联类型 |
| trait 实现 | `impl trait for 类型 { 成员 }` / `impl !trait for 类型 {}` | 肯定实现必须补齐全部必需方法；否定实现仅用于标记 trait 且块为空 |
| 不透明对象 | `opcode 名字 { new = 模块符号; }` | `@MoveOnly` 写在 `opcode` 前 |
| 透明类型别名 | `type alias 名称<T> = 类型;` | 模块层声明，泛型参数可省略 |
| 宿主类型 / 函数 | `type 名字 = 类型;` / `fn 名字(形参) -> 返回类型 ;` | 只有声明，没有函数体 |
| C ABI 导入 | `@Native("C", "库", "符号") fn 名字(形参) -> 返回类型 ;` | 可选释放函数写为 `["释放符号"]`，数组另需长度形参 |
| C ABI 导出 | `@Export("符号") fn 名字(形参) -> 返回类型 { … }` | 构建命令指定输出库 |
| 宿主实现绑定 | `impl 类型 : trait = 符号;` | 宿主实现登记 |
| 并发持有修饰符 | `T &arc` / `T &weak` / `T &atom` / `T &rwlock` | 后置持有修饰符，等价于 `Arc` / `Weak` / `Atomic` / `RwLock`，可链式组合；不能包裹借用，`&weak` 只能在最外层 |
| 函数 | `fn 名字(形参) -> 返回类型 { … }`，可 `inline` 或 `export` | 运算符重载写 `返回类型 operator+(左, 右) { … }` |
| 函数（fn 前缀） | `fn 名字(形参) -> 返回类型 { … }`、`fn 名字(形参) { … }`（返回 `void`） | 与前置写法等价；泛型写 `fn 名字<T>(形参) -> 返回类型`，返回闭包写 `-> (T fn(T v))`、`-> fn(T v) -> T` 或 `-> (fn(T v) -> T)`。后置函数类型只在返回类型位置（括号可加可不加），后置写法的形参名会被擦掉；`fn` 后直接跟 `(` 是 lambda |
| 全局变量 | `类型 名字;` / `类型 名字 = 表达式;` | 顶层、不在函数内 |
| 局部声明 | `let 名字 = 表达式;`、`类型 名字 = 表达式;`、`let (a, b) = 表达式;` | 解构只能用 `let (...)` |
| 具名函数 | `fn 名字(形参) -> 返回类型 { … }`，可与 `let` 声明同处语句位置 | 返回类型是参数与函数体的类型锚点 |

旧关键字 `interface` 以及 `struct` / `enum` 声明处的 `: trait` 列表只保留迁移诊断，不再作为可书写语法；请分别使用 `trait` 与 `impl Trait for Type { ... }`。
| 引用 | `T&`（只读）、`T &const`、`T &mut` | 引用非空；`Option<T &>` 表示可能没有 |
| 数组 | 局部拥有数组与形参均可用 `T[] a` / `T a[]`（运行时长度）；定长声明用 `T a[N]` / `T a[N, M]` / `T a[N][M]` | 运行时局部数组必须初始化，可用 `new[n]` 或独立的数组值；固定维度为编译期正整数；全局拥有数组声明使用 `T a[]` |
| 函数类型 | `返回类型 fn(参数类型)` | 可包含文法允许的形参声明；调用签名按参数类型匹配 |
| 语句 | 块、`if/elif/else`、`while`、`loop`、`for x in 源`（圆括号可选）、`match`、`return`、`break`、`continue`、`yield`、`defer`、`scope(exit)`、表达式语句 | 表达式语句必须以 `;` 结束 |
| 循环退出 | `break;` / `break 标签;` / `yield 值;` | 退出最近循环、具名循环或产出表达式的值 |
| 堆分配 | `new T` / `new T(实参)` / `new[n]` | 单对象写出类型；数组元素类型由声明或赋值目标推导 |
| 集合字面量 | `[a, b]`（List）、`{a, b}`（Set）、`{k: v}`（Map） | 空 `[]` / `{}` 需要上下文 |
| match 分支 | `模式 => { … }`，`_` 兜底，`|` 连接备选模式 | 不穿透、不写 `break` |
| 值表达式 | `if` / `match` / `loop` / 块可作表达式，用 `yield` 出值 | `yield (a, b);` 产生元组 |
| 宏定义 | `$macro 名字(组…) -> { ... }` | 参数组分 `()` `[]` `{}` 三种，组内可写变长片段；内部宏体标记由工具链生成 |
| 编译期指令 | `@OperatorDerive(Add)`、`@OperatorRight(Add)` | 写在类型声明前 |
| 生命周期契约 | `@Borrow(out, in)`、`@Borrow(out, [in1, in2, in3])`、`@StaticSource(a)`、`@Borrow(ret, [a, b])` | 写在函数声明前，可连写多条；名字指本函数的形参与局部变量 |

## 6 改语法时必须同步的地方

按顺序做完，缺一项门禁就会红：

1. 改 `source/lepus_token.gram`（词法）或 `source/lepus.gram`（产生式），语义动作只调用语义层。
2. 重新生成解析器并重建编译器：
   ```sh
   ENGINE=/g/Desktop/HareParse/build/bin/HareParse.exe sh gen.sh
   make -j4
   ```
   只改 `lepus_semantics.cpp` 而跳过 `gen.sh`，用的仍是旧解析器快照，改动不生效。
3. 重建 EBNF 附录：`python tools/export_lepus_ebnf.py`（`--check` 只比对）。
4. 关键字四路同步：`python tools/check_keywords.py`（文法、原生语言服务、`lepusdev` 补全、VS Code 高亮）。
5. 编辑器侧：`vscode/syntaxes/lepus.tmLanguage.json`、`vscode/src/macros.js`、语言服务的悬停与诊断。
6. 样例与期望：`example/samples/`、`example/samples-error/` 及对应 `expected/`、`expected-error/`；
   关键字长度变化会移动诊断列号，期望文件要按实际输出更新。
7. 文档：本页与[语言参考](04-language-reference.md)、[语法参考](14-grammar-ebnf.md)、书稿对应章节、
   `tools/changelog_data.json`（再 `python tools/changelog.py --build`）、`VERSION` 与各处版本号。
8. 门禁：`sh check.sh`（样例与泄漏文案）、`sh ci.sh`（快速）/ `sh ci.sh --full`（发版）。

## 8 核对命令

```sh
python tools/export_lepus_ebnf.py --check   # EBNF 附录与文法一致
python tools/check_keywords.py              # 关键字四处一致
python tools/check_doc_links.py             # 文档相对链接完整
python tools/changelog.py --check           # CHANGELOG 与 JSON / VERSION 对齐
sh check.sh                                 # 样例输出与错误位置
```

## 9 不在这份清单里的东西

- 诊断码的含义与归类见[错误速查](book/A-常见错误速查.md)与[编译器安全](34-compiler-safety.md)；
  文案措辞不冻结。
- 标准库 API、模块划分与重载集合见 [API 索引](library/README.md)，属于库契约，不是语法契约。
- 普通 run／build 从检查后的 AST 直接生成 LLVM 代码，优化由 LLVM 执行；四元式保留独立导出与兼容输入。执行路径见[执行方式与部署边界](26-execution-delivery.md)，内部指令数量与临时名不属于源码语法契约。
