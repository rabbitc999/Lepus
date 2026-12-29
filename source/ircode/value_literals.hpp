/**
 * @file value_literals.hpp
 * @brief 运行时 内部 value literals 模块的类型与接口。
 */
#pragma once
#include "runtime_objects.hpp"
#include "value_transfer.hpp"

namespace runtime::runtimeDetail
{
/**
 * @brief 去掉首尾空白。
 * @param text 原文。
 * @return 去空白后的文本。
 */
Memory::String trim(const Memory::String &text);

/**
 * @brief 去掉首尾引号。
 * @param text 原文。
 * @return 去引号后的文本。
 */
Memory::String unquote(const Memory::String &text);

/**
 * @brief 按逗号切分四元式参数：引号里的逗号不算分隔符。
 * @param body 括号里的内容。
 * @return 参数列表（已去空白）。
 */
Memory::Vector<Memory::String> splitArguments(const Memory::String &body);

/**
 * @brief 把文本解析成整数 / 浮点。
 * @param text 文本。
 * @param isFloat 输出：是不是浮点。
 * @param intValue 输出：整数。
 * @param doubleValue 输出：浮点。
 * @return 是数字返回 true。
 */
bool parseNumber(const Memory::String &text, bool &isFloat, std::int64_t &intValue,
                 double &doubleValue);

/**
 * @brief 最短往返的浮点文本（与 source/json 同一套路）。
 * @param value 浮点。
 * @return 文本。
 */
Memory::String formatDouble(double value);

/**
 * @brief 判断浮点值是否落在目标整数类型的可表示范围内。
 * @param value 待转换的浮点值。
 * @param type 目标整数类型（位宽与是否有符号）。
 * @retval 可以安全转换时返回 true；非有限值或超出范围时返回 false。
 */
bool floatFitsInteger(double value, const TypeInfo &type);

/* ---------------------------------------------------------------------------
 *  内部 C++ 运行时：字符串 / 格式化
 * ---------------------------------------------------------------------------
 *
 * 运行时字符串是“8 字节长度 + UTF-8 字节数据”，不附加结尾 NUL；数据区字面量只是
 * 复制源，仍用生成期哨兵界定。**读字节 / 拼接 / 切片 / 格式化这些活儿全在这层 C++ 里干**，宿主语言
 * （lepus）只发一次调用 —— 不用在四元式里手写逐字节的循环，也就能顺手用上
 * `Memory::String` / `snprintf`。
 *
 * 与数学原生函数（`kNatives`）的两点不同：
 * 1. 参数与结果都是 **Slot**：地址 / 长度必须落在**整数槽**里（`(load, 地址, …)`
 *    认的是 `Slot.integer`，浮点槽的 `integer` 是 0，塞进去就成空指针了）；
 * 2. 要能用堆（造新串）与数据区（读字面量），还要能报错 —— 所以带一个 NativeContext。
 */

/**
 * @brief 扫数据区字面量时最多看多少字节（运行时堆字符串直接读取长度）。
 */
/**
 * @brief 把 `op:type` 拆成基础操作符与类型。
 * @param op 原文。
 * @param typeName 输出类型名。
 * @return 基础操作符。
 */
Memory::String splitType(const Memory::String &op, Memory::String &typeName);
}  // namespace runtime::runtimeDetail
