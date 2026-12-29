/**
 * @file native_arena.hpp
 * @brief 运行时内存统计接口。
 */
#pragma once
#include "runtime_objects.hpp"
#include "value_transfer.hpp"

namespace runtime::runtimeDetail
{
/**
 * @brief 查询当前存活分配占用的字节数。
 * @param ctx 原生调用上下文，提供当前堆。
 * @param args 本操作不使用实参。
 * @return 存活字节数的整数槽；未接上堆时返回零。
 */
Slot memoryLiveBytes(NativeContext &ctx, const Memory::Vector<Slot> &);

/**
 * @brief 查询当前存活分配的块数。
 * @param ctx 原生调用上下文，提供当前堆。
 * @param args 本操作不使用实参。
 * @return 存活块数的整数槽；未接上堆时返回零。
 */
Slot memoryLiveBlocks(NativeContext &ctx, const Memory::Vector<Slot> &);

/**
 * @brief 查询本轮内存分配的峰值字节数。
 * @param ctx 原生调用上下文，提供当前堆。
 * @param args 本操作不使用实参。
 * @return 峰值字节数的整数槽；未接上堆时返回零。
 */
Slot memoryPeakBytes(NativeContext &ctx, const Memory::Vector<Slot> &);

}  // namespace runtime::runtimeDetail
