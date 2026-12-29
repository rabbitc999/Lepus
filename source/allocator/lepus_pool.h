#ifndef PARSEENGINE_LEPUS_POOL_H
#define PARSEENGINE_LEPUS_POOL_H

#include <stddef.h>
#include <stdint.h>

/* 分配器类型宏：在**编译期**选择内存池的底层实现（用 -DLEPUS_ALLOCATOR_TYPE=… 覆盖；
 * 缺省 TLSF）。两种实现共用同一份 McPool 句柄、McPoolStats 与 lepus_pool_* 接口，
 * 所以上层（lepus_allocator.hpp 的 arena、容器、导出 exe）不需要任何改动。
 *
 *   LEPUS_ALLOCATOR_LINKED = 1（缺省）
 *       TLSF（两级隔离适配）：块头 16 字节，两级位图 + 空闲双向链表定位，
 *       分配与释放都是 O(1)，释放时立即合并相邻空闲块。**释放过的地址可以再分配
 *       出去**，长循环里的“分配—释放—再分配”不会持续吃内存。
 *   LEPUS_ALLOCATOR_LINEAR = 2
 *       线性（bump）分配：只向后切块，释放只把块记成墓碑，地址到 reset 前**不复用**。
 *       适合“地址一旦给出就不再复用”的护栏场景，代价是长循环占用只增不减。 */
#define LEPUS_ALLOCATOR_LINKED 1
#define LEPUS_ALLOCATOR_LINEAR 2
#ifndef LEPUS_ALLOCATOR_TYPE
#define LEPUS_ALLOCATOR_TYPE LEPUS_ALLOCATOR_LINKED
#endif
#if (LEPUS_ALLOCATOR_TYPE != LEPUS_ALLOCATOR_LINKED) && (LEPUS_ALLOCATOR_TYPE != LEPUS_ALLOCATOR_LINEAR)
#error "LEPUS_ALLOCATOR_TYPE 只能是 LEPUS_ALLOCATOR_LINKED 或 LEPUS_ALLOCATOR_LINEAR"
#endif
/* TLSF 的两级索引规模：32 个一级 × 32 个二级，覆盖到 512 GiB 以内的请求。 */
#define LEPUS_FL_COUNT 32
#define LEPUS_SL_COUNT 32

/* C99 内存池，存储由调用方提供，不动态申请元数据，也没有固定块数上限。
 * 池本身是单线程的、不带锁：并发访问必须由调用方串行化（C++ 侧缺省由
 * lepus_allocator.hpp 的 arena 持 std::mutex 保证，见 BufferRuntimeArena /
 * StaticRuntimeArena）。函数均为内部链接，导出的 C++ 程序仍保持单文件实现。 */
typedef struct McPoolStats
{
    size_t live_bytes, live_blocks, peak_bytes, total_blocks;
} McPoolStats;
typedef struct McPool
{
    void *raw_storage;
    size_t raw_capacity;
    unsigned char *storage;
    size_t capacity;
    size_t free_head;
    McPoolStats stats;
#if LEPUS_ALLOCATOR_TYPE == LEPUS_ALLOCATOR_LINKED
    /* TLSF 的两级空闲表与位图；放在句柄里，于是句柄可以随 arena 一起静态分配。 */
    void *free_lists[LEPUS_FL_COUNT][LEPUS_SL_COUNT];
    uint32_t fl_bitmap;
    uint32_t sl_bitmap[LEPUS_FL_COUNT];
#endif
} McPool;

/**
 * @brief 用调用方提供的缓冲区初始化内存池并建立一个覆盖全区的空闲块。
 * @param pool 待初始化的池句柄。
 * @param storage 调用方持有的原始缓冲区。
 * @param capacity 缓冲区字节数。
 * @return 初始化成功返回 1，参数无效或空间不足返回 0。
 */
static inline int lepus_pool_init(McPool *pool, void *storage, size_t capacity);
/**
 * @brief 从池中分配一块满足字节数与对齐要求的内存，并更新存活统计。
 * @param pool 已初始化的池句柄。
 * @param bytes 请求字节数；为 0 时按 1 字节处理。
 * @param alignment 要求的 2 的幂对齐值，不能超过池保证的对齐。
 * @return 成功返回载荷指针，失败返回 NULL。
 */
static inline void *lepus_pool_allocate(McPool *pool, size_t bytes, size_t alignment);
/**
 * @brief 释放由本池分配的指针，合并相邻空闲块并扣减存活统计。
 * @param pool 已初始化的池句柄。
 * @param pointer 先前由 lepus_pool_allocate 返回的载荷指针。
 * @return 释放成功返回 1，指针非法或重复释放返回 0。
 */
static inline int lepus_pool_release(McPool *pool, void *pointer);
/**
 * @brief 判断指针是否落在本池当前使用的缓冲区范围内。
 * @param pool 池句柄。
 * @param pointer 待检查的地址。
 * @return 地址属于池存储且非空返回 1，否则返回 0。
 */
static inline int lepus_pool_owns(const McPool *pool, const void *pointer);
/**
 * @brief 在全部块已释放时保存统计并清零整块输入缓冲区，随后复位池句柄。
 * @param pool 待结束的池句柄。
 * @param stats 可为空；非空时写入结束前的池统计。
 * @return 全部块已释放且清理成功返回 1，仍有存活块或参数无效返回 0。
 */
static inline int lepus_pool_finish(McPool *pool, McPoolStats *stats);

#endif
