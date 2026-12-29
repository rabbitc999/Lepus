#include "lepus_mcu_hal.h"
#include "lepus_mcu_memory.h"

extern const uint64_t lepus_data_size;
extern int64_t lepus_string_length(int64_t address);
extern int64_t lepus_load_i64(int64_t address);
extern const char *lepus_string_bytes(int64_t address);
extern _Noreturn void HAL_Lepus_Panic(const char *message);

static unsigned char output_stream;
void *stdin, *stdout = &output_stream, *stderr = &output_stream;

/**
 * @brief 将输出流的字节写入板级端口；忽略流参数，仅支持单一板级输出。
 * @param data 待写入的字节数据。
 * @param size 单个数据项的字节数。
 * @param count 数据项个数。
 * @param stream 输出流，板级实现不使用。
 * @return 实际写入的完整数据项个数；大小为零或乘法溢出时返回零。
 */
size_t fwrite(const void *data, size_t size, size_t count, void *stream)
{
    (void)stream;
    if (!size || count > SIZE_MAX / size) return 0;
    return lepus_mcu_print(data, size * count) / size;
}

/**
 * @brief 板级写入是同步操作，无需刷新。
 * @param stream 输出流，板级实现不使用。
 * @return 恒返回零，表示成功。
 */
int fflush(void *stream) { (void)stream; return 0; }

/**
 * @brief 报告无法继续的板级运行时错误。
 * @param message 以零结尾的错误消息。
 */
_Noreturn void lepus_mcu_panic(const char *message)
{
    HAL_Lepus_Panic(message);
}

/**
 * @brief MCU 固件没有宿主命令行参数，忽略传入参数。
 * @param argc 参数个数，板级实现不使用。
 * @param argv 参数数组，板级实现不使用。
 */
void lepus_host_process_arguments(int argc, void *argv) { (void)argc; (void)argv; }

/**
 * @brief 读取字符串长度、内容地址、容量或描述符标记。
 * @param operation 零读取长度，一读取内容地址，二查询容量，三查询描述符标记（一为旧布局，二为完整缓冲）。
 * @param address 字符串值的逻辑地址。
 * @return 对应查询结果；静态数据区按数据偏移与零容量处理。
 */
int64_t lepus_host_string_storage(int64_t operation, int64_t address)
{
    if (operation == 0) return lepus_string_length(address);
    if (address < (int64_t)lepus_data_size) return operation == 1 ? address : 0;
    const int64_t marker = lepus_load_i64(address);
    if (operation == 1) return marker == -1 ? lepus_load_i64(address + 24) : address + 8;
    if (operation == 2) return marker == -1 ? lepus_load_i64(address + 16) : marker;
    return marker == -1 ? 2 : 1;
}

/**
 * @brief 查询字符串属性，板级实现不缓存堆描述符。
 * @param operation 零长度、一内容地址、二容量、三描述符标记。
 * @param address 字符串的逻辑地址。
 * @param view 可写视图，板级实现不使用。
 * @return 与 lepus_host_string_storage 相同的查询结果。
 */
int64_t lepus_host_string_storage_view(int64_t operation, int64_t address, void *view)
{
    (void)view;
    return lepus_host_string_storage(operation, address);
}

/**
 * @brief 解析逻辑地址，板级实现不缓存堆块。
 * @param address 待解析的逻辑地址。
 * @param bytes 需要连续访问的字节数。
 * @param view 可写视图，板级实现不使用。
 * @return 对应的物理内存地址，无法解析时为空指针。
 */
void *lepus_host_address_view(int64_t address, uint64_t bytes, void *view)
{
    (void)view;
    return lepus_host_address(address, bytes);
}
