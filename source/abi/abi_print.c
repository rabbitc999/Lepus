/**
 * @file abi_print.c
 * @brief `std::core` 标准错误输出原语的直通 C 实现。
 *
 * eprint / eprintln 的包装逻辑已上移到 std/core.lep（Lepus 实现），本模块只保留
 * 唯一的流原语 `__std_stderr_write`，供 显式步数检查等未启用直连降级的路径回退使用。
 *
 * 参数文本按零拷贝视图读取：`lepus_abi_bytes` 直接返回 运行时 数据区或堆上的
 * 物理字节，不复制成任何宿主字符串对象。
 */
#include "lepus_abi_internal.h"

/**
 * @brief 把第 0 个实参当作文本写入标准错误流。
 * @param frame 当前调用帧。
 * @return 成功返回零，读取失败报告宿主错误。
 */
static void abiStderrWrite(LepusAbiFrame *frame)
{
    int64_t address = 0;
    if (!lepus_abi_argument_integer(frame, 0, &address)) return;
    const unsigned char *data = NULL;
    size_t length = 0;
    if (!lepus_abi_bytes(frame, address, &data, &length))
    {
        lepus_abi_fail(frame, "胶水层读取 string 失败");
        lepus_abi_return_integer(frame, 0);
        return;
    }
    lepus_abi_emit_error(frame, (const char *)data, length, 0);
    lepus_abi_return_integer(frame, 0);
}

/**
 * @brief 本模块入口表，按名称升序排列。
 */
static const LepusAbiRecord kRecords[] = {
    { "std::core::__std_stderr_write", abiStderrWrite, 1 },
};

/**
 * @brief 取得标准错误输出相关的只读 C 入口表。
 * @param count 接收入口数量，可为空。
 * @return 生命周期覆盖进程的只读表。
 */
const LepusAbiRecord *abi_print_records(size_t *count)
{
    if (count != NULL) *count = sizeof(kRecords) / sizeof(kRecords[0]);
    return kRecords;
}

#define LEPUS_BUILD_BIND_MODULE print
#include "aot_bind_module.h"
