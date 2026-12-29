/**
 * @file native_input.hpp
 * @brief 运行时 内部 native input 模块的类型与接口。
 */
#pragma once
#include "runtime_objects.hpp"
#include "value_transfer.hpp"

namespace runtime::runtimeDetail
{
/**
 * @brief `LEPUS_NO_STDIN_INPUT=1` 时不做标准输入兜底。
 *
 * 门禁（`check.sh` 等）靠它保证确定性：样例缺输入时必须照旧报"输入不够"，
 * 而不是停下来等标准输入。
 * @return 关掉兜底返回 true。
 */
bool stdinInputDisabled();

/**
 * @brief 本进程已经从标准输入消费的输入项数。
 * @return 已消费项数的引用；用于"第 N 项缺失"类诊断与计数。
 */
std::size_t &consumedInputItems();

/**
 * @brief 从当前平台输入源取一个字节。
 * @return 读到的字节或 EOF。
 */
int nativeInputByte();

/**
 * @brief 从标准输入提取下一个以空白分隔的文本字段，并累加已消费项数。
 *
 * 禁用标准输入兜底时直接返回 false；其余情况下跳过前导空白并读到下一个空白或 EOF，
 * 使调试时可直接输入，也可通过管道喂入数据。
 * @param ctx 原生调用上下文，本函数不使用。
 * @param out 输出：读到的这一项文本。
 * @return 取到非空字段返回 true，遇到 EOF 或禁用兜底返回 false。
 */
bool nextInputText(NativeContext &ctx, Memory::String *out);

/**
 * @brief 读取原生输入所需的文本数据，并在堆上分配为运行时字符串。
 * @param ctx 原生调用上下文，提供堆与运行错误接收器。
 * @param args 本操作不使用实参。
 * @return 新字符串槽；输入不足时记录"输入不够"并返回零。
 */
Slot readText(NativeContext &ctx, const Memory::Vector<Slot> &);

/**
 * @brief 从标准输入读取完整行，保留空格。
 * @param ctx 调用上下文。
 * @param line 输出行，不含 LF/CRLF。
 * @return 是否读到一行，EOF 返回 false。
 */
bool nextInputLine(NativeContext &ctx, Memory::String &line);

/**
 * @brief 读取一行标准输入，EOF 返回空串。
 * @param ctx 调用上下文，提供堆与运行错误接收器。
 * @param args 本操作不使用实参。
 * @return 新分配的运行时字符串槽。
 */
Slot inputReadLine(NativeContext &ctx, const Memory::Vector<Slot> &);

/**
 * @brief 查询标准输入 EOF 状态，禁用输入兜底时视作已结束。
 * @param ctx 原生调用上下文，本查询不修改上下文。
 * @param args 本操作不使用实参。
 * @return 到达 EOF 或禁用输入时返回整数一，否则返回零。
 */
Slot inputAtEnd(NativeContext &ctx, const Memory::Vector<Slot> &args);

/**
 * @brief 标准输入是不是交互式终端——决定 `__std_pause` 要不要真的停下来等。
 * @return 标准输入连接到终端时返回 true，重定向、管道或非终端时返回 false。
 */
bool standardInputIsInteractive();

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
Slot pauseForDebug(NativeContext &, const Memory::Vector<Slot> &);

/**
 * @brief 取得下一段可供类型转换的输入文本，不足时记录"输入不够"诊断。
 * @param ctx 原生调用上下文，提供运行错误接收器。
 * @param name 调用方名称，当前未参与诊断。
 * @param value 输出：读到的输入文本。
 * @return 取到输入返回 true，输入不足返回 false。
 */
bool takeInput(NativeContext &ctx, const char *name, Memory::String *value);

/**
 * @brief 读取输入并转换为有符号十进制整数。
 * @param ctx 原生调用上下文，提供运行错误接收器。
 * @param args 本操作不使用实参。
 * @return 解析得到的整数槽；输入不足或格式非法时记录运行错误并返回零。
 */
Slot inputInt(NativeContext &ctx, const Memory::Vector<Slot> &);

/**
 * @brief 读取输入并转换为无符号十进制整数。
 * @param ctx 原生调用上下文，提供运行错误接收器。
 * @param args 本操作不使用实参。
 * @return 解析得到的整数槽；输入不足或格式非法时记录运行错误并返回零。
 */
Slot inputUInt(NativeContext &ctx, const Memory::Vector<Slot> &);

/**
 * @brief 读取输入并转换为有限双精度浮点数。
 * @param ctx 原生调用上下文，提供运行错误接收器。
 * @param args 本操作不使用实参。
 * @return 解析得到的浮点槽；输入不足或不是有限浮点数时记录运行错误并返回 0.0。
 */
Slot inputFloat(NativeContext &ctx, const Memory::Vector<Slot> &);

/**
 * @brief 读取输入并转换为布尔值，只接受字面量 true 或 false。
 * @param ctx 原生调用上下文，提供运行错误接收器。
 * @param args 本操作不使用实参。
 * @return 布尔整数槽；输入不足或字面量非法时记录运行错误并返回零。
 */
Slot inputBool(NativeContext &ctx, const Memory::Vector<Slot> &);

/**
 * @brief 从输入字段中读取首个字符。
 * @param ctx 原生调用上下文，提供运行错误接收器。
 * @param args 本操作不使用实参。
 * @return 首字符的整数槽；空输入或输入不足时返回零。
 */
Slot inputChar(NativeContext &ctx, const Memory::Vector<Slot> &);
}  // namespace runtime::runtimeDetail
