/**
 * @file native_objects.hpp
 * @brief 运行时 内部 native objects 模块的类型与接口。
 */
#pragma once
#include "runtime_objects.hpp"
#include "value_transfer.hpp"

namespace runtime::runtimeDetail
{
/**
 * @brief `__std_obj_new() -> obj`：造一个空格子（类型号 0 = 还没 set 过）。
 * @param ctx 原生调用上下文，提供对象表与运行错误接收器。
 * @param args 本操作不使用实参。
 * @return 新建空对象句柄；未接上对象表时记录错误并返回零。
 */
Slot objNew(NativeContext &ctx, const Memory::Vector<Slot> &);

/**
 * @brief 以整数载荷设置无文本回调的对象，沿用通用设置的检查及快照分离。
 * @param ctx 当前原生上下文。
 * @param handle 目标对象句柄。
 * @param value 不拥有其他对象或字符串的整数载荷。
 * @param tag 具体类型编号。
 * @param typeName 类型名的逻辑字符串地址。
 * @param textShape 文本布局的逻辑字符串地址，零表示空布局。
 * @return 设置成功为真；失败保留原有诊断及目标更新顺序。
 */
bool setObjectInteger(NativeContext &ctx, std::int64_t handle, std::int64_t value,
                      std::int64_t tag, std::int64_t typeName, std::int64_t textShape);

/**
 * @brief 接管具体聚合地址并建立拥有型接口值。
 * @param ctx 提供对象表及同步调用器的运行上下文。
 * @param args 聚合地址、具体类型号、复制助手和销毁助手。
 * @return 接口对象句柄。
 */
Slot interfaceBox(NativeContext &ctx, const Memory::Vector<Slot> &args);
/**
 * @brief 为拥有接口值建立非拥有引用包装。
 * @param ctx 当前运行上下文。
 * @param args 原接口值句柄。
 * @return 保留动态类型且不接管聚合存储的新包装。
 */
Slot interfaceBorrow(NativeContext &ctx, const Memory::Vector<Slot> &args);

/**
 * @brief 解析具体引用的元数据并发布一个借用接口句柄。
 * @param ctx 当前运行上下文。
 * @param address 接收者逻辑地址。
 * @param tag 具体引用类型号。
 * @param typeName 类型名逻辑字符串地址。
 * @param textShape 布局逻辑字符串地址。
 * @param compact 是否允许建立紧凑槽。
 * @return 完整的接口句柄，失败返回零。
 */
std::int64_t makeInterfaceReference(NativeContext &ctx, std::int64_t address, std::int64_t tag,
                                    std::int64_t typeName, std::int64_t textShape, bool compact);

/**
 * @brief 从通用调用槽构造已初始化的借用接口。
 * @param ctx 当前运行上下文。
 * @param args 接收者地址、类型号、类型名及布局。
 * @return 包装后的完整接口句柄。
 */
Slot interfaceReference(NativeContext &ctx, const Memory::Vector<Slot> &args);

/**
 * @brief `__std_obj_set(obj, 值, 类型号, 值是不是字符串, 值是不是对象句柄, 类型名地址) -> 0`：把值装进去。
 *
 * 原来的值直接丢掉（格子只有一个），类型号与类型名一起换成新的。
 * @param ctx 原生调用上下文，提供对象表与运行错误接收器。
 * @param args 对象句柄、载荷、类型号、字符串与对象标志、类型名地址，以及可选布局与文本回调。
 * @return 固定返回零；参数不完整或对象无效时记录运行错误。
 */
Slot objSet(NativeContext &ctx, const Memory::Vector<Slot> &args);

/**
 * @brief `obj.get` / `obj.get` 取指针 共用的**类型校验**。
 *
 * 前端把"这个位置上允许出现的类型号"全部算好跟在后面（`args[4..]`）：
 * 目标是具体类型时就是它自己，目标是接口指针时是"所有实现了这个接口的结构体指针"。
 * 对不上就写 `ctx.error`（`run()` 会转成运行期错误）。
 *
 * @param ctx 环境。
 * @param object 盒子。
 * @param args 实参：`[1]` 要取的类型的名字地址、`[2]`/`[3]`/`[4]` 形状标志、`[5..]` 允许的类型号。
 * @param who 谁在取（诊断文案）。
 * @return 允许返回 true。
 */
bool objCheckTag(NativeContext &ctx, const RuntimeObject *object, const Memory::Vector<Slot> &args,
                 const char *who);

/**
 * @brief `__std_obj_get(obj, 要取的类型的名字地址, 是不是字符串, 是不是浮点, 是不是对象句柄, 允许的类型号…) -> 值`。
 *
 * 取出来的是**裸值**（整数 / 浮点 / 堆上的新串 / 指针的地址）。
 * @param ctx 原生调用上下文，提供内存访问与错误报告。
 * @param args 对象句柄、期望类型名地址、形状标志及允许的类型号列表。
 * @return 取出的裸值；类型校验失败时记录运行错误并返回零。
 */
Slot objGet(NativeContext &ctx, const Memory::Vector<Slot> &args);

/**
 * @brief 判断对象是否带有指定类型标记。
 * @param ctx 原生调用上下文，提供对象表。
 * @param args 首个参数为对象句柄，其余参数为待匹配的类型号。
 * @return 命中任一类型号返回整数一，否则返回零。
 */
Slot objHasTag(NativeContext &ctx, const Memory::Vector<Slot> &args);

/**
 * @brief `__std_obj_get_ptr(obj, 要取的类型的名字地址, 0, 0, 1, 允许的类型号…) -> 新的 obj（胖指针）`。
 *
 * 接口指针走这一条：校验过关后**复制一份胖指针**（值语义），交给变量持有 ——
 * 于是"两个接口指针"各拿各的类型号，谁先出块被释放都不会把对方弄悬空。
 * @param ctx 原生调用上下文，提供对象表与运行错误接收器。
 * @param args 对象句柄、期望类型名地址、形状标志及允许的类型号列表。
 * @return 复制后的胖指针句柄；校验或复制失败时记录运行错误并返回零。
 */
Slot objGetPointer(NativeContext &ctx, const Memory::Vector<Slot> &args);

/**
 * @brief `__std_obj_name(obj) -> 类型号`：和 `nameof(类型)` 是同一个编号（空格子给 0）。
 * @param ctx 原生调用上下文，提供对象表与运行错误接收器。
 * @param args 首个参数为对象句柄。
 * @return 对象当前的类型号；句柄无效时记录运行错误并返回零。
 */
Slot objName(NativeContext &ctx, const Memory::Vector<Slot> &args);

/**
 * @brief 验证 LEPUS 引用非空，阻止未绑定存储暴露为有效引用。
 * @param ctx 运行上下文。
 * @param args 单个引用地址或接口句柄。
 * @return 原引用；零地址时设置运行错误。
 */
Slot requireReference(NativeContext &ctx, const Memory::Vector<Slot> &args);

/**
 * @brief `__std_obj_addr(obj) -> 地址`：胖指针里那个对象的地址（接口分派把它当 `self` 传下去）。
 * @param ctx 原生调用上下文，提供对象表与运行错误接收器。
 * @param args 首个参数为胖指针对象句柄。
 * @return 胖指针记录的对象逻辑地址；句柄无效时记录运行错误并返回零。
 */
Slot objAddress(NativeContext &ctx, const Memory::Vector<Slot> &args);

/**
 * @brief `__std_iface_fail(类型号, 接口.方法 名地址) -> 0`：`q.area()` 分派不到实现时的报错出口。
 *
 * 两种情形都落到这里：接口指针是空的（类型号 0），或者它指着的对象没实现这个接口。
 * @param ctx 原生调用上下文，提供内存读取与运行错误接收器。
 * @param args 第一个参数为接口指针的类型号，第二个参数为方法名的逻辑字符串地址。
 * @return 固定返回零；同时写入接口分派失败诊断。
 */
Slot ifaceFail(NativeContext &ctx, const Memory::Vector<Slot> &args);
}  // namespace runtime::runtimeDetail
