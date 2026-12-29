#pragma once
#include "allocator/lepus_allocator.hpp"

/**
 * @brief 显式生命周期契约：`@Borrow(out, [in...])` 与 `@StaticSource(a)`。
 *
 * 语法侧只负责把编译期注解原样挂到函数声明上，全部判定留在语义层。
 * 名字一律记为名称池编号，返回值目标用保留名 `ret` 表示；带契约的函数
 * 不允许再用 `ret` 作形参或局部变量名（语义层核对）。
 */
namespace lepus_lifetime
{
/** @brief 返回值目标在名称池里的保留名文本；`ret` 在契约实参内是保留名。 */
inline const char *RetName() { return "ret"; }
/** @brief 函数声明节点编号 → 指令列表节点编号。跨翻译单元共享。 */
extern Memory::Map<int, int> g_directiveNodes;
/** @brief 当前函数体里声明过的局部变量名；函数体的作用域在核对时已出栈，靠这里补。 */
extern Memory::Set<Memory::String> g_localNames;
}  // namespace lepus_lifetime
