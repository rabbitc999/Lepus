/* parser_user.h —— %code ... %endcode 的用户代码（C++17 产物）
 *
 * C++17 产物里 %value_type / %union 定义在 parser.hpp 的命名空间里，
 * 所以这个文件只有你的用户代码（声明、typedef、宏、static inline）。
 * parser.hpp 在打开命名空间之前包含它。
 */

#line 1423 "source/.lepus-build.gram"
namespace lepus_build
{
struct ExternFunction;
}
namespace ast { struct Program; }

#include "lepus_runtime_allocator.hpp"
#include "lepus_borrow_checker.hpp"
#include "allocator/lepus_allocator.hpp"
/* ---------------------------------------------------------------
 * 用户代码：C 语法树节点池 + 类型池 + 降级接口。
 * 语义值 ParserValue_T = int，全部是池下标（POD），状态在 %epilogue。
 * 前缀 M_：Parser_ / ParserValue 是生成器保留名，不要碰。
 * --------------------------------------------------------------- */
#include <map>
#include <cstdint>
#include <memory>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace lepus_macro
{
struct MetadataValue;
}

namespace runtime
{
class NativeRegistry;
}

/**
 * 类型：void / int64 / float64 / string / struct / array / ptr
 * （ptr 表示两种非空引用：`T &const` 只读，`T &mut` 可写；
 *   string / struct / array 都是数据区句柄）
 */
struct MType
{
    /* 浮点只有 `Double` 一种（`float32` / `float64` 都指向它）。 */
    enum Kind
    {
        Void,
        Bool,
        Char,
        Int,
        Double,
        Struct,
        Host,
        Opcode,  ///< 胶水不透明对象，生命周期由 opcode 声明约定。
        Array,
        Ptr,
        Func,
        /**
         * **装箱格子** `obj`：一个值 + 它的类型号（运行期对象表里的句柄）。
         * `set` 装、`get` 取、`name` 问类型号（和 `__typeTag(类型)` 比就是泛型）。
         */
        Obj
    } kind = Void;
    Memory::String name;                                      /* struct 名 / 接口名 / 类型名 */
    Memory::String lookupModule;                              ///< 未限定具名类型的声明作用域。
    bool unresolvedName = false;                              ///< 解析结束后按导入与同名声明确定真实类型。
    Memory::String genericBase;                               ///< 尚未单态化的类型应用名称，保留结构供宏类型替换。
    Memory::String genericMember;                             ///< 泛型实例后附加的关联类型限定路径。
    Memory::Vector<std::shared_ptr<MType>> genericArguments;  ///< 类型应用的有序语法实参。
    std::uint32_t macroBinding = 0;                           ///< 类型位置引用的宏形参身份，零表示普通具名类型。
    /* 数值位宽：整数 8/16/32/64，浮点 32/64。 */
    int bits = 64;
    bool isUnsigned = false;     /* 整型有没有符号 */
    std::shared_ptr<MType> elem; /* 数组元素 / 引用目标 / **函数返回类型** */
    /**
     * 函数指针（`kind == Func`）的形参类型，按声明顺序。
     */
    Memory::Vector<std::shared_ptr<MType>> paramTypes;
    /**
     * 第二个类型参数：`std::core::Map<K,V>` 的 V（`elem` 放 K）。
     * `std::core::List<T>` / `std::core::Set<T>` 只用 `elem`。
     */
    std::shared_ptr<MType> elem2;
    /**
     * 数组各维长度（行主序）。
     * **空 = 运行时长度数组**（`T[] a = new T[N];`）：长度不在类型里，而是跟着对象走
     * （句柄前 8 字节存元素个数），所以下标检查能查到运行期才知道的 N。
     */
    Memory::Vector<int> dims;
    /**
     * 引用是否只读：
     *   `T*` / `T &const` → true（≡ C 的 `T &const`，只能读、不能做引用算术）；
     *   `T &mut`          → false（**可写引用**：能写、能做引用算术、`new` 出来的归它，
     *                       用完自己 `drop`）。
     * 强转时"可写性"跟着被转的表达式走（与 C 去掉 const 同理），所以 `(int64*)` 数组
     * 出来的仍然只读，`(int64 &mut)` 转出来的可写。
     */
    bool readOnly = false;
    /**
     * `&cell` 引用：单线程共享可写（&mut 为独占可写）。仅对 `kind == Ptr` 有意义；
     * 可写性仍由 readOnly=false 表示，cell 只区分资源共享方式。
     */
    bool cell = false;
    /**
     * 函数指针最后一个 paramTypes 项是否为 `T...` 打包后的 std::core::List<T>。
     */
    bool variadic = false;
};

/* 语法树节点：kind + 名字 + 整数/浮点 + 两个类型下标 + 孩子 */
/**
 * @brief 已通过注解类型检查的编译期值；不保存运行时句柄或引用。
 */
struct MAnnotationValue
{
    int type = -1;          ///< 声明的精确类型池下标。
    long long integer = 0;  ///< 整数、布尔及字符槽。
    double floating = 0;    ///< 浮点槽。
    Memory::String text;    ///< 已解码的字符串值。
};

/** @brief 普通具名函数的按值形参传递约定。 */
enum class MParameterPassing { Default, MoveOnly, CopyOnly };

struct MNode
{
    enum Kind
    {
        Int,
        Float,
        Str,
        Var,
        Bin,
        Un,
        Cast,
        Index,
        Member,
        Arrow,
        Call,
        Method,
        Bool,
        Null,
        Assign,
        Block,
        If,
        While,
        DoWhile,
        For,
        Foreach,
        Loop,
        Switch,
        Case,
        /* 区间节点：kids = {下界, 上界}，i = `loClosed * 2 + hiClosed`。
         * for-in 的 `a..b` / `a..=b` 和 match 的括号区间模式归一后共用它。 */
        Range,
        Return,
        ExprStmt,
        Declare,
        Field,
        MethodDef,
        FuncDef,
        ExternFuncDecl,
        HostTypeDecl,
        OpcodeDecl,
        OpcodeMethod,
        StructDecl,
        Defer,
        AssociatedDecl,
        AssociatedDef,
        OperatorDef,
        List,
        Params,
        AbiBlock,
        Lambda,
        GenericClosureSelect,
        TypeQualifiedRef,  ///< 保留结构化类型应用限定的构造器或静态成员引用。
        GenericLambda,
        /* 声明头（带 `const` 与否）：type = 类型池下标，i = 是否不可变 */
        DeclHead,
        /* `new T` / `new T[n]`：type = 元素类型，i = 元素个数表达式（-1 = 单个） */
        NewPtr,
        /* `T::create(实参)` 的构造体调用：type = 目标类型，kids = {实参列表节点}。
         * 只由 `static T create(...)` 工厂的内部展开生成，**没有对应的用户语法**
         * （`new(实参)` 这条路 0.20.7 起已删除）。 */
        Construct,
        /**
         * `List<T>(初值…)` / `Set<T>(…)` / `Map<K,V>(…)` 的显式构造：
         * s 为容器类别（`list` / `set` / `map`），kids = {实参列表节点}。
         */
        ContainerCtor,
        /* `drop p;`：kids = {引用表达式} */
        /* 解析期攒下的错的占位节点：`s` 里存着要报的那句话（声明校验
         * 写错、用了改过名的老关键字…）。解析期不能用 Fail：M_Compile 开头的
         * ResetState 会把 g_error 清掉，所以要挂在节点上、等降级时再报。 */
        ParseBad,
        /* `bint(值)`：构造大整数（kids = {实参}） */
        BigIntCtor,
        /* `bfloat(值)` */
        BigFloatCtor,
        Break,
        Continue,
        /* 字符字面量 `'A'`：`s` 里存着词法原文（**带两侧单引号**），降级时才剥引号 +
         * 走转义（和字符串同一套）。放这么"晚"处理是为了让 `'\q'` 这种错在编译期报
         * 得出来：解析期 Fail 会被 ResetState 清掉（见 MPathSyntaxError 的注释）。 */
        Char,
        /* `s[起:止]` 切片：kids = {串, 起, 止}，止 < 0 表示"到末尾"。值是新串。 */
        Slice,
        /* `interface 名字 { 函数声明… };`：`s` = 接口名，kids = {成员表}。 */
        InterfaceDecl,
        /* `__typeTag(类型)` / `__typeTag(表达式)`：编译期折成一个整数（类型号）。
         * type = 类型（类型那条规则），kids = {表达式}（另一条）。 */
        TypeTag,
        RawLayout, ///< 仅在 unsafe 内查询当前语言存储的字节数或对齐。
        /* `enum E { A, B(int x) };` / `E::B(1)`：带标签联合体声明、变体与构造器。 */
        EnumDecl,
        EnumVariant,
        EnumCtor,
        HostImplDecl,
        ImplDecl,  ///< `impl Type { 方法… }` 成员块（挂在具名类型上）。
        Try,
        ModuleDecl,
        ImportDecl,
        /* `(a, b, ...)`：异构定长元组字面量；静态类型由各元素推导。 */
        /* 元组字面量：kids 按元素顺序保存。match 模式位置的二元组
         * 会在语义层归一为区间节点；普通表达式位置仍是普通元组。 */
        Tuple,
        TupleTypeItem,  ///< 共享元组语法中的显式类型项。
        /**
         * Set / Map 字面量：s 为 set / map / empty，kids 按元素或键值交替存放。
         */
        CollectionLiteral,
        /**
         * 自增减：i 为步长正负一，type2 为前置标记，kids 保存目标。
         */
        Update,
        Destructure,
        AnnotationMarker,
        AnnotationDecl,
        AnnotationParam,
        AnnotationUse,
        AnnotationArg,
        MacroDefinition,      ///< 编译期宏定义，kids 保存参数组和模板。
        MacroParameters,      ///< 显式参数组，与不存在参数组区分。
        MacroParameter,       ///< 模板中的形参名字。
        MacroTemplate,        ///< 已解析语句与表达式尾项。
        MacroCall,            ///< 保留实参语法结构的编译期调用。
        MacroHole,            ///< 已绑定到宏形参的语法占位，不按文字替换名字。
        MacroGeneric,         ///< 泛型名称及显式推导来源。
        MacroImplement,       ///< 成员宏请求宿主类型实现的接口，type 保存类型实参。
        MacroMatch,           ///< 编译期语法类别匹配。
        MacroCategoryTest,    ///< `片段 is 类别`：在 `$if` 条件里做完整语法分类。
        MacroBranch,          ///< 语法匹配的有序候选分支。
        MacroRegex,           ///< 编译期原文正则匹配。
        MacroArgument,        ///< 同一原始实参的六类完整语法候选，保留原文及位置。
        MacroArgumentGroup,   ///< 一组显式括号实参。
        MacroArguments,       ///< 按书写顺序保存全部括号实参组。
        MacroExpansionFrame,  ///< 保存调用、定义及父展开的只读诊断来源，不进入运行时树。
        MacroVariadic,        ///< 变长实参的原始片段列表，不隐式转换为表达式。
        MacroLet,             ///< 宏展开期绑定，初始化和更新均要求常量。
        MacroFor,             ///< 编译期遍历变长片段，逐次绑定循环形参。
        MacroMetadata,        ///< 编译期有类型元数据描述符，禁止作为运行期值。
        MacroFieldFor,        ///< 遍历具体字段描述符的编译期模板。
        MacroCompileIf,       ///< 只选取常量条件分支的编译期模板。
        MacroPatternFragment,  ///< 已解析的 match 模式片段，只能插入模式位置。
        MacroWhile,           ///< 重复求值编译期条件；缺省条件时无条件重复。
        MacroBreak,           ///< 结束最近的宏循环。
        MacroContinue,        ///< 开始最近的宏循环的下一轮。
        MacroSet,             ///< 更新词法可见的编译期绑定。
    } kind = List;
    std::size_t sourceLine = 0;                         ///< 预处理后语法节点的起始行。
    std::size_t sourceColumn = 0;                       ///< 注解起始 token 的一基列号。
    std::size_t metadataLine = 0;                       ///< 折叠元数据属性的原声明行，零表示无独立声明来源。
    std::size_t metadataColumn = 0;                     ///< 元数据原声明的一基列号，与调用和定义来源分别保留。
    std::size_t macroDefinitionLine = 0;                ///< 展开前模板节点的原始行，不覆盖主诊断调用位置。
    std::size_t macroDefinitionColumn = 0;              ///< 展开前模板节点的原始列。
    std::uint32_t syntaxContext = 0;                    ///< 原始片段或宏展开的卫生上下文。
    std::uint32_t controlContext = UINT32_MAX;          ///< 首次展开时固定的控制来源；未展开节点沿用卫生上下文。
    std::uint32_t bindingIdentity = 0;                  ///< 声明及引用解析后的稳定绑定身份。
    std::uint32_t nameParameter = 0;                    ///< 声明名称来自的宏形参身份，零表示普通名字。
    std::uint32_t bindingContext = 0;                   ///< 被引用声明的上下文，供循环展开引用外层声明。
    std::size_t expansionLine = 0;                      ///< 引入当前模板的调用行，零表示原始源码。
    std::size_t expansionColumn = 0;                    ///< 引入当前模板的调用列。
    Memory::String expansionModule;                     ///< 引入当前模板的调用模块。
    int macroExpansion = -1;                            ///< 宏展开诊断帧，实参保持原有来源。
    int controlTarget = -1;                             ///< 降级时解析的控制出口语法身份，不持久化到标准库解析单元。
    std::shared_ptr<const lepus_macro::MetadataValue> compileMetadata;  ///< 编译期元数据的不可变快照，不写入标准库解析单元。
    Memory::Vector<int> annotations;                    ///< 附着于本声明的注解使用节点。
    Memory::Vector<Memory::String> noReplace;           ///< 编译期注解关闭自动推导的运算符接口名（`@OperatorDerive(Add)` → `Add`）。
    Memory::Vector<Memory::String> noRight;             ///< 编译期注解关闭右向推导的运算符接口名（`@OperatorRight(Add)` → `Add`）。
    Memory::Vector<MAnnotationValue> annotationValues;  ///< 按参数声明顺序归一后的常量。
    Memory::String s, s2;
    Memory::String abiLibrary;
    Memory::String abiSourceFile;
    Memory::String abiLength;
    Memory::String abiRelease;
    bool abiPacked = false;
    Memory::String exportSymbol;   ///< 显式原生导出符号，内部语言标签保持独立。
    Memory::String abiConvention;  ///< 编译器校验的 ABI 指令，空表示默认语言约定。
    bool unsafeRequired = false;   ///< 函数调用必须位于显式 unsafe 上下文。
    bool unsafeScope = false;      ///< 本块显式承担原始存储操作的前置条件。
    Memory::String module;
    /**
     * `inline` 顶层函数仅在声明它的模块内部可见，不进入模块导出表。
     */
    bool exported = false;  ///< 使用 export 标记的动态库公开函数。
    bool moduleLocal = false;
    bool reflectionBridge = false;      ///< 标记编译器生成的反射桥接节点。
    bool formattedOutputBridge = false; ///< 仅标准错误流归一化生成的调用可访问对应私有入口。
    bool generatedDeclaration = false;  ///< 由编译器自身的派生模板生成，允许内部辅助符号。
    bool nonCopyable = false;           ///< 禁用值复制：`@MoveOnly opcode`，或实现 Closeable 的结构体自动获得。
    MParameterPassing parameterPassing = MParameterPassing::Default;  ///< 具名函数的按值传参约定。
    long long i = 0;
    double d = 0.0;
    int guard = -1;                ///< match 分支的可选 bool 守卫。
    bool unsignedLiteral = false;  ///< 整数字面量是否显式带有小写 u 后缀。
    /**
     * 幅值为 2^63 的十进制字面量（`9223372036854775808`）：本身放不进 int64，
     * 只能被一元负号消费成 int64 最小值（`M_Un` 折叠时清掉此标记）；
     * 没有被取负的字面量在 `M_Compile` 开头仍报越界。
     */
    bool intMinMagnitude = false;
    bool checkedExpression = false;  ///< 完整表达式的副作用检查边界。
    bool returnExpression = false;   ///< return 带值控制表达式的隐藏结果声明或值出口。
    bool implicitExitMove = false;   ///< 编译器在离开内部拥有者作用域时生成的消费操作。
    int type = -1, type2 = -1;
    Memory::Vector<int> kids;
};

int M_New(int kind, Memory::String s = Memory::String(), long long i = 0, double d = 0.0);
int M_TypeKind(int kind, const Memory::String &name = Memory::String());
int M_TypeInt();
int M_TypeIntBits(int bits, int unsignedFlag);
int M_TypeBool();
int M_TypeChar();
int M_TypeFloatBits(int bits);
int M_TypeDouble();
int M_TypeString();
int M_TypeVoid();
int M_TypeStruct(int nameId);
/**
 * @brief 建立仅用于 match 载荷位置的具名类型模式。
 * @param type 类型池编号，负一表示任意类型。
 * @param nameId 绑定名称编号。
 * @return 模式节点编号。
 */
int M_TypedPattern(int type, int nameId);
/** @brief 建立不绑定名称的通配模式，返回节点编号。 */
int M_WildcardPattern();
/**
 * @brief 建立按引用接收的宏形参。
 * @param name 名称池编号。
 * @param mode 一表示只读引用，二表示可写引用。
 * @return 宏形参节点。
 */
int M_MacroReferenceParameter(int name, int mode);
/**
 * `(T1, T2, ...)`：异构定长元组类型（至少两个元素）。
 */
int M_TypeTuple(int typeList);
/**
 * @brief 包装元组中的显式类型项。
 * @param type 类型下标。
 * @return 语法节点。
 */
int M_TupleTypeItem(int type);
/**
 * @brief 在类型上下文解释共享元组语法。
 * @param items 项列表。
 * @return 元组类型下标。
 */
int M_TypeTupleSyntax(int items);
/**
 * `T*` / `T &const`：只读引用（读得到、写不了）。
 */
int M_TypePtr(int baseId);
/**
 * @brief 旧的裸星号写法（`int64* p` / `(int64*)x`）：记一条"改用 T &const / T &mut"的错。
 *
 * 解析期记下来、编译开始时统一报（`ResetState` 会清 g_error，解析期不能直接 Fail）。
 * 返回的还是"只读引用"类型，让解析能继续走完、把后面的错一起找出来。
 * @param baseId 元素类型。
 * @return 只读引用类型。
 */
/**
 * `T &mut`：可写引用（能写、能算术、有所有权）。
 */
int M_TypePtrMut(int baseId);
int M_TypePtrCell(int baseId);
/** 构造 `T &arc`（`std::core::Arc<T>`）。 */
int M_TypeArc(int baseId);
/** 构造 `T &weak`（`std::core::Weak<T>`）。 */
int M_TypeWeak(int baseId);
/** 构造 `T &atom`（`std::core::Atomic<T>`）。 */
int M_TypeAtom(int baseId);
/** 构造 `T &rwlock`（`std::core::RwLock<T>`）。 */
int M_TypeRwLock(int baseId);
/**
 * @brief `T[]`：**运行时长度数组**（`T[] a = new T[N];`）。
 *
 * 与 `T[N]`（编译期就把维度写死在数据区里）的区别：长度跟着对象走、下标检查
 * 读的是运行期存下来的元素个数，所以 `N` 可以是变量 —— 这就是"运行时可变的分配"。
 * @param elementId 元素类型。
 */
int M_TypeRuntimeArray(int elementId);
/**
 * @brief 构建匿名函数类型。
 * @param paramsId 无名称的形参类型列表。
 * @param returnTypeId 返回类型。
 * @return 类型池下标。
 */
int M_FunctionType(int paramsId, int returnTypeId);
/**
 * @brief 保存函数类型形参，变长形参使用列表表示。
 * @param typeId 形参类型。
 * @param variadic 是否为变长形参。
 * @return 节点池下标。
 */
int M_FunctionParameter(int typeId, int variadic);
/**
 * @brief 保存解析阶段发现的语义错误，交由检查阶段报告。
 */
int M_ParseBad(const Memory::String &message);
/**
 * `bint`：任意精度整数（值 = 运行期对象句柄）。
 */
int M_TypeBigInt();
/**
 * `bfloat`：任意精度十进制浮点（值 = 运行期对象句柄）。
 */
int M_TypeBigFloat();
/**
 * `obj`：**装箱格子**（值 = 运行期对象句柄：一个值 + 它的类型号）。
 */
int M_TypeObj();
/**
 * `file` / `proc`：宿主资源句柄。
 */
int M_TypeFile();
int M_TypeProc();
/**
 * `std::core::List<T>` / `std::core::Set<T>`：元素类型是 `elementId`。
 */
int M_TypeVec(int elementId);
int M_TypeSet(int elementId);
/**
 * `std::core::Map<K,V>`：键 `keyId`、值 `valueId`。
 */
int M_TypeMap(int keyId, int valueId);
int M_Dims1(int a);
int M_Dims2(int a, int b);
/**
 * @brief 将后续方括号中的维度追加到已有维度列表。
 * @param dims 已有维度列表编号。
 * @param next 待追加的维度列表编号。
 * @return 合并后的列表编号。
 */
int M_DimsAppend(int dims, int next);
/**
 * @brief 将逗号分隔的多维下标构造为连续索引节点。
 * @param base 被索引的表达式编号。
 * @param dims 下标表达式列表编号。
 * @return 最后一个索引节点编号。
 */
int M_IndexDims(int base, int dims);
int M_List();
/* 单元素也包成列表：`declarator_list` / `param_list` / `call_args` 的单项分支用它，
 * 否则 `$$ = $1` 会把"一个声明节点"当成列表，遍历 kids 时什么也拿不到。 */
int M_List1(int item);
/**
 * 两个元素包成列表（运算符重载的两个操作数用它）。
 */
int M_List2(int first, int second);
void M_ListAdd(int list, int item);
int M_BinOp(int kind, int left, int right);
int M_UnOp(int kind, int operand);
/**
 * @brief 构造 `move 表达式`：把操作数包成内部移动调用（`std::core::__move`）。
 * @param operand 被移动的位置表达式。
 * @retval 生成的语法节点在节点池中的编号。
 */
int M_Move(int operand);
int M_Name(const char *text);
int M_NameIdOf(const Memory::String &text);
int M_YieldName();
/* 运算符名（OPNAME 用序号取，动作语言里不写字符串字面量） */
int M_Op(int which);
/**
 * @brief **关键字当名字用**时的名字池下标（同样用序号取，动作里不写字符串字面量）。
 *
 * 目前只有一处：`o.set(x)` —— `set` 是容器类型的关键字（`std::core::Set<int>`），但它也是
 * `obj` 的方法名。**关键字 Token 的词法路径不填 `text` / `pName`**（固定字面量不碰
 * 词法器的 scratch 缓冲），所以在动作里拿 `$n` 只会得到零值 —— 必须走这张表。
 * @param which 序号（0 = `set`）。
 * @return 名字池下标。
 */
int M_KeywordName(int which);
int M_Int(long long value);
/* `true` / `false` / `null` 字面量 */
int M_Bool(int value);
int M_Null();
int M_Float(double value);
int M_Str(int stringId);
int M_ConcatStringLiterals(int leftId, int rightId);
/**
 * @brief 字符字面量 `'A'` / `'\n'`：一个独立的 `char` 字节值。
 *
 * `char` 与整数之间必须显式转换；输出使用 `std::putChar`。
 * @param textId 词法拿到的原文（带两侧单引号）在名字池里的下标。
 * @return Int 节点。
 */
int M_Char(int textId);
/**
 * @brief `s[起:止]`：字符串切片（半开区间，越界自动夹到范围内；止 < 0 = 到末尾）。
 *
 * 值是**新造出来的字符串**（堆上），所以语言侧不用写逐字节的循环 —— 拼接 / 切片 /
 * 格式化都交给运行时里那份 C++ 运行时（`__std_str_*`）。
 * @param base 被切的字符串。
 * @param begin 起始下标表达式。
 * @param end 结束下标表达式；-1 = 到末尾。
 * @return Slice 节点。
 */
int M_Slice(int base, int begin, int end);
int M_Var(int nameId);
int M_Bin(const char *op, int left, int right);
int M_Un(const char *op, int operand);
/**
 * @brief 构造 match 区间模式的包含端点标记 `=expr`。
 * @param operand 被标记的端点表达式。
 * @retval 带 `=` 运算符的一元节点；语义层识别模式时剥离该标记。
 */
int M_InclusiveEndpoint(int operand);
int M_Cast(int typeId, int value);
int M_Index(int base, int position);
int M_Member(int base, int fieldName);
/**
 * `value[0]` / `value[1]`：元组按编译期常量位置读取。
 */
int M_TupleMember(int base, int numberNode);
/**
 * `(value1, value2, ...)`：元组字面量。
 */
int M_Tuple(int values);
/**
 * @brief 构造集合或映射字面量节点。
 * @param kind 0 为空字面量，1 为 Set，2 为 Map。
 * @param values 元素列表或交替排列的键值列表。
 * @return 新表达式节点编号。
 */
int M_CollectionLiteral(int kind, int values);
int M_Arrow(int base, int fieldName);
int M_Call(int calleeName, int args);
/**
 * @brief 构造后缀调用；显式 Index 调用产生可读写的缓冲区索引节点。
 * @param callee 被调用的表达式节点。
 * @param args 实参列表节点。
 * @return 调用、构造器或显式缓冲区索引节点。
 */
int M_CallOn(int callee, int args);
/**
 * @brief `bint(表达式)`：构造一个大整数（十进制文本 / 整数 / 浮点）。
 *
 * `bint` 是**类型关键字**（不是普通函数名），所以它有自己一条表达式规则 +
 * 一个专用节点，而不是走"按函数名解析"那条路（那样还得把关键字塞进名字池）。
 * @param value 实参。
 * @return BigIntCtor 节点。
 */
int M_BigIntCtor(int value);
int M_BigFloatCtor(int value);
int M_Assign(int target, int value);
/**
 * @brief 将复合赋值 A op= B 展开为普通赋值 A = A op B。
 * @param kind 对应 M_BinOp 的二元运算编号。
 * @param target 赋值目标，同时作为二元运算的左操作数。
 * @param value 二元运算的右操作数。
 * @return 普通赋值节点；目标表达式的两处使用各自求值。
 */
int M_CompoundAssign(int kind, int target, int value);
/**
 * @brief 构造自增减节点。
 * @param delta 步长正负一。
 * @param prefix 是否前置。
 * @param target 可写目标。
 * @return 表达式节点。
 */
int M_Update(int delta, int prefix, int target);
/**
 * @brief 标记完整表达式的副作用检查边界。
 * @param expression 表达式节点。
 * @return 原表达式节点。
 */
int M_CheckUpdates(int expression);
int M_Block(int statements);
/**
 * @brief 保存函数类型和 fn 匿名函数共用的签名。
 * @param result 返回类型编号。
 * @param params 形参列表编号。
 * @return 签名节点编号。
 */
int M_FnSignature(int result, int params);
/**
 * @brief 校验无名形参并将共用签名转换为函数类型。
 * @param signature 签名节点编号。
 * @return 函数类型编号。
 */
int M_FnSignatureType(int signature);
/**
 * @brief 把后置函数类型的形参名擦掉，只留类型后转换为函数类型。
 *
 * `-> fn(T v) -> T` 这类写法里形参名只是给读者看的注解，擦掉后不进入类型身份；
 * 默认值不是注解，仍然报诊断。与 M_FnSignatureType（保留"只写类型"的硬要求）分工：
 * 后置写法宽容，前置写法 `int64 fn(int64 v)` 保持严格。
 *
 * @param signature 签名节点编号。
 * @return 函数类型编号。
 */
int M_FnSignatureTypeErased(int signature);
/**
 * @brief 校验具名形参并将签名和函数体转换为匿名函数。
 * @param signature 签名节点编号。
 * @param body 函数体节点编号。
 * @return 匿名函数节点编号。
 */
int M_FnSignatureLambda(int signature, int body);
/**
 * @brief 将语句块包装为只执行一次、使用 break 值退出的表达式。
 * @param block 语句块节点编号。
 * @return 带值出口的表达式节点编号。
 */
int M_BlockValue(int block);
int M_If(int cond, int thenBlock, int elifs, int elseBlock);
int M_Elif(int cond, int block);
int M_While(int cond, int body);
/* `do 块 while (条件);` */
int M_DoWhile(int body, int cond);
/* 分支表构造（`M_Match` 内部复用；`switch` 语法已删除，这里只服务 `match`）。 */
int M_Switch(int subject, int cases);
/* `match (表达式) { 模式 => { ... } }`：分支表是 Case 节点的列表，不要求显式 break。 */
int M_Match(int subject, int cases);
/**
 * @brief 构造循环或块退出，显式退出优先移动内部可写局部变量并复制外部变量。
 * @param value 退出表达式编号；负值表示退出最近循环而不产生结果。
 * @retval 生成的退出语句节点编号。
 */
int M_Break(int value);
/**
 * @brief 登记具名循环。
 * @param label 冒号左侧的标签语法节点。
 * @param loop 循环语法节点。
 * @return 已登记标签的循环节点或错误节点。
 */
int M_LabeledLoop(int label, int loop);
/**
 * @brief 构造以活动循环标签为目标的无值退出。
 * @param nameId 标签名称池编号。
 * @return 退出节点编号。
 */
int M_BreakNamed(int nameId);
/* 一个分支：value 是 case 的表达式（default 传 -1），stmts 是语句列表 */
int M_Case(int value, int stmts);
/**
 * 区间模式 `(a,b)` / `[a,b)` / `(a,b]` / `[a,b]`：`i` = 左闭*2 + 右闭。
 */
int M_Range(int lo, int hi, int loClosed, int hiClosed);
int M_For(int init, int cond, int inc, int body);
/**
 * @brief 为循环附加共享变量作用域的后备分支。
 * @param loop for 或 for-in 节点。
 * @param fallback 后备分支。
 * @return 原循环节点。
 */
int M_LoopElse(int loop, int fallback);
/**
 * `foreach ([T] v in source) { ... }`；typeId=-1 表示按 Iterator<R> 推导。
 */
int M_Foreach(int typeId, int nameId, int inNameId, int source, int body);
/**
 * `loop { ... }`：无限循环，也可作为由 `break value;` 定值的表达式。
 */
/**
 * @brief 构造单表达式分支。
 * @param value 分支值。
 * @return 块节点。
 */
int M_ValueBlock(int value);
/**
 * @brief 将条件语句转为有值表达式。
 * @param statement 条件节点。
 * @return 表达式节点。
 */
int M_IfValue(int statement);
/**
 * @brief 构造有值匹配表达式。
 * @param statement 匹配节点。
 * @return 带值出口节点。
 */
int M_MatchValue(int statement);
/**
 * @brief 从分支块构造匹配分支。
 * @param patterns 模式。
 * @param guard 守卫。
 * @param block 正文块。
 * @return 分支节点。
 */
int M_CaseBlock(int patterns, int guard, int block);
/**
 * @brief 插值复用核心 format 调用。
 * @param args 格式串与实参。
 * @return 调用节点。
 */
int M_FString(int args);
/**
 * @brief 构造作用域退出回调。
 * @param statement 延迟语句。
 * @return 登记节点。
 */
int M_Defer(int statement);
/**
 * @brief 校验 scope(exit) 并构造块式回调。
 * @param mode 退出模式。
 * @param block 正文。
 * @return 登记或诊断节点。
 */
int M_ScopeExit(int mode, int block);
/**
 * @brief 接口关联类型声明。
 * @param name 名称。
 * @return 声明节点。
 */
int M_AssociatedDecl(int name);
/**
 * @brief 实现类型提供关联类型。
 * @param name 名称。
 * @param type 具体类型。
 * @return 定义节点。
 */
int M_AssociatedDef(int name, int type);
/**
 * @brief 宏结果的目标类型检查入口。
 * @param type 目标类型。
 * @param value 结果表达式。
 * @return 检查节点。
 */
int M_CheckType(int type, int value);
/**
 * @brief 定长数组值字段。
 * @param type 元素类型。
 * @param name 字段名。
 * @param dims 常量维度。
 * @return 字段节点。
 */
int M_ArrayField(int type, int name, int dims);
int M_Loop(int body);
int M_Return(int value);
/**
 * @brief 将显式 return 的控制表达式脱糖为隐藏结果变量与普通返回。
 * @param value 返回表达式的节点编号。
 * @retval 普通返回或带隐藏声明的块节点。
 */
int M_ReturnValue(int value);
/**
 * @brief 在语句位置声明具有确定返回类型的函数值。
 * @param resultType 返回类型编号。
 * @param name 函数绑定名称编号。
 * @param params 参数列表编号。
 * @param body 函数体编号；负一表示只有声明。
 * @param capture 默认捕获方式，与 fn 的捕获枚举一致。
 * @retval 局部函数值声明节点。
 */
int M_NamedFunction(int resultType, int name, int params, int body, int capture);
/**
 * @brief 把 `fn` 前缀具名函数节点落成同名的局部闭包绑定。
 *
 * 具名函数与具名闭包在文法里共用同一条产生式：顶层直接当函数，
 * 语句位置经本函数落成闭包绑定。
 *
 * @param functionNode 具名函数节点（名字、返回类型、形参、函数体）。
 * @retval 局部函数值声明节点。
 */
int M_NamedFunctionOf(int functionNode);
int M_ExprStmt(int value);
/**
 * @brief 从与位与共享的具名类型前缀构造只读引用声明。
 * @param typeExpr 类型名称表达式。
 * @param nameId 声明名。
 * @param value 初始化式。
 * @param rest 同一声明中的后续声明列表，缺省 -1。
 * @return 局部声明节点；非法类型名称由语义检查拒绝。
 */
int M_ReadOnlyReferenceDecl(int typeExpr, int nameId, int value, int rest = -1);
/**
 * @brief 将共享表达式前缀解析为默认只读引用类型。
 * @param typeExpr 具名类型表达式。
 * @return 规范只读引用类型编号。
 */
int M_ReadOnlyReferenceType(int typeExpr);
/**
 * @brief 从与下标表达式共享的前缀构造运行时数组类型。
 * @param typeExpr 类型名称、限定类型名称或元组类型表达式。
 * @return 供声明、形参及引用共同使用的运行时数组类型编号。
 */
int M_RuntimeArrayType(int typeExpr);
/**
 * @brief 构造共享下标前缀的具名局部数组或数组引用声明。
 * @param typeExpr 元素类型语法节点。
 * @param declarations 声明项列表。
 * @param referenceKind 零为拥有数组，一为只读引用，二为可写引用。
 * @return 使用既有数组类型、借用和清理规则的局部声明节点。
 */
int M_RuntimeArrayDecl(int typeExpr, int declarations, int referenceKind);
int M_Decl(int nameId, int arrayDims, int init);
int M_Decl2(int nameId, int dims, int init);
/**
 * @brief `new`（count = -1）或 `new [count]`。
 *
 * **元素类型不写在 new 后面**：降级时从"被赋值的变量 / 字段的类型"取
 * （`T &mut p = new;` / `T a[] = new [n];`），所以 `new` 只能出现在声明或赋值里。
 *
 * 0.20.7 起 `new(实参)` 已删除：需要初值就写 `T v = T::create(实参);`（`static T create(...)` 工厂）。
 * @param count 元素个数表达式；-1 表示单个对象。
 */
int M_NewPtr(int count);
/**
 * @brief 构造调用：按目标类型展开一个结构体的构造函数体。
 *
 * 0.20.7 起有两个来源：
 *   * 用户语法 `T v = new(实参);`（类型由声明目标推，实参重载在降级时挑）；
 *   * `static T create(...)` 工厂体内部的展开（`NamedConstructorFactoryBody`）。
 * @param typeId 目标类型（-1 = 由降级阶段的声明目标决定）。
 * @param args 实参列表节点。
 * @param skipName 正在展开的那条工厂的修饰名（-1 = 不指定）。
 * @return Construct 节点。
 */
int M_Construct(int typeId, int args, int skipName);
/**
 * @brief 构造循环或块退出，显式退出优先移动内部可写局部变量并复制外部变量。
 * @param value 退出表达式编号；负值表示退出最近循环而不产生结果。
 * @retval 生成的退出语句节点编号。
 */
int M_Break(int value);
/**
 * @brief `continue;`：直接进入最内层循环的下一轮。
 *
 * `match` 不截获 `break`，也不影响 `continue` 的目标（就是外面那层循环）。
 */
int M_Continue();
/**
 * @brief 保留泛型闭包的类型参数声明。
 * @param nameId 类型参数名称。
 * @param constraint 可选接口约束的类型编号。
 * @param fallback 可选默认类型编号。
 * @return 参数语法节点。
 */
int M_GenericClosureParameter(int nameId, int constraint, int fallback);
/**
 * @brief 保留尚未单态化的泛型闭包语法树。
 * @param resultType 返回类型编号，负数表示推导。
 * @param generics 类型参数列表节点。
 * @param params 调用参数列表节点。
 * @param body 完整函数体节点。
 * @param groups 显式捕获分组节点，负数表示没有分组。
 * @param capture 默认捕获方式。
 * @return 泛型闭包语法节点。
 * @note 编译流程在进入值降级前由模板归一化生成具体函数。
 */
int M_GenericClosureSyntax(int resultType, int generics, int params, int body, int groups, int capture);
/**
 * @brief 保存带默认闭包的实例字段声明。
 * @param nameId 字段名称编号。
 * @param initializer 默认闭包表达式节点。
 * @return 字段声明节点。
 */
int M_ClosureField(int nameId, int initializer);
/**
 * @brief 保存泛型闭包的显式类型实参选择。
 * @param value 被选择的闭包表达式。
 * @param arguments 包含类型节点的列表。
 * @return 闭包选择表达式节点。
 */
int M_ClosureSelect(int value, int arguments);
int M_Field(int typeId, int nameId);
int M_StaticField(int typeId, int nameId);
/* opName = -1 是普通方法；否则是运算符的序号（`loperator+` / `roperator+`）。 */
int M_Method(int resultType, int nameId, int opName, int params, int body);
int M_StaticMethod(int resultType, int nameId, int params, int body);
int M_Constructor(int nameId, int params, int body);
/* 运算符重载：`C operator+ (左 left, 右 right)` —— resultType = C，
 * nameId = 名字（必须叫 `operator`），opName = 运算符序号，params = 两个形参。 */
int M_OperatorDef(int resultType, int nameId, int opName, int params, int body);
int M_Func(int resultType, int nameId, int params, int body);
int M_LifetimeRet();
int M_LifetimeTarget(int nameId);
int M_BorrowDirective(int target, int sources);
int M_LifetimeStatic(int names);
int M_LifetimeContract(int directives, int function);
void M_ReportLifetimeDiagnostics();
/**
 * @brief 标记需要向原生调用方导出的函数声明。
 * @param declaration 函数声明节点。
 * @return 标记后的原节点编号。
 */
int M_Export(int declaration);
/**
 * @brief 指定导出实现的原生 C 符号名。
 * @param symbol 字符串名称池编号。
 * @param declaration 函数实现节点。
 * @return 已标记实现或诊断节点。
 */
int M_ExportSymbol(int symbol, int declaration);
/**
 * @brief 标记不安全块或具有调用前置条件的函数。
 * @param node 语句块或函数声明节点。
 * @return 标记后的原节点。
 */
int M_Unsafe(int node);
/**
 * @brief 校验 ABI 编译器指令并附着于声明。
 * @param convention 字符串名称池编号。
 * @param declaration ABI 块或导出函数。
 * @return 校验后的原声明或诊断节点。
 */
int M_AbiDeclaration(int convention, int declaration);
/**
 * @brief 为外部签名应用逐函数 ABI 编译器指令。
 * @param convention 调用约定。
 * @param library 库路径。
 * @param symbol 原生符号名。
 * @param declaration 外部声明。
 * @return 已验证节点。
 */
int M_AbiImport(int convention, int library, int symbol, int declaration);
/**
 * @brief 配置当前编译是否生成允许无 main 的 BUILD 动态库。
 * @param enabled 为 true 时生成独立初始化和清理入口。
 */
void M_SetSharedLibrary(bool enabled);
/**
 * @brief 收集本次编译中 export 函数的实际四元式标签。
 * @return 未被覆盖的导出函数标签列表。
 */
Memory::Vector<Memory::String> M_BuildExports();
/**
 * @brief 建立 lambda 表达式。
 * @param resultType 返回类型。
 * @param params 形参列表。
 * @param body 函数体。
 * @param captureMode 0 只读引用、1 可写引用、2 拷贝、3 移动。
 * @return 表达式节点。
 */
int M_Lambda(int resultType, int params, int body, int captureMode);
/**
 * @brief 建立捕获列表分组。
 * @param mode 捕获方式。
 * @param names 名称列表。
 * @return 分组节点。
 */
int M_CaptureGroup(int mode, int names);
/**
 * @brief 建立混合捕获 lambda。
 * @param resultType 返回类型。
 * @param params 形参。
 * @param body 函数体。
 * @param groups 捕获列表。
 * @param defaultMode 未列出变量的默认捕获方式。
 * @return lambda 节点。
 */
int M_LambdaListed(int resultType, int params, int body, int groups, int defaultMode);
/**
 * `inline`：把普通函数标成模块内 API。
 */
int M_Inline(int declarationId);
/**
 * `T name(...);`：无函数体的宿主签名，运行时由 C++ 胶水表提供实现。
 */
int M_ExternFunc(int resultType, int nameId, int params);
int M_AbiFunc(int resultType, int nameId, int params, int symbolId);
/**
 * @brief 为 ABI 返回值登记复制完成后调用的宿主释放符号。
 * @param function ABI 函数节点编号。
 * @param release 释放符号字符串编号。
 * @return 原函数节点编号。
 */
int M_AbiOwned(int function, int release);
int M_AbiBufferFunc(int resultType, int nameId, int params, int symbolId, int lengthId);
int M_AbiSpec(int resultType);
int M_AbiBracket(int list, int kind, int first, int second);
int M_AbiBuild(int spec, int nameId, int params, int brackets);
int M_AbiBlock(int libraryId, int functionsId);
/**
 * `type Name = ABI类型;`：声明宿主类型的 运行时 表示。
 */
int M_HostType(int nameId, int abiTypeId);
/**
 * @brief 构造不透明胶水类型声明。
 * @param nameId 类型名称编号。
 * @param methods 创建、销毁及复制方法的列表。
 * @return 声明节点编号。
 */
int M_Opcode(int nameId, int methods);
/**
 * @brief 构造一个 opcode 生命周期绑定。
 * @param operation 零为创建、一为销毁、二为复制。
 * @param symbol 胶水函数名称编号。
 * @return 方法绑定节点编号。
 */
int M_OpcodeMethod(int operation, int symbol);
/**
 * @brief 为 opcode 声明禁用复制。
 * @param declaration 类型声明节点。
 * @return 标记后的节点编号。
 */
int M_NonCopyableOpcode(int declaration);
/**
 * @brief 标记 struct / enum 声明禁止普通值复制（`@MoveOnly` 注解）。
 * @param declaration 待标记的声明节点。
 * @return 原声明节点编号。
 */
int M_MoveOnlyDecl(int declaration);
/**
 * @brief 构造接口实现块 `impl [ ! ] Interface for Target { }`。
 * @param ifaceNameId 接口名称的编号。
 * @param targetNameId 目标类型名称的编号。
 * @param members 实现成员列表节点。
 * @param negative 否定实现（`impl !Send for X`）为 1，否则为 0。
 * @return 生成的语法节点编号。
 */
int M_ImplFor(int ifaceNameId, int targetNameId, int members, int negative);
/**
 * @brief 将限定引用节点（`module::Name`）折叠为名称池中的限定名。
 * @param refId 限定引用节点编号。
 * @return 名称池中的限定名编号。
 */
int M_QualifiedRefName(int refId);
/**
 * @brief 记录一条编译期注解（`@OperatorDerive(接口)` 或 `@OperatorRight(接口)`）。
 * @param interface 接口名的名字池编号。
 * @param kind 1 = 关掉全部自动推导，2 = 只关右向推导。
 * @return 指令节点编号。
 */
int M_OperatorSwitchDirective(int interface, int kind);
/**
 * @brief 把一串编译期注解依次挂到同一个结构体声明上。
 * @param switches `M_OperatorSwitchDirective` 建立的指令节点列表。
 * @param declaration 目标结构体声明。
 * @return 带全部指令元数据的声明节点编号。
 */
int M_OperatorSwitchList(int switches, int declaration);
/**
 * `extern cast Target(Source) = cpp_name;`：声明一条显式宿主转换。
 */
/**
 * `impl Host : Interface = cpp_name;`：用一个胶水函数实现单方法接口。
 */
int M_HostImpl(int ownerTypeId, int interfaceNameId, int functionNameId);
/**
 * @brief `struct 名字 : 接口1, 接口2 { … };`。
 * @param nameId 结构体名。
 * @param membersId 成员表。
 * @param interfacesId 继承的接口名列表（`iface_list` 的产物）；-1 = 没有继承。
 * @return StructDecl 节点。
 */
int M_Struct(int nameId, int members, int interfacesId);
int M_PackedStruct(int nameId, int qualifierId, int members, int interfacesId);
/**
 * @brief `impl Type { … };`：把成员方法/关联类型挂到目标类型上。
 * @param nameId 目标类型名在名称池中的编号。
 * @param members 成员表节点编号。
 * @retval 生成的语法节点在节点池中的编号。
 */
int M_Impl(int nameId, int members);
/**
 * `enum E { A, B(int x) };`：variants 是 EnumVariant 节点列表。
 */
int M_Enum(int nameId, int variants);
int M_EnumWithMethods(int nameId, int variants, int members, int interfacesId);
/**
 * 一个枚举变体；paramsId < 0 表示无载荷，否则复用形参列表表示命名载荷。
 */
int M_EnumVariant(int nameId, int paramsId);
/**
 * `E::Variant(args...)`；无括号变体传空参数列表。
 */
int M_EnumCtor(int enumNameId, int variantNameId, int argsId);
int M_Module(int nameId);
int M_Import(int nameId);
int M_QualifiedName(int leftNameId, int rightNameId);
int M_QualifiedRef(int leftRefId, int rightNameId);
int M_QualifiedType(int refId);
/**
 * @brief 解析多段限定容器类型。
 * @param refId 限定名。
 * @param first 元素或键。
 * @param second 值类型或 -1。
 * @return 类型编号。
 */
int M_QualifiedContainer(int refId, int first, int second);
int M_StdType(int moduleNameId, int kind);
int M_StdNamedType(int moduleNameId, int typeNameId);
int M_StdContainer(int moduleNameId, int kind, int firstType, int secondType);
/**
 * @brief 解析省略 std::core 限定名的容器类型。
 * @param name 名字编号。
 * @param first 元素或键。
 * @param second 值或 -1。
 * @return 类型编号。
 */
int M_ImplicitContainer(int name, int first, int second);
/**
 * @brief 解析限定的标准容器。
 * @param moduleNameId 模块名。
 * @param typeNameId 类型名。
 * @param firstType 元素或键。
 * @param secondType 值或 -1。
 * @return 类型编号。
 */
int M_StdContainerNamed(int moduleNameId, int typeNameId, int firstType, int secondType);
/**
 * `__typeTag(std::X)`：类型名参数按名字解析标准类型。
 */
int M_StdNumberCtor(int moduleNameId, int kind, int value);
/**
 * `result?`：取 Result::Ok 的值，Result::Fail 则从当前函数提前返回。
 */
int M_Try(int value);
/**
 * @brief `interface 名字 { 函数声明… };`：接口**只声明函数**（没有字段、没有函数体）。
 *
 * 接口是**编译期契约**：继承它的结构体必须把每个函数按同样的签名实现出来
 * （登记时逐个核对，漏了直接报错）。接口可以继承别的接口（见 `M_InterfaceInherit`）。
 * @param nameId 接口名。
 * @param membersId 函数声明表（`iface_member_list` 的产物）。
 * @return InterfaceDecl 节点。
 */
int M_Interface(int nameId, int membersId);
/**
 * @brief `interface A : B, C { … };` —— 带基接口的接口声明。
 * @param nameId 接口名。
 * @param basesId 基接口名列表（`iface_list` 的产物）。
 * @param membersId 函数声明表（`iface_member_list` 的产物）。
 * @return InterfaceDecl 节点（`i` 记基接口名列表）。
 */
int M_InterfaceInherit(int nameId, int basesId, int membersId);
/**
 * @brief 接口方法：`int area();` 或 `int area() { ... }`。
 * @param resultType 返回类型。
 * @param nameId 函数名。
 * @param params 形参表。
 * @param body 默认方法体的节点编号，抽象方法为 -1。
 * @return 一个 MethodDef 节点（`kids` = {形参表, 方法体}）。
 */
/**
 * @brief 构造编译期静态接口要求。
 * @param resultType 返回类型。
 * @param nameId 名称。
 * @param params 参数。
 * @return 方法节点。
 */
int M_StaticIfaceMethod(int resultType, int nameId, int params);
int M_IfaceMethod(int resultType, int nameId, int params, int body);
int M_InterfaceFieldRejected(int nameId);
/**
 * @brief `__typeTag(类型)`：这个类型的**编号**（编译期就折成一个整数）。
 * @param typeId 类型池下标。
 * @return NameOf 节点。
 */
int M_TypeTagType(int typeId);
/**
 * @brief 查询原始存储所需的已解析类型布局。
 * @param typeId 类型编号。
 * @param alignment 非零时查询对齐，否则查询大小。
 * @return 原始布局查询节点。
 */
int M_RawLayout(int typeId, int alignment);

int M_Param(int typeId, int nameId);
int M_ParameterPassing(int paramId, int moveOnly);
/**
 * @brief 保存形参默认表达式。
 * @param paramId 形参节点。
 * @param exprId 默认值表达式。
 * @return 形参节点。
 */
int M_DefaultParam(int paramId, int exprId);
int M_VariadicParam(int typeId, int nameId);
/**
 * 全局声明：typeId = 类型池下标，constFlag 非 0 表示不可变变量（declare 到全局）。
 */
int M_GlobalDecl(int typeId, int declarators, int constFlag);
/**
 * 局部声明：与全局同一套 declarator，但发成 `(decl, T, local, x)`（按调用帧开槽）。
 */
int M_LocalDecl(int typeId, int declarators, int constFlag);
/**
 * @brief 由后置类型声明 `let name : T = init;` 构造局部声明节点。
 * @param nameId 声明名编号。
 * @param typeId element_type 给出的显式类型编号。
 * @param init 初始化表达式编号，负一表示无初值。
 * @return 与 `T name = init;` 等价的局部声明节点编号。
 */
int M_LocalDeclTyped(int nameId, int typeId, int init, int kind);
/**
 * @brief 由后置类型声明 `let name : T = init;` 构造全局声明节点。
 * @param nameId 声明名编号。
 * @param typeId element_type 给出的显式类型编号。
 * @param init 初始化表达式编号，负一表示无初值。
 * @return 与 `T name = init;` 等价的全局声明节点编号。
 */
int M_GlobalDeclTyped(int nameId, int typeId, int init, int kind);
void M_SetPending(int typeId);
int M_PendingType();
/**
 * 把类型（与 `const` 标记）补写到一组声明节点上（声明规则在**外层**才知道）。
 */
void M_SetDeclType(int declaratorList, int typeId, int constFlag);
void M_SetProgram(int topList);

/**
 * @brief 查询当前单态化会话是否登记了该泛型名。
 * @param name 词法器识别出的类型名。
 * @return 已登记时返回 true。
 */
bool M_IsKnownGenericName(std::string_view name);
bool M_IsKnownRawPointerType(std::string_view name);

/**
 * @brief 语义检查与 AST 降级，供原生 LLVM 后端直接访问。
 * @param moduleName 显式兼容导出的模块名称。
 * @param outPrefix 显式兼容导出的产物前缀，正常 BUILD 不在此处写出中间文件。
 * @param run 兼容调用方的语义绑定开关，不在此处执行程序。
 * @param emitBinary 非 0 时把四元式三件套写到 `<前缀>`。
 * @param inputText  已废弃：输入一律来自标准输入；传空指针即可。
 * @return 0 成功；失败时 M_LastError() 给出原因。
 */
int M_Compile(const char *moduleName, const char *outPrefix, int run, int emitBinary,
              const char *inputText);
/**
 * @brief 取得最近一次成功语义检查后的后端 AST。
 * @return AST 指针；在下一次编译前有效。
 */
const ast::Program *M_BuildSyntax();
/**
 * @brief 当前竞技场里的语法节点数（装完预编译单元后即为标准库段的节点数）。
 * @return 节点数。
 */
std::size_t M_NodeCount();
/**
 * @brief 把竞技场里 `[0, nodeLimit)` 这一段解析产物写成标准库预编译单元。
 * @param out 接收单元字节的输出流。
 * @param nodeLimit 只序列化编号小于它的节点，其余（用户代码）不进单元。
 * @retval 写入成功返回 true；解析期已经攒下诊断时不写单元（返回 false），
 *         免得把一次带错的解析结果固化下来。
 */
bool M_WriteStandardUnit(std::ostream &out, std::size_t nodeLimit);
/**
 * @brief 读入标准库预编译单元，把它装载成当前竞技场的前缀。
 * @param in 单元字节输入流。
 * @retval 装载成功返回 true；字节不是本版编译器写的单元时返回 false，竞技场保持原样。
 * @note 之后解析用户源码得到的节点编号从装载后的节点数往后排，与一次性解析整段源码一致。
 */
bool M_ReadStandardUnit(std::istream &in);
/**
 * @brief 写出当前独立标准模块的解析状态和原始来源。
 * @param out 模块二进制输出流。
 * @return 仅含合法内嵌来源且写入成功时返回 true。
 */
bool M_WriteModuleUnit(std::ostream &out);
/**
 * @brief 按当前来源映射重定位并追加独立标准模块。
 * @param in 模块二进制输入流。
 * @return 完整校验并发布成功时返回 true，失败保留当前状态。
 */
bool M_AppendModuleUnit(std::istream &in);
/**
 * @brief 取当前顶层声明编号表。
 * @return 顶层声明节点编号，按声明顺序。
 */
Memory::Vector<int> M_TopLevelIds();
/**
 * @brief 把一段顶层声明放回当前顶层表的前面。
 * @param prefix 要前置的顶层声明编号。
 * @note 分两段解析时，后一段的语义动作会清空顶层表（`M_SetProgram`），靠这一笔把前一段
 *       （标准库段或预编译单元）的声明补回前面，顺序与一次性解析整段源码一致。
 */
void M_PrefixTopLevel(const Memory::Vector<int> &prefix);
/**
 * @brief 给 `[from, 末尾)` 的节点整体加上行号偏移。
 * @param from 起始节点编号（含）。
 * @param lines 要加的行数：等于预编译单元对应的标准库行数。
 * @note 分两段解析时，后一段自己从第一行开始数行号，要靠这一笔翻回合并源码里的行号。
 */
void M_ShiftNodeLines(std::size_t from, std::size_t lines);
/**
 * @brief 取当前尚未转入诊断表的解析期诊断条数。
 * @return 条数。
 * @note 分两段解析时用它在标准库段解析结束后划一道线：这道线之后的诊断都属于用户段，
 *       行号要按标准库的行数平移。
 */
std::size_t M_ParseDiagnosticCount();
/**
 * @brief 给第 `from` 条及之后的解析期诊断整体加上行号偏移。
 * @param from 起始诊断下标（含）。
 * @param lines 要加的行数。
 * @note 解析期诊断（`PushParseDiagnostic` / 解析期 `Fail`）记的是当时语法动作的行号，
 *       用户段单独解析时从 1 重新数；降级期的诊断走节点行号（已被 `M_ShiftNodeLines`
 *       平移过），不能再动，所以这里只平移解析期落下的那部分。
 */
void M_ShiftParseDiagnostics(std::size_t from, std::size_t lines);
/**
 * 设置下一次 M_Compile 执行时传给 `main(std::core::List<std::core::String>)` 的参数。
 */
void M_SetSourceFiles(const Memory::Vector<Memory::String> &files, const Memory::String &fallback);
void M_SetProgramArguments(int argc, const char *const *argv);
void M_SetThreadsEnabled(int enabled);
/**
 * @brief 设置原生调试信息捕获，保留必要的宏来源并关闭不适合单步的快速路径。
 * @param enabled 非零时保留调试元数据。
 * @return 无。
 */
void M_SetDebugEnabled(int enabled);
/**
 * 设置下一次 M_Compile 执行的指令条数上限；0 表示不设上限（缺省）。
 */
void M_SetStepLimit(std::size_t limit);
void M_SetRuntimeMemory(std::size_t bytes);
std::size_t M_RuntimePeakBytes();
/**
 * 为后续 M_Compile 执行挂接 C++ 胶水函数；传 nullptr 取消。
 */
void M_SetNativeRegistry(const runtime::NativeRegistry *registry);
const char *M_LastError();

/* Token → 语义值：数字 / 浮点看**词素原文**（`2.0` 这种浮点不能用 `value`，它是 int32），
 * 标识符与字符串登记进名字池后取下标。C++17 的 Token 有 type / value / text / name / pName。 */
#define PARSER_USER_TOKEN_VALUE(pToken)                            \
    M_TokenValue((int)((pToken)->type), (double)((pToken)->value), \
                 (pToken)->pName, Memory::String((pToken)->text), (pToken)->line, (pToken)->column)

int M_TokenValue(int tokenType, double number, const char *pName, Memory::String text,
                 std::size_t line = 0, std::size_t column = 0);

/**
 * @brief 设置当前归约起始行。
 * @param line 预处理后的行号。
 */
void M_SetReductionLine(std::size_t line);
#define PARSER_USER_REDUCTION_LINE(line) M_SetReductionLine(line)
/**
 * @brief 设置源码行映射。
 * @param lines 逐行原始行号。
 */
void M_SetSourceLines(const Memory::Vector<std::size_t> &lines);

/**
 * @brief 仅完成前端检查，不生成文件或执行。
 * @param enabled 是否启用。
 */
void M_SetCheckOnly(bool enabled);
/**
 * @brief 设置本次编译的注解与反射开关；失败时重置为关闭。
 * @param enabled 是否请求开启。
 * @return 前端和实际运行时均支持时返回 true。
 */
bool M_SetReflectionEnabled(bool enabled);
/**
 * @brief 首个语义错误的预处理行号；由驱动映射到实际源文件。
 * @return 一基行号。
 */
std::size_t M_LastErrorLine();

/**
 * @brief 声明局部元组解构。
 * @param bindings 绑定树。
 * @param value 元组表达式。
 * @return 语法节点。
 */
int M_Destructure(int bindings, int value);
/**
 * @brief 从表达式列表构造普通语句或元组解构赋值。
 * @param expressions 一个表达式，或以赋值表达式结束的目标列表。
 * @return 表达式语句或解构赋值节点编号。
 */
int M_AssignTuple(int expressions);
/**
 * @brief 创建忽略元素绑定。
 * @return 占位节点。
 */
int M_DestructureIgnore();
/**
 * @brief 创建带 bool 守卫的模式分支。
 * @param patterns 模式。
 * @param guard 条件。
 * @param statements 分支正文。
 * @return 分支节点。
 */
int M_CaseGuard(int patterns, int guard, int statements);

/**
 * @brief 创建注解声明。
 * @param marker 起始 token 节点。
 * @param name 限定名称。
 * @param params 参数表。
 * @return 声明节点。
 */
int M_AnnotationDecl(int marker, int name, int params);
/**
 * @brief 创建注解参数。
 * @param name 参数名。
 * @param type 类型。
 * @param value 默认表达式或 -1。
 * @return 参数节点。
 */
int M_AnnotationParam(int name, int type, int value);
/**
 * @brief 创建注解使用。
 * @param marker 起始 token 节点。
 * @param name 限定名称。
 * @param args 实参表。
 * @return 使用节点。
 */
int M_AnnotationUse(int marker, int name, int args);
/**
 * @brief 创建注解实参。
 * @param name 命名实参名或 -1。
 * @param value 表达式。
 * @return 实参节点。
 */
int M_AnnotationArg(int name, int value);
/**
 * @brief 将注解表挂到声明。
 * @param annotations 注解表。
 * @param declaration 声明。
 * @return 原声明节点。
 */
int M_Annotated(int annotations, int declaration);
/**
 * @brief 获取首条语义错误的精确列号，普通语义诊断为零。
 * @return 一基列或零。
 */
std::size_t M_LastErrorColumn();

/**
 * @brief 读取编译器 AST 节点；仅用于编译器内元数据生成与验证，不是 LEPUS 运行时反射接口。
 * @param id 已有语法节点下标。
 * @return 只读节点；非法下标抛出 out_of_range。
 */
const MNode &M_ParsedNode(int id);

/**
 * @brief 单条前端诊断，源码行列按预处理输入保存。
 */
struct MDiagnostic
{
    Memory::String message;
    std::size_t line = 0, column = 0;
};
/**
 * @brief 获取本次编译收集的全部诊断。
 * @return 按发现顺序保存的诊断列表。
 */
const Memory::Vector<MDiagnostic> &M_Diagnostics();

/**
 * @brief 获取本次编译的非致命警告。
 * @return 按发现顺序保存、已去重的警告列表。
 */
const Memory::Vector<MDiagnostic> &M_Warnings();
#line 1471 "lepus_parser_user.h"
#line 1424 "source/.lepus-build.gram"
#ifndef LEPUS_MACRO_AST_HPP
#define LEPUS_MACRO_AST_HPP

/**
 * @brief 构建编译期条件循环或无条件循环。
 * @param condition 条件节点，负数表示无条件循环。
 * @param body 待重复展开的模板。
 * @return 宏循环节点编号。
 */
int M_MacroWhile(int condition, int body);

/**
 * @brief 构建宏循环退出指令。
 * @param continuation 为真时继续下一轮，否则结束循环。
 * @return 宏循环退出节点编号。
 */
int M_MacroLoopExit(bool continuation);

/**
 * @brief 构建编译期绑定更新。
 * @param name 名称池编号。
 * @param value 待求值的表达式。
 * @return 宏绑定更新节点编号。
 */
int M_MacroSet(int name, int value);

/**
 * @brief 构造宏形参组，保留有无圆括号的区别。
 * @param names 形参节点列表。
 * @return 参数组节点编号。
 */
int M_MacroParameters(int names, int opening = '(');
/**
 * @brief 追加显式参数组，保留组的类型与顺序。
 * @param groups 已有组结构。
 * @param group 待追加组。
 * @return 合并的参数组结构。
 */
int M_MacroParameterGroups(int groups, int group);
/**
 * @brief 构造一个宏形参，不创建运行时变量。
 * @param name 名称池编号。
 * @return 形参节点编号。
 */
int M_MacroParameter(int name, bool variadic = false);
/**
 * @brief 在宏形参上保存显式片段类别，保留引用和名称身份。
 * @param parameter 宏形参节点编号。
 * @param category 类别名称池编号。
 * @return 原形参节点编号。
 */
int M_MacroCategoryParameter(int parameter, int category);
/**
 * @brief 构造只读宏常量声明。
 * @param name 声明名称。
 * @param type 显式类型编号，负数表示推导。
 * @param initializer 编译期初始化式。
 * @return 声明节点编号。
 */
int M_MacroLet(int name, int type, int initializer);
/**
 * @brief 构造编译期片段列表循环。
 * @param variable 循环参数名称。
 * @param source 变长参数名称。
 * @param body 循环模板。
 * @return 循环节点。
 */
int M_MacroFor(int variable, int source, int body);
/**
 * @brief 构造字段描述符的编译期循环。
 * @param variable 迭代变量名称。
 * @param source 字段集合查询表达式。
 * @param body 每个字段对应的模板。
 * @return 新节点编号。
 */
int M_MacroFieldFor(int variable, int source, int body);
/**
 * @brief 构造等长变参组的同步重复。
 * @param variables 迭代变量列表。
 * @param sources 变参来源名称列表。
 * @param body 每组对应的模板。
 * @return 新节点编号。
 */
int M_MacroZip(int variables, int sources, int body);
/**
 * @brief 构造编译期常量条件。
 * @param condition 条件表达式。
 * @param yes 条件成立时的模板。
 * @param no 条件不成立时的模板，可省略。
 * @return 新节点编号。
 */
int M_MacroCompileIf(int condition, int yes, int no);

/** @brief 构造仅在宏类型模式中匹配一个类型实参的通配符。 */
int M_MacroTypeWildcard();
/**
 * @brief 保存通用类型应用，保持语法分类独立于模板是否声明。
 * @param name 类型名称池编号。
 * @param arguments 类型项节点列表。
 * @return 类型池编号。
 */
int M_AstGenericType(int name, int arguments);
/**
 * @brief 构造一层可读或可写裸指针的类型应用。
 * @param element 所指元素的类型池编号。
 * @param writable 非零时允许写入所指元素。
 * @return 裸指针的类型池编号。
 */
int M_RawPointerType(int element, int writable);
/**
 * @brief 从限定名称表达式保存通用类型应用。
 * @param name 限定名称表达式。
 * @param arguments 类型项节点列表。
 * @return 类型池编号。
 */
int M_QualifiedAstGenericType(int name, int arguments);
/**
 * @brief 保存类型应用限定的静态成员，不在语法分类时实例化该类型。
 * @param type 类型池编号。
 * @param member 成员名称池编号。
 * @return 限定成员表达式编号。
 */
int M_AstTypeQualifiedRef(int type, int member);
/**
 * @brief 构造已解析的宏模板，表达式尾项不加括号。
 * @param statements 语句节点列表。
 * @param expression 可选末尾表达式，负值表示仅语句。
 * @return 模板节点编号。
 */
int M_MacroTemplate(int statements, int expression);
/**
 * @brief 构造多行宏定义，不执行文本替换。
 * @param name 宏名称池编号。
 * @param parameters 参数组节点，负值表示没有参数组。
 * @param body 宏模板节点。
 * @param generics 宏泛型参数列表。
 * @return 宏定义节点编号。
 */
int M_MacroDefinition(int name, int parameters, int body, int generics);
/**
 * @brief 保存宏的显式结果类别，不将声明模板当作运行期表达式。
 * @param name 宏名称。
 * @param parameters 形参组。
 * @param body 已解析模板。
 * @param generics 类型参数。
 * @param category 结果类别名称池编号；负一表示声明结果。
 * @return 宏定义节点。
 */
int M_MacroResultDefinition(int name, int parameters, int body, int generics, int category);
/**
 * @brief 构造宏调用，保留完整实参 AST。
 * @param name 含美元前缀的名称池编号。
 * @param arguments 实参节点列表，负值表示没有参数组。
 * @return 宏调用节点编号。
 */
int M_MacroCall(int name, int arguments);
/**
 * @brief 保存宏泛型名称及可选的实参类型推导来源。
 * @param name 泛型名称池编号。
 * @param source 来源形参名称，-1 表示隐式结果上下文，`res` 表示显式结果来源。
 * @return 泛型参数节点。
 */
int M_MacroGeneric(int name, int source);

/**
 * @brief 构造成员宏的接口集成请求。
 * @param type 接口类型编号，可以包含宏类型参数。
 * @return 保留到宿主接口登记阶段的请求节点。
 */
int M_MacroImplement(int type);
/**
 * @brief 保存显式泛型调用，不在解析期选择具体类型。
 * @param name 带美元前缀的宏名。
 * @param types 显式类型参数列表。
 * @param arguments 实参列表，负值表示无参数组。
 * @return 调用节点。
 */
int M_MacroTypedCall(int name, int types, int arguments);
/**
 * @brief 建立实际参数组，括号类别由文法明确给出。
 * @param arguments 已解析表达式或原文片段引用的列表。
 * @param opening 左括号字符。
 * @return 参数组编号。
 */
int M_MacroCallGroup(int arguments, int opening);
/**
 * @brief 将文法读取的全部实参组关联到宏调用。
 * @param name 宏名称池编号。
 * @param groups 按源顺序保存的参数组列表。
 * @param types 类型参数列表，负值表示未显式提供。
 * @return 调用节点编号。
 */
int M_MacroGroupedCall(int name, int groups, int types);
/**
 * @brief 保存词法边界层捕获的原文引用，不将片段误当运行时标识符。
 * @param marker 内部片段引用在名称池中的编号。
 * @return 片段引用节点编号。
 */
int M_MacroFragmentReference(int marker);
/**
 * @brief 创建语法类别匹配分支，空类别表示兜底。
 * @param category 类别名称池编号，负值表示兜底。
 * @param body 分支模板。
 * @return 分支节点。
 */
int M_MacroBranch(int category, int body);
/**
 * @brief 将一个候选分支放到后续分支之前，保持源代码顺序。
 * @param branch 当前分支节点。
 * @param rest 后续分支列表。
 * @return 有序分支列表。
 */
int M_MacroBranches(int branch, int rest);
/**
 * @brief 把后续分支追加到已有候选列表末尾，保持源代码顺序。
 * @param list 已有候选列表。
 * @param branch 追加的候选分支。
 * @return 追加后的列表。
 */
int M_MacroAppendBranch(int list, int branch);
/**
 * @brief 建立只在编译期执行的语法类别匹配。
 * @param parameter 待匹配参数名。
 * @param branches 有序候选分支。
 * @return 匹配节点。
 */
int M_MacroMatch(int parameter, int branches);
/**
 * @brief 建立 `片段 is 类别` 条件，作为 `$if` 条件的组成项在宏展开期求值。
 * @param parameter 片段名。
 * @param category 类别关键字编号。
 * @return 类别测试节点。
 */
int M_MacroCategoryTest(int parameter, int category);
/**
 * @brief 建立正则匹配节点并保留尚未解码的语言字符串。
 * @param parameter 待匹配参数名。
 * @param pattern 字符串名称池编号。
 * @param body 成功分支模板。
 * @param otherwise 可选兜底模板，负值表示不存在。
 * @return 正则节点。
 */
int M_MacroRegex(int parameter, int pattern, int body, int otherwise);
/**
 * @brief 保存完整 match 模式候选，不把模式当作运行期表达式求值。
 * @param patterns 有序模式列表，支持单模式与备选标签。
 * @return 仅供宏替换使用的模式包装节点。
 */
int M_MacroPatternFragment(int patterns);
#endif
#line 1723 "lepus_parser_user.h"

