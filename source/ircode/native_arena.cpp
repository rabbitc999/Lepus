/**
 * @file native_arena.cpp
 * @brief 运行时内存分配统计。
 */
#include "runtime_internal.hpp"

namespace runtime
{
using namespace runtimeDetail;
namespace runtimeDetail
{
/**
 * @brief 查询当前存活分配占用的字节数。
 * @param ctx 原生调用上下文，提供当前堆。
 * @param args 本操作不使用实参。
 * @return 存活字节数的整数槽；未接上堆时返回零。
 */
Slot memoryLiveBytes(NativeContext &ctx, const Memory::Vector<Slot> &)
{
    return Slot::fromInt(ctx.heap == nullptr ? 0 : static_cast<std::int64_t>(ctx.heap->liveBytes()));
}

/**
 * @brief 查询当前存活分配的块数。
 * @param ctx 原生调用上下文，提供当前堆。
 * @param args 本操作不使用实参。
 * @return 存活块数的整数槽；未接上堆时返回零。
 */
Slot memoryLiveBlocks(NativeContext &ctx, const Memory::Vector<Slot> &)
{
    return Slot::fromInt(ctx.heap == nullptr ? 0 : static_cast<std::int64_t>(ctx.heap->liveBlocks()));
}

/**
 * @brief 查询本轮内存分配的峰值字节数。
 * @param ctx 原生调用上下文，提供当前堆。
 * @param args 本操作不使用实参。
 * @return 峰值字节数的整数槽；未接上堆时返回零。
 */
Slot memoryPeakBytes(NativeContext &ctx, const Memory::Vector<Slot> &)
{
    return Slot::fromInt(ctx.heap == nullptr ? 0 : static_cast<std::int64_t>(ctx.heap->peakBytes()));
}

}  // namespace runtimeDetail
}  // namespace runtime
