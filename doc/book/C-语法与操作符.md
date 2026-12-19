# 附录 C 语法与操作符

<!-- LANGUAGE NAVIGATION -->
[English](en/C-syntax-operators.md) · **简体中文**
<!-- END LANGUAGE NAVIGATION -->
> 当前发行版已移除本章示例中使用的若干标准库模块与大数/反射能力。示例仅作设计对照，需按[标准库概览](../07-stdlib-overview.md)改用保留模块后才能在当前编译器运行。


这一附录供读完入门章节后回查。先按想做的事情找写法，再回正文看完整例子；不需要把表格当作第一遍阅读的顺序。

## C.1 名字、字面量与基础类型

标识符区分大小写。// 注释到行尾，/* ... */ 注释一段。字符串使用双引号，char 使用单引号；转义包括 \n、\t、\" 和 \\。数字的具体类型既受后缀影响，也受所在位置的期望类型影响，见第 3 章。

| 类型 | 常见用途 |
| --- | --- |
| int8、int16、int32、int64 | 有符号整数，数字表示位宽 |
| uint8、uint16、uint32、uint64 | 无符号整数 |
| float32、float64 | 浮点数 |
| bool、char、void | 逻辑值、字符、无结果 |
| String | 拥有 UTF-8 字节的字符串 |

true 与 false 是布尔字面量。普通格式化可能将它们显示为 1、0；JSON 需要 true、false 时显式生成相应文字。

## C.2 声明、函数与类型形状

T name = value 声明有明确类型的变量，let name = value 推导类型，const T name = value 声明常量。顶层声明属于模块，块内声明属于所在作用域。`type Name = T;` 声明宿主不透明类型。`type alias Name<T> = T;` 声明透明别名，形参可省略。

| 写法 | 阅读方法 | 正文 |
| --- | --- | --- |
| int64 add(int64 a, int64 b) | 接收两个整数并返回整数 | 第 4 章 |
| fn add(int64 a, int64 b) -> int64 | 同一签名的返回类型后置形式 | 第 19 章 |
| static T create(...) | 类型级具名工厂，可用 return self | 第 6、18 章 |
| R fn(A, B) | 函数值类型 | 第 19 章 |
| T &mut、T &const、T & | 可变引用、只读引用、只读引用简写 | 第 8 章 |
| (A, B) 与 value[0] | 元组类型与按位置访问 | 本附录 |
| T values[2][3] | 两行三列定长数组 | 第 13 章 |
| T values[] = new[3] | 运行时长度数组 | 第 13 章 |

默认参数放在函数声明中，调用省略时使用默认值。普通变长尾参写 T... values；宏的 ...values 是语法捕获，不能与之混为一谈。main 返回 void，接收零参数或 List<String> 程序参数。

## C.3 操作符按用途查找

| 用途 | 操作符 |
| --- | --- |
| 算术 | +、-、*、/、% |
| 比较 | ==、!=、<、<=、>、>= |
| 逻辑与短路 | !、&&、\|\| |
| 位运算 | &、\|、^、~、<<、>> |
| 赋值 | =、+=、-=、*=、/=、%=、&=、\|=、^=、<<=、>>= |
| 自增与自减 | ++、-- |
| 成员与调用 | .、::、(...)、[...] |
| 所有权与传播 | move value、result? |
| 显式转换 | cast<T>(value)、(T)value |

优先级从高到低可按一元、乘除取模、加减、移位、关系、相等、位与、位异或、位或、逻辑与、逻辑或记忆。不确定时给表达式加括号。&& 与 || 短路，不是可重载的普通二元接口。

同一个完整表达式中，自增减目标不能再被其他操作读取或写入，例如 i = i++ 会被拒绝。复合赋值的目标位置只计算一次，a[index()] += 1 不会因此调用两次 index。

结构体的算术和比较通过 Add、Less 等 trait 实现。RightAdd 等 trait 处理显式反向操作，@OperatorRight(Add) 与 @OperatorDerive(Add) 控制推导，详见第 17、24 章及语言参考。不要按 C 的隐式规则猜枚举或结构体比较。

## C.4 循环、匹配与退出

if、elif、else 选择分支，else if 与 elif 等价。条件的圆括号可写可不写：`if cond { }`、`while cond { }`、`for x in src { }` 与对应的带括号写法等价，条件读到分支或循环体的左花括号为止。while cond 在每轮前检查条件；loop 直接开始下一轮，适合没有条件的重复，独立语句可省略分号。三段式 `for (int64 i = 0; i < n; i++)` 仍要求圆括号，把计数变量限定在循环内，continue 先执行更新段；三段可空，初始化和更新表达式支持逗号顺序执行。

for T value in sequence 通过迭代协议取值（写成 `for (T value in sequence)` 同样合法）。`a..b` 的上界不包含在内，`a..=b` 包含；match 区间写 `(a,b)`，端点前加 `=` 表示包含。布尔判断 `x in (a,b)` 系四种写法等价于把 x 求值一次后做两次端点比较（如 `a < x && x < b`），结果恒为 bool，可用于 if / while / assert 与 match 守卫；括号里也可以直接写区间字面量 `x in (1..=8)`。match 按枚举变体、常量、区间、接口具体类型或联合模式选择分支，通配写 _，需要保留值时可绑定变量。

break 与 continue 默认影响最近循环；break 另外支持 level 指定层数和 all 退出全部循环，continue 不提供层数标注。循环的 else 为未取得结果的路径提供值；带值退出与 yield 要按所在结构区分。return 总是针对当前函数，不能把块的 yield 当作函数返回。

下面把较少使用的控制表达式放在完整函数中，避免在初学函数时同时引入所有结构：

<!-- verify-book -->
```lepus
fn fromBlock() -> int64 {
    return
    {
        let mut local : int64 = 3;
        yield local;
    };
}

fn choose(bool first) -> int64 {
    return if (first)
    {
        yield 5;
    }
    else
    {
        yield 6;
    };
}

fn fromMatch(int64 item) -> int64 {
    return match (item)
    {
        0 => { yield 7; }
        _ => { yield 8; }
    };
}

fn fromLoop() -> int64 {
    return loop
    {
        yield 9;
    };
}

fn main() {
    println("{} {} {} {}", fromBlock(), choose(false), fromMatch(0), fromLoop());
}
```

```text
3 6 7 9
```

## C.5 更深的函数类型

掌握一层 R fn(A) 以后，再把 A 换成另一个函数类型。下面的例子不是常用 API 的推荐形状，而是用来练习从内向外读类型。

先看 level1 做 +1，level2 把 10 交给回调。接着 level3、level4、level5 逐层传递函数值。hello 最后把得到的 11 交给 finish；finish 读取 factor=2，输出 22。传递函数名本身不调用它，只有括号调用才执行。

<!-- verify-book -->
```lepus
fn level1(int64 value) -> int64 {
    return value + 1;
}

fn level2(int64 fn(int64) callback) -> int64 {
    return callback(10);
}

fn level3(int64 fn(int64 fn(int64)) callback) -> int64 {
    return callback(level1);
}

fn level4(int64 fn(int64 fn(int64 fn(int64))) callback) -> int64 {
    return callback(level2);
}

fn level5(int64 fn(int64 fn(int64 fn(int64 fn(int64)))) callback) -> int64 {
    return callback(level3);
}

fn hello(
    int64 fn(int64 fn(int64 fn(int64 fn(int64 fn(int64))))) pipeline,
    int64 fn(int64) finish) -> int64 {
    return finish(pipeline(level4));
}

fn main() {
    let mut factor : int64 = 2;
    fn finish(int64 value) -> int64 {
        return value * factor;
    }
    println("{}", hello(level5, finish));
}
```

```text
22
```

## C.6 泛型、trait 与匹配的组合

类型参数写在尖括号内，常量参数可以决定数组形状，约束说明所需接口，关联类型由实现提供。泛型闭包保留自己的捕获环境，特化不等于运行时替换函数。

Result<A,B> 的两个标签独立匹配。Ok(AType a) 筛选成功载荷的具体实现，Fail(E e) 筛选错误载荷；Fail(_) 不绑定剩余值。单载荷时支持 Fail::IoError(e)，解析唯一时也可写 IoError(e)。多载荷必须保留变体与括号内的类型标注，如 Failed(code, IoError e)。第 14 章介绍基本传播，第 17 章解释 trait 关系。

? 从成功分支取得值，否则按传播协议提前返回。具体错误可提升到已实现的 Error 接口，Option 和自定义 Try 仍需满足各自协议；载荷叫 Error 不代表外层一定处于 Fail。

## C.7 宏、注解与编译期注解

$macro ... -> 类别 { ... } 与 $replace 定义宏；调用带 $ 前缀。value、expr、ident、type、stmt、block、pattern 约束输入类别，-> expr、-> stmt、-> item、-> member 约束输出位置。<T:res> 从结果上下文推导，<U:b> 从实参静态类型推导。

$for、$if、$match、$regex 选择或重复模板；$elif 与 $else_if 是 $if 条件链中等价的后续分支命令，一条链中各分支各自用花括号包住。$fields 与 $member 静态生成字段操作，$compile_assert 与 $compile_error 报告编译时条件。完整例程及逐段解释见第 22 章。

编译期条件选择使用宏中的 $if (条件) { ... }、$elif (条件) { ... } 与 $else { ... }；普通源码中的 if 在运行期选择分支。模块使用 import 导入。

@annotation 声明注解，@Name 标注声明；@Reflect 选择运行期反射信息。@Borrow、@StaticSource、@Native、@Export、@MoveOnly 等编译期注解各有具体约束，`res`（宏推导来源）与 `ret`（契约目标）是各自上下文的保留名。

## C.8 不安全操作与宿主边界

unsafe 只允许使用指定的原始操作，不取消所有权与类型规则。address、rawSize、memcpy、memset 处理的地址、大小、对齐和存活范围需要逐项明确。原始指针不是能随意解引用的安全引用。

@Native("C", library, symbol) 声明 C ABI 入口。指针、句柄、字符串与结构体的表示必须按 ABI 约定准备，语言函数值不能直接当作机器函数指针。#export 为原生产物暴露接口，部署时仍需准备应用自己的动态库依赖。

完整限制见第 25、26、27 章。遇到具体签名时回到参考文档核对，不把某个平台验证过的动态库名称当作跨平台名称。

## C.9 简化写法与正文索引

这些写法依赖明确的名称或类型上下文，仍须通过同样的类型、所有权和借用检查。先看正文中的完整程序，再按这里的索引回查边界。

| 写法 | 适用条件与边界 | 正文 |
| --- | --- | --- |
| 导入后使用短名 | 函数、常量、接口、枚举、结构体等名称可以唯一确定；冲突时加限定名 | 第 11 章 |
| 省略函数类型实参 | 实参与可用上下文足以推断；类型声明仍写出必要参数 | 第 18 章 |
| Ok、Fail、Value、None 等短变体名 | 枚举上下文或候选能唯一确定，构造与匹配均适用 | 第 10、14 章 |
| 直接使用单载荷值 | 已知目标枚举，唯一匹配；覆盖初始化、赋值、实参和返回，歧义时写变体 | 第 10、14 章 |
| @Borrow(a,b) | 目标 a 保存来自 b 的借用；返回目标明确写保留名 ret，多来源使用列表；支持泛型和跨模块直接调用 | 第 24 章 |
| 三段式 for | 初始化可声明循环局部变量，continue 先执行更新，三个部分可空，初始化／更新表达式可用逗号顺序执行 | 第 5 章 |
| for 与 for-in 的 else | 循环变量在 else 中可见；空输入使用普通值默认值，无有效来源的引用禁止读取，借用元素的后备副本要求可复制 | 第 5 章 |
| 独立 loop 省略分号 | 普通语句、函数末尾和值块末尾均适用；作为表达式时仍按外层语句收尾 | 第 5 章 |
| 用循环收拢计数变量 | 可去掉只为计数变量限域的独立块；资源清理和借用寿命需要的作用域仍保留 | 第 5、9 章 |
| 目标与构建标志常量 | $system、$cpu 读取目标平台；-B 与 TOML build_option 定义布尔存在性，写成 $!名称 查询 | 第 22 章 |

实现预算、保守分析与平台边界集中在[附录 D](D-语言限制.md)。
