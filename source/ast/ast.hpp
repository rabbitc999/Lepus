#include "../../source/allocator/lepus_allocator.hpp"
/**
 * @file ast.hpp
 * @brief 简单 AST 构建：常用类型 / 运算符 / 数组（带 meta）/ 可空引用 / 复合类型 /
 *        简单泛型 / lambda / 带载荷枚举 / 字符串，并生成四元式与 `.data` 文件。
 *
 * 定位：`library/transfer` 与 `source/ircode` 吃的都是**四元式**；本模块站在更上层，
 * 提供"用 C++ 代码搭一棵 AST，然后把它落成四元式 + 数据文件"的最小前端。
 * 只依赖 C++17 标准库。
 *
 * 复合类型（struct）还可以**定义方法**并**重载运算符**：
 *
 * ```cpp
 * auto vec = Type::structOf("Vec", {{"x", Type::f64()}, {"y", Type::f64()}});
 * program.addMethod("Vec", method("add", {"other"}, Type::i64(),
 *                                Node::block({ Node::ret(Node::binary("+", ...)) })));
 * program.addOperator("Vec", "+", "add");        // `a + b` 脱糖成 `a.add(b)`
 * ```
 *
 * 生成的四元式里，方法就是一个普通函数 `label`（名字是 `Vec.add`），隐式形参 `self`
 * 由调用方先 `param` 进来；运算符重载在生成期就完成脱糖，四元式层面看不到区别。
 *
 * **数组与结构体降级成"基址 + 偏移"**：生成的四元式里没有 `idx` / `field` 这类伪指令，
 * 复合值统一是 `i64` 句柄，数据区按"每个槽位 8 字节"扁平铺开：
 *
 * ```text
 * obj.field      →  t = obj + 字段序号×8
 * arr[index]     →  t1 = index * 8;  t = arr + t1
 * ```
 *
 * 成员与下标都只是标量乘加；真实布局与 meta（`count=` / `align=`）写在 `.data` 里。
 */

#ifndef PARSE_ENGINE_AST_HPP
#define PARSE_ENGINE_AST_HPP

#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace ast
{

struct Type;
using TypePtr = std::shared_ptr<Type>;

/**
 * @brief 已检查声明的源码位置与用户类型名，只供原生调试描述使用。
 */
struct DeclarationSource
{
    Memory::String file, typeName, storage;
    std::size_t line = 0, column = 0;
    bool readOnly = false;
};
/**
 * @brief 单个编译期宏展开的调用、定义及父展开，仅供原生调试使用。
 */
struct MacroDebugFrame
{
    std::int64_t id = -1;
    Memory::String name;
    DeclarationSource call, invocation, definition;
    std::shared_ptr<const MacroDebugFrame> parent;
};
/**
 * @brief 具体宏生成节点的定义位置及私有绑定身份。
 */
struct MacroDebugLocation
{
    std::shared_ptr<const MacroDebugFrame> frame;
    DeclarationSource definition;
    bool privateBinding = false;
};

/**
 * @brief 类型。
 *
 * 常见类型直接 `Type::i32()` 这样构造；复合类型用 `array()` / `ref()` / `structOf()` /
 * `enumOf()` / `generic()`。`meta` 用来携带附加信息（数组长度、对齐、数据标签…），
 * 会原样写进 `.data` 文件的注释头。
 */
struct Type
{
    enum class Kind
    {
        Void,
        Bool,
        Int,
        Uint,
        Float,
        String,
        Array,
        Ref,
        Struct,
        Enum,
        Generic,
    };

    Kind kind = Kind::Void;                                               ///< 种类。
    int bits = 0;                                                         ///< 整数 / 浮点位宽。
    Memory::String name;                                                  ///< 复合类型名 / 泛型参数名。
    TypePtr element;                                                      ///< 数组元素 / 引用目标。
    Memory::Vector<std::pair<Memory::String, TypePtr>> fields;            ///< 结构体字段。
    Memory::Vector<std::pair<Memory::String, TypePtr>> variants;          ///< 枚举分支（载荷类型可为空）。
    Memory::String meta;                                                  ///< 附加信息（数组等）。
    Memory::Vector<std::pair<Memory::String, Memory::String>> operators;  ///< 运算符重载：运算符 → 方法名。
    Memory::Vector<Memory::String> methods;                               ///< 复合类型上定义的方法名。

    static TypePtr make(Kind kind, int bits = 0);  ///< 造一个基础类型。
    static TypePtr i8();
    static TypePtr i16();
    static TypePtr i32();
    static TypePtr i64();
    static TypePtr u8();
    static TypePtr u16();
    static TypePtr u32();
    static TypePtr u64();
    static TypePtr f32();
    static TypePtr f64();
    static TypePtr boolean();
    static TypePtr stringType();
    static TypePtr array(TypePtr element, Memory::String meta = {});  ///< 数组（元素 + meta）。
    static TypePtr ref(TypePtr target);                               ///< 可空引用（不做指针运算）。
    static TypePtr structOf(Memory::String name,
                            Memory::Vector<std::pair<Memory::String, TypePtr>> fields);
    static TypePtr enumOf(Memory::String name,
                          Memory::Vector<std::pair<Memory::String, TypePtr>> variants);
    static TypePtr generic(Memory::String name);  ///< 简单泛型参数。

    /**
     * @brief 生成四元式使用的类型名；复合类型与引用统一映射为 i64 句柄，真实布局在 `.data` 中。
     * @return 四元式类型名文本。
     */
    [[nodiscard]] Memory::String quadType() const;
    /**
     * @brief 输出人类可读的类型描述，例如 `array<u16>[4]{meta:align=2}`。
     * @return 包含元素、长度与元信息的类型描述文本。
     */
    [[nodiscard]] Memory::String describe() const;
};

struct Node;
using NodePtr = std::shared_ptr<Node>;

/**
 * @brief 表达式 / 语句节点（紧凑的通用节点：种类 + 文本 + 数字 + 子节点）。
 */
struct Node
{
    enum class Kind
    {
        IntLit,
        FloatLit,
        StringLit,
        ByteArrayLit,
        BoolLit,
        NullLit,
        Var,
        Binary,
        Unary,
        Sequence,
        Index,
        Member,
        Call,
        Lambda,
        StructNew,
        EnumNew,
        ArrayNew,
        MethodCall,
        Assign,
        If,
        While,
        DoWhile,
        Return,
        ExprStmt,
        Block,
        Write,
        Read,
        Offset,
        Label,
        Jump,
        Declare,
        Cast,
        Print,
        Putc,
        Alloc,
        Free,
        Drop,
        LoadInt,
        StoreAt,
        CheckIndex,
        CheckPointer,
        CallPointer,
        InterfaceReceiver,  ///< 从同一接口句柄读取具体类型号与逻辑地址。
        MemoryCopy,  ///< 按字节非重叠复制，完整范围先验证。
        MemorySet,   ///< 按字节填充，不处理资源所有权。
        DebugStorageLifetime, ///< 编译器生成的原生调试观察事件，不改变四元式语义。
    };

    Memory::String sourceFile;             ///< 原始 LEPUS 文件或宏定义来源。
    std::size_t sourceLine = 0;            ///< 原始源码行号，零为未知。
    std::size_t sourceColumn = 0;          ///< 原始源码一基列号，零为未知。
    bool lexicalScope = false;            ///< 用户词法作用域；合成清理块不引入名字作用域。
    Memory::String debugTypeName;         ///< 检查后的用户类型拼写，不改变槽位布局。
    Memory::String debugStorage;          ///< 取引用后真实绑定的逻辑存储；原槽仅作调试镜像。
    bool debugReadOnly = false;           ///< 原声明只读性，不参与已有语义检查。
    bool debugLifetimeWrite = false;      ///< 真正的源码存储写入，可恢复调试可用性；镜像刷新不设置。
    bool debugStringOwner = false;        ///< 已建立独立拥有关系的普通局部 String，供受限内容修改核对。
    std::shared_ptr<const MacroDebugLocation> debugMacro; ///< 宏来源及私有绑定标记，不改变运行时作用域。
    std::shared_ptr<const DeclarationSource> debugBindingSource; ///< 模式等合成声明的原始位置，不参与未使用变量警告。
    Kind kind = Kind::IntLit;              ///< 种类。
    Memory::String text;                   ///< 名字 / 运算符 / 类型名 / 字符串内容。
    Memory::String typeName;               ///< 构造类节点（结构体 / 枚举）的类型名。
    std::int64_t intValue = 0;             ///< 整数字面量。
    double floatValue = 0.0;               ///< 浮点字面量。
    TypePtr declared;                      ///< `Declare` 节点：被声明变量的类型。
    Memory::Vector<Memory::String> names;  ///< `Call` 节点：实参对应的**形参名**（空 = 一律叫 `arg`）。
    Memory::Vector<NodePtr> kids;          ///< 子节点。

    /**
     * @brief 构造 64 位整数字面量节点。
     * @param value 整数常量值。
     * @return 表示整数字面量的节点。
     */
    static NodePtr i(std::int64_t value);
    /**
     * @brief 构造双精度浮点字面量节点。
     * @param value 浮点常量值。
     * @return 表示浮点字面量的节点。
     */
    static NodePtr f(double value);
    /**
     * @brief 构造按字节内容共享生成期数据项的普通字符串字面量。
     * @param text 不含外层引号的字符串内容。
     * @return 生成后取得共享数据项地址的表达式节点。
     * @note 合并范围为单次 generate 调用，包含同一程序内的全部函数及空串。
     */
    static NodePtr str(Memory::String text);
    /**
     * @brief 构造带长度头且无尾零的 UTF-8 字节数组常量。
     * @param bytes 已解码的原始字节，允许包含零字节。
     * @return 指向数组首字节的表达式节点。
     * @note 与内部 C 字符串数据分别合并，不混用两者的存储协议。
     */
    static NodePtr byteArray(Memory::String bytes);
    /**
     * @brief **具名**字符串数据项：同名只登记一次，表达式的值是它的地址。
     *
     * 显式名称决定数据项身份；即使字节内容相同，不同名称仍对应独立数据项。
     * 编译器用它保存函数标签，使函数指针依赖标签身份而非普通字面量的合并顺序。
     * @param name 数据项名字（要唯一地对应一份内容）。
     * @param text 内容（不含引号）。
     * @return 生成后取得具名数据项地址的表达式节点。
     */
    static NodePtr namedStr(Memory::String name, Memory::String text);
    /**
     * @brief 构造布尔字面量节点，真值保存为整数一、假值保存为零。
     * @param value 布尔常量值。
     * @return 表示布尔字面量的节点。
     */
    static NodePtr boolean(bool value);
    /**
     * @brief 构造空值字面量节点。
     * @return 表示空值字面量的节点。
     */
    static NodePtr null();
    /**
     * @brief 构造变量引用节点。
     * @param name 被引用的变量名。
     * @return 表示变量引用的节点。
     */
    static NodePtr var(Memory::String name);
    /**
     * @brief 构造二元运算节点。
     * @param op 运算符文本。
     * @param left 左操作数。
     * @param right 右操作数。
     * @return 表示二元运算的节点。
     */
    static NodePtr binary(Memory::String op, NodePtr left, NodePtr right);
    /**
     * @brief 在表达式所在的控制流位置依次执行语句，再求最后的表达式。
     * @param statements 按顺序执行的语句节点列表。
     * @param value 最后求值的结果表达式。
     * @return 表示顺序求值序列的节点。
     */
    static NodePtr sequence(Memory::Vector<NodePtr> statements, NodePtr value);
    /**
     * @brief 构造一元运算节点。
     * @param op 运算符文本。
     * @param operand 操作数。
     * @return 表示一元运算的节点。
     */
    static NodePtr unary(Memory::String op, NodePtr operand);
    /**
     * @brief 构造按下标访问元素的节点，按八字节槽位取值。
     * @param target 数组或可下标访问的目标表达式。
     * @param position 元素下标表达式。
     * @return 表示下标取值的节点。
     */
    static NodePtr index(NodePtr target, NodePtr position);
    /**
     * @brief 按**自定义步长**算元素地址（不取值）：`base + position × stride`。
     *
     * `index` 固定按 8 字节槽位取值，适合标量数组；元素是结构体时每个元素占
     * `字段数 × 8` 字节、而表达式要的是**句柄**（地址）而不是取出来的值，
     * 这时用 `offset`（结构体数组 `arr[i].f` 就靠它）。
     * @param base 数组或结构体数组的基址表达式。
     * @param position 元素下标表达式。
     * @param stride 单个元素的字节步长。
     * @return 计算元素地址的表达式节点。
     */
    static NodePtr offset(NodePtr base, NodePtr position, std::int64_t stride);
    /**
     * @brief 构造按字段名访问成员的节点。
     * @param target 结构体或复合类型目标表达式。
     * @param field 字段名。
     * @return 表示成员访问的节点。
     */
    static NodePtr member(NodePtr target, Memory::String field);
    /**
     * @brief 构造无显式形参名的直接调用节点，实参统一以 `arg` 绑定。
     * @param callee 被调用的函数或 lambda 标签。
     * @param args 实参表达式列表。
     * @return 表示调用表达式的节点。
     */
    static NodePtr call(Memory::String callee, Memory::Vector<NodePtr> args);
    /**
     * @brief 带形参名的调用：第 i 个实参绑定到 `parameterNames[i]`。
     *
     * 四元式里 `(param, 实参, _, 形参名)` 是**按名字**绑定的（见 stackvm 的 `Op::Call`），
     * 所以多参数调用必须把 callee 的形参名逐个写出来；只写 `arg` 会让所有实参挤在同一个槽。
     * 方法调用也可以走这里：形参名写 `self` + 各实参名，callee 写 `Type.方法名`。
     * @param callee 被调用的函数或方法标签。
     * @param parameterNames 与实参逐一对应的形参名列表。
     * @param args 实参表达式列表。
     * @return 表示按名绑定参数的调用节点。
     */
    static NodePtr call(Memory::String callee, Memory::Vector<Memory::String> parameterNames,
                        Memory::Vector<NodePtr> args);
    /**
     * @brief 间接调用（函数指针）：`(param …)` + `(callptr, 函数指针, _, 目标)`。
     *
     * `target` 的值是"数据区里存着函数标签的那串字节"的地址（0 = 空指针）。
     * 栈机侧实参**按位置**绑定：位置表由组装时从"函数标签前面那段 decl"扫出来，
     * 所以这里的 `parameterNames` 只是占位（走 `(param, 值, _, 名字)` 的格式而已）。
     * @param target 保存函数标签地址的函数指针表达式。
     * @param parameterNames 占位形参名列表，仅用于生成 `(param, …)` 四元式。
     * @param args 实参表达式列表。
     * @return 表示间接调用的表达式节点。
     */
    static NodePtr callPointer(NodePtr target, Memory::Vector<Memory::String> parameterNames,
                               Memory::Vector<NodePtr> args);
    /**
     * @brief 构造 lambda 表达式，`body` 会被抽成独立函数，表达式值是闭包句柄。
     * @param body lambda 函数体节点。
     * @return 表示闭包句柄的节点。
     */
    static NodePtr lambda(NodePtr body);
    /**
     * @brief 构造复合类型的方法调用 `object.method(args)`。
     * @param object 方法接收者表达式。
     * @param method 方法名。
     * @param args 实参表达式列表。
     * @return 表示方法调用的表达式节点。
     */
    static NodePtr methodCall(NodePtr object, Memory::String method, Memory::Vector<NodePtr> args);
    /**
     * @brief 构造数组字面量节点。
     * @param type 数组类型。
     * @param items 元素表达式列表。
     * @return 表示数组构造的表达式节点。
     */
    static NodePtr arrayNew(TypePtr type, Memory::Vector<NodePtr> items);
    /**
     * @brief 构造结构体实例节点。
     * @param typeName 结构体类型名。
     * @param fields 字段初始值表达式列表。
     * @return 表示结构体构造的表达式节点。
     */
    static NodePtr structNew(Memory::String typeName, Memory::Vector<NodePtr> fields);
    /**
     * @brief 构造带载荷的枚举变体节点。
     * @param typeName 枚举类型名。
     * @param variant 变体名。
     * @param payload 变体载荷表达式列表。
     * @return 表示枚举构造的表达式节点。
     */
    static NodePtr enumNew(Memory::String typeName, Memory::String variant,
                           Memory::Vector<NodePtr> payload);
    /**
     * @brief 堆分配：`(alloc, 字节数, _, t)`，表达式的值是拿到的地址（`i64`）。
     *
     * 与 `arrayNew` / `structNew` 的区别：那两个把对象放进**数据区**（每个声明点一块、
     * 静态布局），这里要的是**运行期才知道大小**的对象，走运行时的堆；什么时候还回去
     * 由程序自己 `freeMemory`（栈机那边是 `(free, 地址, _, _)`）。返回 0 表示没分配到。
     * @param bytes 需要分配的字节数表达式。
     * @return 求值为堆地址或零的分配表达式节点。
     */
    static NodePtr alloc(NodePtr bytes);
    /**
     * @brief 构造直接降低为 memcpy 四元式的字节复制。
     * @param destination 目标地址。
     * @param source 源地址，非空范围必须与目标不重叠。
     * @param bytes 字节数。
     * @return 整段检查后复制的表达式，结果为零。
     */
    static NodePtr memoryCopy(NodePtr destination, NodePtr source, NodePtr bytes);
    /**
     * @brief 构造直接降低为 memset 四元式的字节填充。
     * @param destination 目标地址。
     * @param value 填充字节的数值。
     * @param bytes 字节数。
     * @return 整段检查后填充的表达式，结果为零。
     */
    static NodePtr memorySet(NodePtr destination, NodePtr value, NodePtr bytes);
    /**
     * @brief 在两个已声明的整数局部中接收接口的具体类型号和逻辑地址。
     * @param receiver 接口句柄。
     * @param tag 接收具体类型号的局部变量。
     * @param address 接收逻辑地址的局部变量。
     * @return 接口接收者读取语句。
     */
    static NodePtr interfaceReceiver(NodePtr receiver, Memory::String tag, Memory::String address);
    /**
     * @brief 构造仅供原生调试后端消费的存储可用性事件。
     * @param operation 零为重新初始化，一为存储移动，二为绑定移动。
     * @param address 已物化的逻辑地址或绑定变量，不包含用户副作用。
     * @param bytes 存储宽度。
     * @param type 运行时类型编号。
     * @return 结果为零的内部观察节点，四元式导出不生成指令。
     */
    static NodePtr debugStorageLifetime(int operation, NodePtr address, std::size_t bytes, std::int64_t type);
    /**
     * @brief 堆释放：`(free, 地址, _, _)`，当语句用（没有返回值）。地址不对就**报错**。
     * @param pointer 待释放的堆地址表达式。
     * @return 表示强制释放语句的节点。
     */
    static NodePtr freeMemory(NodePtr pointer);
    /**
     * @brief **软释放**：`(drop, 地址, _, _)`，当语句用。
     *
     * 与 `freeMemory` 的区别是"还不了就当没这回事"：地址是 0（空指针）、指向数据区
     * （静态字面量）、或者那块堆内存**已经还过**了，都不算错。编译器在语句块出口插的
     * 自动释放走这一条（见 lepus 的"生命周期"），显式 `delete` 仍用 `freeMemory`。
     * @param pointer 待释放的地址表达式。
     * @return 表示软释放语句的节点。
     */
    static NodePtr release(NodePtr pointer);
    /**
     * @brief 按地址读 8 个字节，当**整数**用（`(load:i64, 地址, _, t)`）。
     *
     * `index()` 的取值宽度跟着**基址的元素类型**走（浮点元素就按 IEEE-754 解释），
     * 而"运行时数组的长度"这类值必须按整数读 —— 所以单独给一个原语。
     * @param address 待读取的地址表达式。
     * @return 求值为 64 位整数的读取表达式节点。
     */
    static NodePtr loadInt(NodePtr address);
    /**
     * @brief 按地址读一个**指定类型**的值：`(load:T, 地址, _, t)`。
     *
     * 与 `loadInt` 的区别是"这 8 个字节怎么解释"由 `type` 决定（`f64` 按 IEEE-754
     * 读，`i64` 按整数读）。字段访问用它：字段地址是自己按槽位算出来的，不能走
     * `member()` 那种"按名字在基类型里查下标"的路（基类型是内层结构体时会查错）。
     * @param address 地址（i64 表达式）。
     * @param type 值的类型。
     * @return 表达式节点。
     */
    static NodePtr loadFrom(NodePtr address, TypePtr type);
    /**
     * @brief 往一个**算好的地址**写值：`(store:T, 地址, 值, _)`，当语句用。
     *
     * `assign(左值, 值)` 只认"变量 / 下标 / 成员"三种左值；地址已经自己算好（比如
     * 结构体字段的槽位偏移）时用这一条。
     * @param address 地址。
     * @param value 值。
     * @param type 值的类型（决定浮点按位写还是整数写）。
     * @return 语句节点。
     */
    static NodePtr storeAt(NodePtr address, NodePtr value, TypePtr type);
    /**
     * @brief 下标陷阱：`(check, 下标, 上限, 标签)`，越界就终止运行。
     *
     * 表达式的值就是**下标本身**，所以可以直接塞进 `index()` / `offset()` 的位置参数。
     * @param index 待检查的下标表达式。
     * @param limit 上限表达式，下标须小于该值。
     * @param label 越界诊断使用的源码位置标签。
     * @return 求值为下标本身的边界检查表达式节点。
     */
    static NodePtr checkIndex(NodePtr index, NodePtr limit, Memory::String label);
    /**
     * @brief 按区块容量查下标：`(checkptr, 下标, 基址, 步长, 标签)`。
     *
     * 校验"第 index 个元素（`基址 + index × 步长`，共 `步长` 字节）"落在基址所在的
     * **那一块**里（堆块按分配大小、数据区按符号 `size=`）；基址不在任何一块里也报错。
     * @param index 元素下标表达式。
     * @param base 所在内存块的基址表达式。
     * @param stride 单个元素的字节步长。
     * @param label 越界诊断使用的源码位置标签。
     * @return 表示指针区块边界检查的表达式节点。
     */
    static NodePtr checkPointer(NodePtr index, NodePtr base, std::int64_t stride,
                                Memory::String label);
    /**
     * @brief 声明一个局部变量（`int i;` → `(decl, i32, local, i)`，同时登记类型）。
     * @param name 局部变量名。
     * @param type 被声明变量的类型。
     * @return 表示变量声明的语句节点。
     */
    static NodePtr declare(Memory::String name, TypePtr type);
    /**
     * @brief 类型转换（`cvt`）：`(int)x`、浮点 ↔ 整数、指针 ↔ 地址。
     * @param value 待转换的表达式。
     * @param type 目标类型。
     * @return 表示类型转换的表达式节点。
     */
    static NodePtr cast(NodePtr value, TypePtr type);
    /**
     * @brief 赋值到已声明的命名变量。
     * @param target 目标变量名。
     * @param value 赋给变量的表达式。
     * @return 表示变量赋值的语句节点。
     */
    static NodePtr assign(Memory::String target, NodePtr value);
    /**
     * @brief 赋值到下标 / 成员这类左值：`a[i] = v`、`p.x = v`。
     * @param target 目标左值节点（下标或成员）。
     * @param value 赋给左值的表达式。
     * @return 表示左值赋值的语句节点。
     */
    static NodePtr assign(NodePtr target, NodePtr value);
    /**
     * @brief 构造条件分支语句，条件为真执行 thenBranch，否则执行 elseBranch。
     * @param condition 分支条件表达式。
     * @param thenBranch 条件成立时执行的分支。
     * @param elseBranch 条件不成立时执行的分支，可为空。
     * @return 表示条件分支的语句节点。
     */
    static NodePtr ifThenElse(NodePtr condition, NodePtr thenBranch, NodePtr elseBranch);
    /**
     * @brief 构造 while 循环节点，先判断条件再执行循环体。
     * @param condition 循环条件表达式。
     * @param body 循环体。
     * @return 表示 while 循环的语句节点。
     */
    static NodePtr whileLoop(NodePtr condition, NodePtr body);
    /**
     * @brief do … while：先做一遍 body，再判 condition；`(label, …)` + `(jnz, …)` 实现。
     * @param body 至少执行一次的循环体。
     * @param condition 循环继续条件表达式。
     * @return 表示 do-while 循环的语句节点。
     */
    static NodePtr doWhileLoop(NodePtr body, NodePtr condition);
    /**
     * @brief 构造标签节点，跳转目标的标签名由调用方保证唯一，生成器原样写进四元式。
     * @param name 标签名。
     * @return 表示标签的语句节点。
     */
    static NodePtr label(Memory::String name);
    /**
     * @brief 构造无条件跳转节点。
     * @param label 目标标签名。
     * @return 表示跳转的语句节点。
     */
    static NodePtr jump(Memory::String label);
    /**
     * @brief 构造函数返回节点。
     * @param value 返回值表达式，空表示无返回值。
     * @return 表示返回的语句节点。
     */
    static NodePtr ret(NodePtr value);
    /**
     * @brief 构造只求表达式值、丢弃结果的语句节点。
     * @param expression 待求值并丢弃结果的表达式。
     * @return 表示表达式语句的节点。
     */
    static NodePtr exprStmt(NodePtr expression);
    /**
     * @brief 输出一个数值（生成 `(write, v, _, _)`，便于端到端验证数据区取值）。
     * @param value 待输出的数值表达式。
     * @return 表示数值输出的语句节点。
     */
    static NodePtr write(NodePtr value);
    /**
     * @brief 从输入读一个值写进变量（生成 `(read, _, _, 变量)`）。
     *
     * 输入项由调用方通过 `Machine::run(program, input)` 按顺序提供（每项一个
     * 数字字面量），类型按变量声明的类型收（整数 / 浮点都行）。
     * @param variable 变量名（要先 `Node::declare` 或当形参声明过）。
     * @return 表示读取输入并写入变量的语句节点。
     */
    static NodePtr read(Memory::String variable);
    /**
     * @brief 输出一段文本（生成 `(print, "…", _, _)`）：格式串、换行这类常量文本用它。
     * @param text 待输出的文本。
     * @return 表示文本输出的语句节点。
     */
    static NodePtr print(Memory::String text);
    /**
     * @brief 输出一个字符（生成 `(putc, v, _, _)`，值按低 8 位当字符码）：数值转文本时用它。
     * @param value 字符码表达式，取低 8 位输出。
     * @return 表示字符输出的语句节点。
     */
    static NodePtr putc(NodePtr value);
    /**
     * @brief 构造按顺序执行多条语句的语句块节点。
     * @param statements 块内按顺序执行的语句列表。
     * @return 表示语句块的节点。
     */
    static NodePtr block(Memory::Vector<NodePtr> statements);
};

/**
 * @brief 一个函数 / lambda。
 */
struct Function
{
    Memory::String name;                                            ///< 名字（同时也是 quad 标签）。
    Memory::String owner;                                           ///< 所属复合类型名；空 = 普通函数。
    Memory::Vector<std::pair<Memory::String, TypePtr>> parameters;  ///< 形参。
    TypePtr result = Type::i32();                                   ///< 返回类型。
    NodePtr body;                                                   ///< 函数体（`Block`）。
    Memory::Vector<TypePtr> genericParams;                          ///< 简单泛型参数（不做特化）。
    Memory::String debugName = {};                                  ///< 用户可读的完整函数实例名。
    DeclarationSource declaration = {};                             ///< 函数声明位置。
    Memory::Map<Memory::String, DeclarationSource> parameterSources = {}; ///< 参数原声明与类型，键为实际绑定名。

    /**
     * @brief 生成四元式里的函数标签：方法是 `Type.name`，普通函数就是 `name`。
     * @return 四元式函数标签文本。
     */
    [[nodiscard]] Memory::String quadLabel() const
    {
        return owner.empty() ? name : (owner + "." + name);
    }
};

/** @brief 闭包捕获的编译期只读布局，不参与运行时所有权与调用约定。 */
struct DebugCapture
{
    Memory::String name, layout;  ///< 源码名字和不含用户方法的值布局。
    int mode = 0;                 ///< 原捕获方式：只读借用、可写借用、copy、move。
    bool address = false;         ///< 未物化单元时捕获槽是否保存来源存储地址。
};

/** @brief 一份程序：类型声明、常量、变量、函数及编译期调试描述。 */
struct Program
{
    Memory::Vector<TypePtr> types;                                      ///< 复合类型声明。
    Memory::Vector<std::pair<Memory::String, TypePtr>> constants;       ///< 常量。
    Memory::Vector<std::pair<Memory::String, TypePtr>> variables;       ///< 全局变量。
    Memory::Vector<std::pair<Memory::String, TypePtr>> constantValues;  ///< 常量的字面量原文。
    Memory::Vector<Function> functions;                                 ///< 函数。

    Memory::Map<std::int64_t, Memory::String> debugTypeLayouts;         ///< 实际装箱类型的只读调试布局，不登记用户方法。
    Memory::Map<Memory::String, Memory::Vector<DebugCapture>> debugClosures;  ///< 函数标签对应的源码捕获布局。


    /**
     * @brief 声明一个常量（值必须是字面量）。
     * @param name 名字。
     * @param type 类型。
     * @param literal 字面量原文（例如 `42`、`"hi"`）。
     */
    void addConstant(const Memory::String &name, TypePtr type, const Memory::String &literal);

    /**
     * @brief 声明一个全局变量。
     * @param name 名字。
     * @param type 类型。
     */
    void addVariable(const Memory::String &name, TypePtr type);

    /**
     * @brief 给复合类型加一个方法（结构体 / 枚举上的函数）。
     * @param typeName 复合类型名。
     * @param function 方法（`owner` 会自动填成 `typeName`，形参表里请不要重复写 `self`）。
     */
    void addMethod(const Memory::String &typeName, Function function);

    /**
     * @brief 声明一个运算符重载：`a OP b` 脱糖成 `a.method(b)`。
     * @param typeName 复合类型名。
     * @param op 运算符（`+ - * / % == != < <= > >= []`）。
     * @param methodName 处理这个运算符的方法名。
     */
    void addOperator(const Memory::String &typeName, const Memory::String &op,
                     const Memory::String &methodName);
};

/**
 * @brief 生成结果。
 */
struct CodegenResult
{
    Memory::String quads;                        ///< 四元式文本（可直接喂给 transfer / stackvm）。
    Memory::String data;                         ///< `.data` 文件内容（数组 / 字符串 / 枚举载荷）。
    Memory::Vector<Memory::String> diagnostics;  ///< 诊断（类型不对、引用参与运算等）。

    /**
     * 数据区条目（二进制导出按这个顺序排布）。
     */
    struct Entry
    {
        Memory::String name;  ///< 数据标签（`arr_1` / `str_4` / `obj_5` / `enum_6`）。
        TypePtr type;         ///< 类型（meta 里带 `count=` / `align=` 等）。
        Memory::String body;  ///< 文本形态的值：`[1, 2]` / `"hi"` / `{1, 2}` / `Some(7)`。
    };

    Memory::Vector<Entry> entries;  ///< 数据区条目。

    /**
     * @brief 判断是否没有编译诊断。
     * @return 无诊断时返回 true，否则返回 false。
     */
    [[nodiscard]] bool ok() const { return diagnostics.empty(); }

    /**
     * @brief 导出 `.data` 的**二进制**形态（小端）。
     *
     * 布局规则（简单、够嵌入式用）：
     *
     *   - 每个条目按 `align=` 对齐（缺省 8 字节），不足补 0；
     *   - 字符串：UTF-8 字节 + `\0`；
     *   - 数值：8 字节有符号 / 浮点（按条目类型：f* 用 IEEE-754 双精度）；
     *   - 数组 / 结构体：元素依次排布；
     *   - 枚举：4 字节 tag（分支序号）+ 载荷；
     *   - 引用 / 字符串 / 复合对象出现在数组里时写 4 字节"条目序号"当句柄。
     *
     * @return 二进制内容。
     */
    [[nodiscard]] Memory::String exportDataBinary() const;

    /**
     * @brief 导出配套的 C 头文件（偏移表 + 字节数组）。
     * @param moduleName 模块名（写进注释与宏前缀）。
     * @return 头文件文本。
     */
    [[nodiscard]] Memory::String exportDataHeader(const Memory::String &moduleName) const;

    /**
     * @brief 每个条目在二进制里的偏移与大小（便于查表 / 测试）。
     * @return 一行一条：`名字 offset=… size=… type=…`。
     */
    [[nodiscard]] Memory::Vector<Memory::String> exportDataLayout() const;
};

/**
 * @brief 把程序落成四元式 + 数据文件。
 * @param program 程序。
 * @param moduleName 模块名（写进文件头注释）。
 * @return 生成结果。
 */
[[nodiscard]] CodegenResult generate(const Program &program, const Memory::String &moduleName = "module");
/**
 * @brief 在已登记的符号类型环境中查询后端 AST 表达式类型，不生成指令。
 * @param node 表达式节点。
 * @param environment 变量、函数和复合类型的类型环境。
 * @return 推导出的存储或数值类型。
 */
[[nodiscard]] TypePtr inferType(const NodePtr &node, const Memory::Map<Memory::String, TypePtr> &environment);

}  // namespace ast

#endif  // PARSE_ENGINE_AST_HPP
