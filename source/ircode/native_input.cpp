/**
 * @file native_input.cpp
 * @brief 宿主标准输入与逐行读取。
 */
#include "runtime_internal.hpp"

namespace runtime
{
using namespace runtimeDetail;
namespace runtimeDetail
{
/**
 * @brief `LEPUS_NO_STDIN_INPUT=1` 时不做标准输入兜底。
 *
 * 门禁（`check.sh` 等）靠它保证确定性：样例缺输入时必须照旧报"输入不够"，
 * 而不是停下来等标准输入。
 * @return 关掉兜底返回 true。
 */
bool stdinInputDisabled()
{
    const char *flag = std::getenv("LEPUS_NO_STDIN_INPUT");
    return flag != nullptr && flag[0] != '\0' && flag[0] != '0';
}

/**
 * @brief 本进程已经从标准输入消费的输入项数。
 * @return 已消费项数的引用；用于"第 N 项缺失"类诊断与计数。
 */
std::size_t &consumedInputItems()
{
    static std::size_t count = 0;
    return count;
}

/**
 * @brief 从当前平台输入源取一个字节。
 * @return 读到的字节或 EOF。
 */
int nativeInputByte()
{
    return std::getchar();
}

/**
 * @brief 从标准输入提取下一个以空白分隔的文本字段，并累加已消费项数。
 *
 * 禁用标准输入兜底时直接返回 false；其余情况下跳过前导空白并读到下一个空白或 EOF，
 * 使调试时可直接输入，也可通过管道喂入数据。
 * @param ctx 原生调用上下文，本函数不使用。
 * @param out 输出：读到的这一项文本。
 * @return 取到非空字段返回 true，遇到 EOF 或禁用兜底返回 false。
 */
bool nextInputText(NativeContext &ctx, Memory::String *out)
{
    (void)ctx;
    if (stdinInputDisabled())
    {
        return false;
    }
    int character = 0;
    while ((character = nativeInputByte()) != EOF && std::isspace(static_cast<unsigned char>(character)))
    {
    }
    if (character == EOF)
    {
        return false;
    }
    Memory::String item;
    while (character != EOF && !std::isspace(static_cast<unsigned char>(character)))
    {
        item += static_cast<char>(character);
        character = nativeInputByte();
    }
    if (item.empty())
    {
        return false;
    }
    *out = item;
    ++consumedInputItems();
    return true;
}

/**
 * @brief 读取原生输入所需的文本数据，并在堆上分配为运行时字符串。
 * @param ctx 原生调用上下文，提供堆与运行错误接收器。
 * @param args 本操作不使用实参。
 * @return 新字符串槽；输入不足时记录"输入不够"并返回零。
 */
Slot readText(NativeContext &ctx, const Memory::Vector<Slot> &)
{
    Memory::String text;
    if (!nextInputText(ctx, &text))
    {
        ctx.error = "输入不够（第 " + Memory::toString(consumedInputItems() + 1u) + " 项缺失）";
        return Slot::fromInt(0);
    }
    return Slot::fromInt(static_cast<std::int64_t>(nativeAllocString(ctx, text)));
}

/**
 * @brief 从标准输入读取完整行，保留空格。
 * @param ctx 调用上下文。
 * @param line 输出行，不含 LF/CRLF。
 * @return 是否读到一行，EOF 返回 false。
 */
bool nextInputLine(NativeContext &ctx, Memory::String &line)
{
    (void)ctx;
    line.clear();
    if (stdinInputDisabled()) return false;
    bool any = false, terminated = false;
    for (int byte = nativeInputByte(); byte != EOF; byte = nativeInputByte())
    {
        any = true;
        if (byte == '\n')
        {
            terminated = true;
            break;
        }
        if (byte == 0)
        {
            ctx.error = "readLine 不接受零字节，String 不能包含内嵌零字节";
            return false;
        }
        line += static_cast<char>(byte);
    }
    if (terminated && !line.empty() && line.back() == '\r') line.pop_back();
    return any;
}
/**
 * @brief 读取一行标准输入，EOF 返回空串。
 * @param ctx 调用上下文，提供堆与运行错误接收器。
 * @param args 本操作不使用实参。
 * @return 新分配的运行时字符串槽。
 */
Slot inputReadLine(NativeContext &ctx, const Memory::Vector<Slot> &)
{
    Memory::String line;
    nextInputLine(ctx, line);
    return Slot::fromInt(static_cast<std::int64_t>(nativeAllocString(ctx, line)));
}
/**
 * @brief 查询标准输入 EOF 状态，禁用输入兜底时视作已结束。
 * @param ctx 原生调用上下文，本查询不修改上下文。
 * @param args 本操作不使用实参。
 * @return 到达 EOF 或禁用输入时返回整数一，否则返回零。
 */
Slot inputAtEnd(NativeContext &ctx, const Memory::Vector<Slot> &)
{
    (void)ctx;
    return Slot::fromInt(stdinInputDisabled() || std::feof(stdin) ? 1 : 0);
}

/**
 * @brief 标准输入是不是交互式终端——决定 `__std_pause` 要不要真的停下来等。
 * @return 标准输入连接到终端时返回 true，重定向、管道或非终端时返回 false。
 */
bool standardInputIsInteractive()
{
#ifdef _WIN32
    return _isatty(_fileno(stdin)) != 0;
#else
    return isatty(STDIN_FILENO) != 0;
#endif
}

/**
 * @brief `__std_pause() -> 0`：调试用"临时停一下"，等到一行输入再继续（`std::core::pause()` 降到它）。
 *
 * **只在交互式终端里真的停**：标准输入不是终端（重定向、管道、CI、嵌入式宿主）时立刻返回，
 * 所以回归样例和自动化跑批不会被它挂住。停下时提示走 stderr，不污染程序的 stdout；
 * 读到的内容直接丢弃（它是"按回车继续"，不是数据输入——要数据请用 `std::core::inputLine`）。
 * @param ctx 原生调用上下文，本操作不使用。
 * @param args 本操作不使用实参。
 * @return 固定返回零。
 */
Slot pauseForDebug(NativeContext &, const Memory::Vector<Slot> &)
{
    if (standardInputIsInteractive())
    {
        std::fflush(stdout);
        std::fputs("stackvm：按回车继续…", stderr);
        std::fflush(stderr);
        int character = 0;
        while ((character = nativeInputByte()) != '\n' && character != EOF) {}
    }
    return Slot::fromInt(0);
}

/**
 * @brief 取得下一段可供类型转换的输入文本，不足时记录"输入不够"诊断。
 * @param ctx 原生调用上下文，提供运行错误接收器。
 * @param name 调用方名称，当前未参与诊断。
 * @param value 输出：读到的输入文本。
 * @return 取到输入返回 true，输入不足返回 false。
 */
bool takeInput(NativeContext &ctx, const char *name, Memory::String *value)
{
    (void)name;
    if (!nextInputText(ctx, value))
    {
        ctx.error = "输入不够（第 " + Memory::toString(consumedInputItems() + 1u) + " 项缺失）";
        return false;
    }
    return true;
}

/**
 * @brief 读取输入并转换为有符号十进制整数。
 * @param ctx 原生调用上下文，提供运行错误接收器。
 * @param args 本操作不使用实参。
 * @return 解析得到的整数槽；输入不足或格式非法时记录运行错误并返回零。
 */
Slot inputInt(NativeContext &ctx, const Memory::Vector<Slot> &)
{
    Memory::String text;
    if (!takeInput(ctx, "inputInt", &text)) return Slot::fromInt(0);
    std::int64_t value = 0;
    const auto parsed = std::from_chars(text.data(), text.data() + text.size(), value, 10);
    if (parsed.ec != std::errc() || parsed.ptr != text.data() + text.size())
    {
        ctx.error = "std::core::inputInt 读到的不是合法 int：\"" + text + "\"";
        return Slot::fromInt(0);
    }
    return Slot::fromInt(value);
}

/**
 * @brief 读取输入并转换为无符号十进制整数。
 * @param ctx 原生调用上下文，提供运行错误接收器。
 * @param args 本操作不使用实参。
 * @return 解析得到的整数槽；输入不足或格式非法时记录运行错误并返回零。
 */
Slot inputUInt(NativeContext &ctx, const Memory::Vector<Slot> &)
{
    Memory::String text;
    if (!takeInput(ctx, "inputUInt", &text)) return Slot::fromInt(0);
    std::uint64_t value = 0;
    const auto parsed = std::from_chars(text.data(), text.data() + text.size(), value, 10);
    if (parsed.ec != std::errc() || parsed.ptr != text.data() + text.size())
    {
        ctx.error = "std::core::inputUInt 读到的不是合法 uint：\"" + text + "\"";
        return Slot::fromInt(0);
    }
    return Slot::fromInt(static_cast<std::int64_t>(value));
}

/**
 * @brief 读取输入并转换为有限双精度浮点数。
 * @param ctx 原生调用上下文，提供运行错误接收器。
 * @param args 本操作不使用实参。
 * @return 解析得到的浮点槽；输入不足或不是有限浮点数时记录运行错误并返回 0.0。
 */
Slot inputFloat(NativeContext &ctx, const Memory::Vector<Slot> &)
{
    Memory::String text;
    if (!takeInput(ctx, "inputFloat", &text)) return Slot::fromDouble(0.0);
    char *end = nullptr;
    errno = 0;
    const double value = std::strtod(text.c_str(), &end);
    if (errno == ERANGE || end != text.c_str() + text.size() || !std::isfinite(value))
    {
        ctx.error = "std::core::inputFloat 读到的不是有限浮点数：\"" + text + "\"";
        return Slot::fromDouble(0.0);
    }
    return Slot::fromDouble(value);
}

/**
 * @brief 读取输入并转换为布尔值，只接受字面量 true 或 false。
 * @param ctx 原生调用上下文，提供运行错误接收器。
 * @param args 本操作不使用实参。
 * @return 布尔整数槽；输入不足或字面量非法时记录运行错误并返回零。
 */
Slot inputBool(NativeContext &ctx, const Memory::Vector<Slot> &)
{
    Memory::String text;
    if (!takeInput(ctx, "inputBool", &text)) return Slot::fromInt(0);
    if (text == "true") return Slot::fromInt(1);
    if (text == "false") return Slot::fromInt(0);
    ctx.error = "std::core::inputBool 只接受 true 或 false，实际为：\"" + text + "\"";
    return Slot::fromInt(0);
}

/**
 * @brief 从输入字段中读取首个字符。
 * @param ctx 原生调用上下文，提供运行错误接收器。
 * @param args 本操作不使用实参。
 * @return 首字符的整数槽；空输入或输入不足时返回零。
 */
Slot inputChar(NativeContext &ctx, const Memory::Vector<Slot> &)
{
    Memory::String text;
    if (!takeInput(ctx, "inputChar", &text)) return Slot::fromInt(0);
    return Slot::fromInt(text.empty() ? 0 : static_cast<unsigned char>(text.front()));
}

/* ---------------------------------------------------------------------------
 *  运行期对象：不透明宿主记录与三个容器（vec / set / map）
 * ---------------------------------------------------------------------------
 *
 * 这些东西的"值"**不是**内存地址，而是**对象表里的句柄**：表在 C++ 侧，一个
 * `std::shared_ptr<RuntimeObject>` 装下一种对象。宿主语言的类型只决定"句柄怎么用"：
 *
 *   * `vec<T>`   —— 有序表（`std::vector`）：按下标增删查改；
 *   * `set<T>`   —— 有序集合（`std::map` 的键）：元素不重复、按升序遍历；
 *   * `map<K,V>` —— 映射（`std::map`）；
 *   * `obj` —— **装箱格子**（一个值 + 它的类型号）：`set` 装进去、`get` 取出来。
 *
 * 容器里的字符串按**副本**存（`Memory::String`），取出来时在堆上复制一份新的 —— 这样
 * "变量出了作用域被释放"不会让容器里的元素悬空，容器也就活得比某根字符串久。
 *
 * 句柄取一个**很高的区间**（`kObjectHandleBase` 起），和编码堆地址、数据区地址
 * 分开：`(free, …)` / `(drop, …)` 一眼就能分出"这是对象句柄还是内存地址"。
 */
}  // namespace runtimeDetail
}  // namespace runtime
