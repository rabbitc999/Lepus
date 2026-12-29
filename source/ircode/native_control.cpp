/**
 * @file native_control.cpp
 * @brief 程序退出、断言与 panic。
 */
#include "runtime_internal.hpp"

namespace runtime
{
using namespace runtimeDetail;
namespace runtimeDetail
{
/**
 * @brief 设置程序退出码并请求终止当前执行。
 * @param ctx 原生调用上下文，接收退出请求与退出码。
 * @param args 首个参数为期望的退出码。
 * @return 固定返回零；退出请求由运行环境在返回后处理。
 */
Slot programExit(NativeContext &ctx, const Memory::Vector<Slot> &args)
{
    if (ctx.exitRequested != nullptr) *ctx.exitRequested = true;
    if (ctx.exitCode != nullptr) *ctx.exitCode = static_cast<int>(nativeInt(args[0]));
    return Slot::fromInt(0);
}

/**
 * @brief 校验运行时断言，条件为假时记录断言失败诊断。
 * @param ctx 原生调用上下文，提供运行错误接收器。
 * @param args 首个参数为断言条件。
 * @return 固定返回零；条件为零时写入断言失败错误。
 */
Slot programAssert(NativeContext &ctx, const Memory::Vector<Slot> &args)
{
    if (nativeInt(args[0]) == 0) ctx.error = "断言失败：assert(x) 的 x 为假";
    return Slot::fromInt(0);
}

/**
 * @brief 触发程序 panic 并保存诊断信息。
 * @param ctx 原生调用上下文，提供内存读取与运行错误接收器。
 * @param args 首个参数为 panic 消息的逻辑字符串地址。
 * @return 固定返回零；消息地址无效时记录读取失败诊断。
 */
Slot programPanic(NativeContext &ctx, const Memory::Vector<Slot> &args)
{
    const std::size_t address = static_cast<std::size_t>(nativeInt(args[0]));
    Memory::String message;
    if (!nativeReadCString(ctx, address, &message))
    {
        ctx.error = "panic 读不到错误信息字符串（地址 " + Memory::toString(address) + "）";
        return Slot::fromInt(0);
    }
    ctx.error = "panic：" + message;
    return Slot::fromInt(0);
}

}  // namespace runtimeDetail
}  // namespace runtime
