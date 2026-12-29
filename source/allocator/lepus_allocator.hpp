#ifndef LEPUS_CUSTOM_ALLOCATOR
#define LEPUS_CUSTOM_ALLOCATOR 1
#endif
#ifndef PARSEENGINE_LEPUS_ALLOCATOR_HPP
#define PARSEENGINE_LEPUS_ALLOCATOR_HPP
#if defined(LEPUS_USE_MALLOC) && LEPUS_USE_MALLOC
#error "LEPUS_USE_MALLOC has been removed; use the runtime memory pool"
#endif

/* 裁剪宏按是否定义生效；导出运行时和所有翻译单元必须使用相同配置。 */
#ifdef NO_LEPUS_BIG_INT
#undef RUNTIME_WITH_BIGINT
#define RUNTIME_WITH_BIGINT 0
#undef RUNTIME_WITH_BIGFLOAT
#define RUNTIME_WITH_BIGFLOAT 0
#endif
#ifdef NO_LEPUS_BIG_FLOAT
#undef RUNTIME_WITH_BIGFLOAT
#define RUNTIME_WITH_BIGFLOAT 0
#endif
#if defined(NO_LEPUS_STD) || defined(NO_LEPUS_STD_JSON)
#ifndef GLUE_NO_STD_JSON
#define GLUE_NO_STD_JSON 1
#endif
#endif
#if defined(NO_LEPUS_STD) || defined(NO_LEPUS_STD_TOML)
#ifndef GLUE_NO_STD_TOML
#define GLUE_NO_STD_TOML 1
#endif
#endif
#if defined(NO_LEPUS_STD) || defined(NO_LEPUS_STD_MATH)
#ifndef GLUE_NO_STD_MATH
#define GLUE_NO_STD_MATH 1
#endif
#endif
#if defined(NO_LEPUS_STD) || defined(NO_LEPUS_STD_RANDOM)
#ifndef GLUE_NO_STD_RANDOM
#define GLUE_NO_STD_RANDOM 1
#endif
#endif
#if defined(NO_LEPUS_STD) || defined(NO_LEPUS_STD_REGEX)
#ifndef GLUE_NO_STD_REGEX
#define GLUE_NO_STD_REGEX 1
#endif
#endif
#if defined(NO_LEPUS_STD) || defined(NO_LEPUS_STD_SIGNAL)
#ifndef GLUE_NO_STD_SIGNAL
#define GLUE_NO_STD_SIGNAL 1
#endif
#endif
#if defined(NO_LEPUS_STD) || defined(NO_LEPUS_STD_BINARY)
#ifndef GLUE_NO_STD_BINARY
#define GLUE_NO_STD_BINARY 1
#endif
#endif
#if defined(NO_LEPUS_STD) || defined(NO_LEPUS_STD_LINALG)
#ifndef GLUE_NO_STD_LINALG
#define GLUE_NO_STD_LINALG 1
#endif
#endif
#if defined(NO_LEPUS_STD) || defined(NO_LEPUS_STD_PARSE)
#ifndef GLUE_NO_STD_PARSE
#define GLUE_NO_STD_PARSE 1
#endif
#endif
#if defined(NO_LEPUS_STD) || defined(NO_LEPUS_STD_PROCESS)
#ifndef GLUE_NO_STD_PROCESS
#define GLUE_NO_STD_PROCESS 1
#endif
#endif
#if defined(NO_LEPUS_STD) || defined(NO_LEPUS_STD_IMAGE)
#ifndef GLUE_NO_STD_IMAGE
#define GLUE_NO_STD_IMAGE 1
#endif
#endif
#if defined(NO_LEPUS_STD) || defined(NO_LEPUS_STD_TREE)
#ifndef GLUE_NO_STD_TREE
#define GLUE_NO_STD_TREE 1
#endif
#endif
#if defined(NO_LEPUS_STD) || defined(NO_LEPUS_STD_GRAPH)
#ifndef GLUE_NO_STD_GRAPH
#define GLUE_NO_STD_GRAPH 1
#endif
#endif
#if defined(NO_LEPUS_STD) || defined(NO_LEPUS_STD_LINKEDLIST)
#ifndef GLUE_NO_STD_LINKEDLIST
#define GLUE_NO_STD_LINKEDLIST 1
#endif
#endif
#if defined(NO_LEPUS_STD) || defined(NO_LEPUS_STD_KMP)
#ifndef GLUE_NO_STD_KMP
#define GLUE_NO_STD_KMP 1
#endif
#endif

#include "lepus_pool.h"
#include "lepus_pool.c"
#include <cstddef>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <filesystem>
#include <functional>
#include <limits>
#include <list>
#include <map>
#include <memory>
#include <mutex>
#include <new>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace Memory
{
/* 当前编译进来的池实现名，由 lepus_pool.h 的 LEPUS_ALLOCATOR_TYPE 在编译期决定。 */
#if LEPUS_ALLOCATOR_TYPE == LEPUS_ALLOCATOR_LINKED
inline constexpr const char *allocatorTypeName = "linked";
#else
inline constexpr const char *allocatorTypeName = "linear";
#endif
/** @brief 运行时分配器的统一接口，供语言对象与宿主堆共用。 */
class RuntimeAllocator
{
public:
    /** @brief 存活字节数、存活块数、峰值字节数与累计分配块数。 */
    struct Stats
    { std::size_t liveBytes = 0, liveBlocks = 0, peakBytes = 0, totalBlocks = 0; };
    /** @brief 析构分配器；派生类负责释放自己持有的存储。 */
    virtual ~RuntimeAllocator() = default;
    /**
     * @brief 按默认对齐分配一块内存。
     * @param bytes 请求的字节数。
     * @return 成功返回内存指针，失败返回 nullptr。
     */
    virtual void *allocate(std::size_t bytes) = 0;
    /**
     * @brief 按指定对齐分配内存；默认实现只支持不超过 max_align_t 的对齐。
     * @param bytes 请求的字节数。
     * @param alignment 要求的 2 的幂对齐值。
     * @return 成功返回内存指针，对齐不支持或分配失败返回 nullptr。
     */
    virtual void *allocateAligned(std::size_t bytes, std::size_t alignment)
    {
        return alignment <= alignof(std::max_align_t) ? allocate(bytes) : nullptr;
    }
    /**
     * @brief 释放由本分配器返回的指针。
     * @param pointer 先前分配的指针。
     * @return 释放成功返回 true，指针不属于本分配器或非法返回 false。
     */
    virtual bool release(void *pointer) = 0;
    /**
     * @brief 判断指针是否属于本分配器。
     * @param pointer 待检查的指针。
     * @return 属于本分配器返回 true，否则返回 false。
     */
    virtual bool owns(const void *pointer) const = 0;
    /**
     * @brief 读取当前存活与累计分配统计。
     * @return 统计快照。
     */
    virtual Stats stats() const = 0;
    /**
     * @brief 池的总容量（字节）；宿主堆模式没有容量概念时返回 0。用于内存预算诊断。
     * @return 池总字节数，无容量概念返回 0。
     */
    virtual std::size_t capacity() const { return 0; }
    /**
     * @brief 查询宿主分配是否直接使用系统 malloc。
     * @return 系统分配器为真，内存池为假。
     */
    virtual bool usesSystemMalloc() const { return false; }
};
/**
 * @brief 取当前线程绑定的分配器指针的引用，未绑定时为 nullptr。
 * @return 线程局部分配器指针的引用。
 */
inline RuntimeAllocator *&currentRuntimeAllocator()
{
    static thread_local RuntimeAllocator *allocator = nullptr;
    return allocator;
}
/**
 * @brief 获取或惰性创建进程默认运行时分配器。
 * @return 默认分配器指针。
 */
inline RuntimeAllocator *defaultRuntimeAllocator();
/**
 * @brief 取当前生效的分配器：优先线程局部绑定，否则返回默认分配器。
 * @return 生效的分配器指针。
 */
inline RuntimeAllocator *runtimeAllocator() { return currentRuntimeAllocator() ? currentRuntimeAllocator() : defaultRuntimeAllocator(); }
/**
 * @brief 把当前线程的分配器切换为指定实例；切换前分配的块仍归旧分配器所有。
 * @param allocator 新的线程局部分配器，nullptr 表示回退到默认分配器。
 */
inline void setRuntimeAllocator(RuntimeAllocator *allocator)
{
    // 旧分配器必须比由它分配的块活得更久；切换只改变后续分配与释放的入口。
    currentRuntimeAllocator() = allocator;
}
inline constexpr bool runtimeMemoryStatsAvailable = true;
inline constexpr std::size_t defaultRuntimeCapacity = 512u * 1024u * 1024u;
/**
 * @brief 取进程默认分配器槽位，供惰性创建与切换使用。
 * @return 默认分配器原子指针的引用。
 */
inline std::atomic<RuntimeAllocator *> &defaultRuntimeAllocatorSlot()
{
    static std::atomic<RuntimeAllocator *> pointer{ nullptr };
    return pointer;
}
/**
 * @brief 仅取已创建的默认分配器，不触发惰性创建。
 * @return 默认分配器指针，尚未创建时返回 nullptr。
 */
inline RuntimeAllocator *defaultRuntimeAllocatorIfCreated() { return defaultRuntimeAllocatorSlot().load(); }
/**
 * @brief 取进程早期后备分配器槽位，以便默认分配器切换后释放旧分配。
 * @return 后备分配器原子指针的引用。
 */
inline std::atomic<RuntimeAllocator *> &fallbackRuntimeAllocatorSlot()
{
    static std::atomic<RuntimeAllocator *> pointer{ nullptr };
    return pointer;
}

/* ---------------------------------------------------------------------------
 *  内存分配失败记录
 *
 *  分配失败记录原因并抛出 `std::bad_alloc`，宿主在执行边界报告预算和活动量。
 *
 *  本对象不吃 Lepus 池（纯 POD 成员），所以池耗尽之后仍然可读。
 * ------------------------------------------------------------------------- */

/**
 * @brief 一次内存分配失败的原因。
 */
enum class AllocationFailureReason
{
    None = 0,               ///< 没有触发。
    AllocatorExhausted = 1, ///< 运行时分配器无法满足请求或预算耗尽。
    HostHeapExhausted = 2,  ///< 宿主分配器无法满足请求。
};

/**
 * @brief 一次内存分配失败的快照，只在失败点记录。
 */
struct AllocationFailure
{
    AllocationFailureReason reason = AllocationFailureReason::None;  ///< 触发原因。
    std::size_t requestedBytes = 0;                ///< 本次请求的字节数。
    std::size_t liveBytes = 0;                     ///< 失败时池内还在用多少字节。
    std::size_t liveBlocks = 0;                    ///< 失败时池内还挂着几块。
    std::size_t capacity = 0;                      ///< 池总容量；宿主堆模式为 0。
    std::uint64_t sequence = 0;                    ///< 第几次触发（从 1 开始，跨分配不复位）。
};

/**
 * @brief 保存分配失败快照及待处理状态，不包含显式重启或水位配置。
 *
 * 桌面可能多线程，所以字段用原子；`pending` 置位后保持到 `clear()`，宿主处理失败后显式清除。
 */
class AllocationFailureSignal
{
    std::atomic<unsigned> reason_{ 0u };
    std::atomic<std::size_t> requestedBytes_{ 0 };
    std::atomic<std::size_t> liveBytes_{ 0 };
    std::atomic<std::size_t> liveBlocks_{ 0 };
    std::atomic<std::size_t> capacity_{ 0 };
    std::atomic<std::uint64_t> sequence_{ 0 };
    std::atomic<unsigned> pending_{ 0u };

    /**
     * @brief 发布一次不依赖动态分配的失败快照。
     * @param reason 失败原因。
     * @param requestedBytes 本次请求字节数。
     * @param liveBytes 失败时活动字节数。
     * @param liveBlocks 失败时活动块数。
     * @param capacity 分配器预算。
     */
    void note(AllocationFailureReason reason, std::size_t requestedBytes, std::size_t liveBytes,
              std::size_t liveBlocks, std::size_t capacity)
    {
        reason_.store(static_cast<unsigned>(reason), std::memory_order_relaxed);
        requestedBytes_.store(requestedBytes, std::memory_order_relaxed);
        liveBytes_.store(liveBytes, std::memory_order_relaxed);
        liveBlocks_.store(liveBlocks, std::memory_order_relaxed);
        capacity_.store(capacity, std::memory_order_relaxed);
        sequence_.fetch_add(1u, std::memory_order_relaxed);
        pending_.store(1u, std::memory_order_release); /* 最后一笔发布 */
    }

public:
    /**
     * @brief 记一次分配失败；`pending` 置位后一直保持到 `clear()`。
     * @param reason 失败原因。
     * @param requestedBytes 本次请求字节数。
     * @param liveBytes 失败时活动字节数。
     * @param liveBlocks 失败时活动块数。
     * @param capacity 分配器预算。
     */
    void recordFailure(AllocationFailureReason reason, std::size_t requestedBytes, std::size_t liveBytes,
                       std::size_t liveBlocks, std::size_t capacity)
    {
        note(reason, requestedBytes, liveBytes, liveBlocks, capacity);
    }
    /**
     * @brief 有没有待处理的触发。
     * @return 存在待处理失败返回 true，否则返回 false。
     */
    [[nodiscard]] bool pending() const { return pending_.load(std::memory_order_acquire) != 0u; }
    /**
     * @brief 待处理触发的原因。
     * @return 最近一次记录的失败原因。
     */
    [[nodiscard]] AllocationFailureReason reason() const
    {
        return static_cast<AllocationFailureReason>(reason_.load(std::memory_order_relaxed));
    }
    /**
     * @brief 读取触发快照（分配失败时才有意义）。
     * @return 最近一次分配失败的完整快照。
     */
    [[nodiscard]] AllocationFailure peek() const
    {
        AllocationFailure failure;
        failure.reason = reason();
        failure.requestedBytes = requestedBytes_.load(std::memory_order_relaxed);
        failure.liveBytes = liveBytes_.load(std::memory_order_relaxed);
        failure.liveBlocks = liveBlocks_.load(std::memory_order_relaxed);
        failure.capacity = capacity_.load(std::memory_order_relaxed);
        failure.sequence = sequence_.load(std::memory_order_relaxed);
        return failure;
    }
    /**
     * @brief 已累计的触发次数（跨分配不复位）。
     * @return 累计失败次数。
     */
    [[nodiscard]] std::uint64_t sequence() const { return sequence_.load(std::memory_order_relaxed); }
    /** @brief 清除待处理位，保留失败计数和快照。 */
    void clear() { pending_.store(0u, std::memory_order_release); }
};

/**
 * @brief 进程级分配失败状态，由宿主在错误边界检查。
 */
inline AllocationFailureSignal &allocationFailureSignal()
{
    static AllocationFailureSignal signal;
    return signal;
}

/**
 * @brief 小对象分组分配：一次向池要一整块，块内按固定尺寸切片。
 *
 * 池（TLSF）每块带 16 字节块头并向上取整到 16 字节：一条 23 字节的名字串要占 48
 * 字节，一半多是头与舍入。指令流、符号表这类结构里这种小对象是十万到百万级的，
 * 逐条分配除了浪费字节，还会把空闲表切成海量小块，命中率与碎片都变差。
 *
 * 所以按组分配：一次向池要 `blockBytes`（64 KiB），组内切成固定尺寸的片，每片的
 * 头退化成 8 字节标签。TLSF 的块大小永远是 16 的倍数（低 2 位用作空闲标志），
 * 所以「载荷前一个字的最低位为 1」可以安全地标记成本层的片，正常块不会撞上。
 * 分配到的指针仍然落在池的地址范围内，`release` 也仍然只收一个指针，上层
 * （容器、字符串）不需要任何改动。
 */
class SlabPool
{
public:
    static constexpr std::size_t blockBytes = 64u * 1024u;          ///< 一次向池要的字节数。
    static constexpr std::size_t tagBytes = sizeof(std::size_t);    ///< 每片的前缀：指向所属组的标签。
    static constexpr std::size_t maxPayload = 120u;                 ///< 超过这个字节数就别进小对象组。
    /// 片尺寸（含 8 字节标签）；覆盖 8/16/24/40/56/72/88/120 字节的载荷。
    static constexpr std::size_t sizes[] = { 16u, 24u, 32u, 48u, 64u, 80u, 96u, 128u };
    static constexpr std::size_t noChunk = static_cast<std::size_t>(-1);
    struct Group
    {
        unsigned char *base = nullptr;   ///< 组内切片起点（池块首地址）。
        std::size_t chunk = 0;           ///< 片尺寸（含标签）。
        std::size_t count = 0;           ///< 片数。
        std::size_t freeHead = noChunk;  ///< 空闲片下标链表头。
        std::size_t live = 0;            ///< 已交出的片数。
        Group *next = nullptr;           ///< 下一组。
    };
    SlabPool() = default;
    SlabPool(const SlabPool &) = delete;
    SlabPool &operator=(const SlabPool &) = delete;
    ~SlabPool() { abandon(); }
    /**
     * @brief 试探一次分配：不归本层管时返回 nullptr，交回池处理。
     * @param pool 底层池。
     * @param bytes 载荷字节数。
     * @param alignment 对齐要求（超过指针宽度就交回池）。
     * @return 载荷指针或 nullptr。
     */
    void *allocate(McPool *pool, std::size_t bytes, std::size_t alignment)
    {
        if (!pool || bytes == 0u || bytes > maxPayload || alignment > tagBytes) return nullptr;
        const std::size_t chunk = chunkFor(bytes);
        if (chunk == 0u) return nullptr;
        Group *group = groups_;
        while (group && (group->chunk != chunk || group->freeHead == noChunk)) group = group->next;
        if (!group && !(group = carve(pool, chunk))) return nullptr;
        const std::size_t index = group->freeHead;
        unsigned char *chunkAt = group->base + index * chunk;
        std::size_t next = noChunk;
        std::memcpy(&next, chunkAt + tagBytes, sizeof(next));
        group->freeHead = next;
        ++group->live;
        const std::size_t tag = reinterpret_cast<std::size_t>(group) | 1u;
        std::memcpy(chunkAt, &tag, sizeof(tag));
        return chunkAt + tagBytes;
    }
    /**
     * @brief 判断一个指针是不是本层的片。
     * @param pointer 载荷指针。
     * @return 是则返回 true（此时才该调用 `release`）。
     */
    static bool holds(const void *pointer)
    {
        std::size_t tag = 0;
        std::memcpy(&tag, static_cast<const unsigned char *>(pointer) - tagBytes, sizeof(tag));
        return (tag & 1u) != 0u;
    }
    /**
     * @brief 归还一片；整组都空了出来就顺手把组还给池。
     * @param pool 底层池。
     * @param pointer 载荷指针。
     * @return 标签与片位置都对得上时返回 true。
     */
    bool release(McPool *pool, void *pointer)
    {
        unsigned char *chunkAt = static_cast<unsigned char *>(pointer) - tagBytes;
        std::size_t tag = 0;
        std::memcpy(&tag, chunkAt, sizeof(tag));
        Group *group = reinterpret_cast<Group *>(tag & ~static_cast<std::size_t>(1u));
        if (!group || !group->base || group->chunk == 0u) return false;
        const std::size_t offset = static_cast<std::size_t>(chunkAt - group->base);
        if (offset % group->chunk != 0u) return false;
        const std::size_t index = offset / group->chunk;
        if (index >= group->count || group->live == 0u) return false;
        std::memcpy(chunkAt + tagBytes, &group->freeHead, sizeof(group->freeHead));
        group->freeHead = index;
        if (--group->live == 0u)
        {
            detach(group);
            if (pool) lepus_pool_release(pool, group->base);
            std::free(group);
        }
        return true;
    }
    /**
     * @brief 还有没有交出去没收回的片（泄漏检查用）。
     */
    bool hasLiveChunks() const
    {
        for (const Group *group = groups_; group; group = group->next)
            if (group->live != 0u) return true;
        return false;
    }
    /**
     * @brief 把整组还给池；调用前必须确认没有活动片。
     * @param pool 底层池。
     */
    void releaseAll(McPool *pool)
    {
        while (groups_)
        {
            Group *next = groups_->next;
            if (pool) lepus_pool_release(pool, groups_->base);
            std::free(groups_);
            groups_ = next;
        }
    }
    /**
     * @brief 只丢描述符、不还池（池已销毁时的兜底）。
     */
    void abandon()
    {
        while (groups_)
        {
            Group *next = groups_->next;
            std::free(groups_);
            groups_ = next;
        }
    }

private:
    /**
     * @brief 把一组从链表里摘掉。
     */
    void detach(Group *group)
    {
        Group **slot = &groups_;
        while (*slot && *slot != group) slot = &(*slot)->next;
        if (*slot) *slot = group->next;
    }
    /**
     * @brief 选一个够用的片尺寸。
     * @param bytes 载荷字节数。
     * @return 片尺寸；超出上限返回 0。
     */
    static std::size_t chunkFor(std::size_t bytes)
    {
        for (std::size_t size : sizes)
            if (bytes + tagBytes <= size) return size;
        return 0u;
    }
    /**
     * @brief 向池要一整块，切成片并把它们串成空闲链表。
     * @param pool 底层池。
     * @param chunk 片尺寸。
     * @return 新组；池或描述符不够时返回 nullptr。
     */
    Group *carve(McPool *pool, std::size_t chunk)
    {
        void *raw = lepus_pool_allocate(pool, blockBytes, tagBytes);
        if (!raw) return nullptr;
        Group *group = static_cast<Group *>(std::malloc(sizeof(Group)));
        if (!group) return nullptr; /* 池里那块先留着：容量代价一组 64 KiB，比丢掉分配好。 */
        group->base = static_cast<unsigned char *>(raw);
        group->chunk = chunk;
        group->count = blockBytes / chunk;
        group->live = 0;
        group->freeHead = 0;
        for (std::size_t index = 0; index < group->count; ++index)
        {
            const std::size_t following = index + 1u < group->count ? index + 1u : noChunk;
            std::memcpy(group->base + index * chunk + tagBytes, &following, sizeof(following));
        }
        group->next = groups_;
        groups_ = group;
        return group;
    }
    Group *groups_ = nullptr;  ///< 所有已切出的组。
};
/** @brief 在调用方提供的固定缓冲区上运行、带互斥锁保护的运行时内存池。 */
class BufferRuntimeArena : public RuntimeAllocator
{
    mutable std::mutex mutex_;
    void *buffer_;
    std::size_t bytes_;
    McPool pool_{};
    SlabPool slabs_{};  ///< 小对象按组分配，剩下的才逐块进池。
    Stats last_{};

public:
    /**
     * @brief 用外部缓冲区初始化池并直接开始分配。
     * @param buffer 调用方持有的缓冲区。
     * @param bytes 缓冲区字节数。
     */
    BufferRuntimeArena(void *buffer, std::size_t bytes) : buffer_(buffer), bytes_(bytes)
    {
        if (!lepus_pool_init(&pool_, buffer, bytes)) throw std::bad_alloc();
    }
    BufferRuntimeArena(const BufferRuntimeArena &) = delete;
    BufferRuntimeArena &operator=(const BufferRuntimeArena &) = delete;
    /**
     * @brief 取外部缓冲区容量。
     * @return 容量字节数。
     */
    std::size_t capacity() const override { return bytes_; }
    /**
     * @brief 按默认对齐从池或小对象组分配内存。
     * @param bytes 请求字节数。
     * @return 成功返回内存指针，失败返回 nullptr。
     */
    void *allocate(std::size_t bytes) override { return allocateAligned(bytes, alignof(std::max_align_t)); }
    /**
     * @brief 按指定对齐从池或小对象组分配内存。
     * @param bytes 请求字节数。
     * @param alignment 要求的 2 的幂对齐值。
     * @return 成功返回内存指针，池对齐不支持或空间不足返回 nullptr。
     */
    void *allocateAligned(std::size_t bytes, std::size_t alignment) override
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (void *small = slabs_.allocate(&pool_, bytes, alignment)) return small;
        return lepus_pool_allocate(&pool_, bytes, alignment);
    }
    /**
     * @brief 释放由本 arena 分配的内存，小对象片归还所属组。
     * @param p 先前分配的指针。
     * @return 释放成功返回 true，指针非法或重复释放返回 false。
     */
    bool release(void *p) override
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (SlabPool::holds(p)) return slabs_.release(&pool_, p);
        return lepus_pool_release(&pool_, p) != 0;
    }
    /**
     * @brief 判断指针是否落在本 arena 的缓冲区内。
     * @param p 待检查的指针。
     * @return 属于本 arena 返回 true，否则返回 false。
     */
    bool owns(const void *p) const override { return lepus_pool_owns(&pool_, p) != 0; }
    /**
     * @brief 读取底层池的当前统计。
     * @return 存活与累计分配统计快照。
     */
    Stats stats() const override
    {
        std::lock_guard<std::mutex> lock(mutex_);
        return { pool_.stats.live_bytes, pool_.stats.live_blocks, pool_.stats.peak_bytes, pool_.stats.total_blocks };
    }
    /**
     * @brief 取上一次 finish() 保存的统计快照。
     * @return 上次结束时的统计；未结束前为零值。
     */
    Stats lastRunStats() const { return last_; }
    /**
     * @brief 取上一次 finish() 记录的峰值存活字节数。
     * @return 峰值字节数。
     */
    std::size_t peakBytes() const { return last_.peakBytes; }
    /**
     * @brief 归还空闲小对象组、清零缓冲区并保存统计；仍有活动块时直接中止进程。
     */
    void finish()
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!pool_.storage) return;
        /* 组本身也要还，否则块数归不了零；有片没还就是真泄漏，直接留给下面的检查报错。 */
        if (!slabs_.hasLiveChunks()) slabs_.releaseAll(&pool_);
        if (pool_.stats.live_blocks)
        {
            std::fputs("运行时分配器：仍有活动块，不能清零\n", stderr);
            std::abort();
        }
        McPoolStats saved{};
        lepus_pool_finish(&pool_, &saved);
        last_ = { saved.live_bytes, saved.live_blocks, saved.peak_bytes, saved.total_blocks };
    }
    /**
     * @brief 开始新一次运行：确认无活动块，必要时重新初始化池。
     */
    void begin()
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (pool_.stats.live_blocks) throw std::bad_alloc();
        if (!pool_.storage && !lepus_pool_init(&pool_, buffer_, bytes_)) throw std::bad_alloc();
    }
};
/** @brief 自行 malloc/free 存储、析构时自动清理的运行时 arena。 */
class DynamicRuntimeArena final : public BufferRuntimeArena
{
    void *storage_;
    /**
     * @brief 向系统申请至少 64 字节的 arena 存储。
     * @param bytes 申请字节数。
     * @return 系统分配的指针。
     */
    static void *reserve(std::size_t bytes)
    {
        if (bytes < 64) throw std::bad_alloc();
        void *p = std::malloc(bytes);
        if (!p) throw std::bad_alloc();
        return p;
    }
    /**
     * @brief 以已分配的存储构造 arena。
     * @param storage 系统分配的缓冲区。
     * @param bytes 缓冲区字节数。
     */
    DynamicRuntimeArena(void *storage, std::size_t bytes) : BufferRuntimeArena(storage, bytes), storage_(storage) {}

public:
    /**
     * @brief 按指定容量分配存储并初始化运行时 arena。
     * @param bytes arena 容量，默认 512 MiB，最小 64 字节。
     */
    explicit DynamicRuntimeArena(std::size_t bytes = defaultRuntimeCapacity) : DynamicRuntimeArena(reserve(bytes), bytes) {}
    /** @brief 先结束池并清零存储，再释放系统缓冲区。 */
    ~DynamicRuntimeArena() override
    {
        finish();
        std::free(storage_);
    }
};
/**
 * @brief 获取进程选定的默认分配器，按需初始化宿主后备池。
 * @return 默认分配器；禁用后备池且宿主未配置分配器时抛出分配异常。
 */
inline RuntimeAllocator *defaultRuntimeAllocator()
{
    if (auto *allocator = defaultRuntimeAllocatorIfCreated()) return allocator;
#ifdef NO_LEPUS_DEFAULT_POOL
    throw std::bad_alloc();
#else
    // 刻意比静态容器析构活得更久，并保留在静态存储中；不拦截全局 new/delete。
    alignas(DynamicRuntimeArena) static unsigned char storage[sizeof(DynamicRuntimeArena)];
    static auto *arena = [] {
        auto *result = new (storage) DynamicRuntimeArena();
        fallbackRuntimeAllocatorSlot().store(result);
        defaultRuntimeAllocatorSlot().store(result);
        return result;
    }();
    return arena;
#endif
}
/** @brief RAII 绑定一次运行时会话：开始 arena、切换线程分配器，析构时恢复并清零。 */
class RuntimeSession
{
    BufferRuntimeArena &arena_;
    RuntimeAllocator *previous_;

public:
    /**
     * @brief 开始 arena 并把当前线程的分配器切换为它。
     * @param arena 已构造的缓冲区 arena。
     */
    explicit RuntimeSession(BufferRuntimeArena &arena) : arena_(arena), previous_(currentRuntimeAllocator())
    {
        arena_.begin();
        setRuntimeAllocator(&arena_);
    }
    /** @brief 恢复先前线程分配器并结束 arena 会话。 */
    ~RuntimeSession()
    {
        setRuntimeAllocator(previous_);
        arena_.finish();
    }
    RuntimeSession(const RuntimeSession &) = delete;
    RuntimeSession &operator=(const RuntimeSession &) = delete;
};
/** @brief RAII 临时切换当前线程的运行时分配器，析构时恢复原分配器。 */
class AllocationScope
{
    RuntimeAllocator *previous_;

public:
    /**
     * @brief 保存当前线程分配器并切换到 owner。
     * @param owner 新生效的分配器，nullptr 表示回退默认分配器。
     */
    explicit AllocationScope(RuntimeAllocator *owner) : previous_(currentRuntimeAllocator()) { setRuntimeAllocator(owner); }
    /** @brief 恢复构造时保存的线程分配器。 */
    ~AllocationScope() { setRuntimeAllocator(previous_); }
    AllocationScope(const AllocationScope &) = delete;
    AllocationScope &operator=(const AllocationScope &) = delete;
};
/** @brief 使用内嵌定长数组作为存储、带互斥锁保护的运行时 arena。 */
template <std::size_t Capacity>
class StaticRuntimeArena final : public RuntimeAllocator
{
    static_assert(Capacity >= 64, "runtime arena capacity must be at least 64 bytes");
    alignas(std::max_align_t) unsigned char storage_[Capacity];
    McPool pool_{};
    SlabPool slabs_{};     ///< 小对象按组分配，剩下的才逐块进池。
    mutable std::mutex mutex_; /* 静态 arena 可能被并发的运行时线程共用，和 BufferRuntimeArena 一样加锁 */
public:
    /** @brief 初始化内嵌池，准备分配。 */
    StaticRuntimeArena() { reset(); }
    /**
     * @brief 归还空闲组并重建内嵌池；仍有活动块时直接中止进程。
     */
    void reset()
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (slabs_.hasLiveChunks())
        {
            std::fputs("运行时分配器：仍有活动块，不能重置\n", stderr);
            std::abort();
        }
        slabs_.releaseAll(&pool_); /* 组本身也占块，先还掉再判泄漏 */
        if (pool_.stats.live_blocks)
        {
            std::fputs("运行时分配器：仍有活动块，不能重置\n", stderr);
            std::abort();
        }
        lepus_pool_init(&pool_, storage_, Capacity);
    }
    /**
     * @brief 取内嵌存储容量。
     * @return 容量字节数。
     */
    std::size_t capacity() const override { return pool_.capacity; }
    /**
     * @brief 按默认对齐从池或小对象组分配内存。
     * @param bytes 请求字节数。
     * @return 成功返回内存指针，失败返回 nullptr。
     */
    void *allocate(std::size_t bytes) override { return allocateAligned(bytes, alignof(std::max_align_t)); }
    /**
     * @brief 按指定对齐从池或小对象组分配内存。
     * @param bytes 请求字节数。
     * @param alignment 要求的 2 的幂对齐值。
     * @return 成功返回内存指针，池对齐不支持或空间不足返回 nullptr。
     */
    void *allocateAligned(std::size_t bytes, std::size_t alignment) override
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (void *small = slabs_.allocate(&pool_, bytes, alignment)) return small;
        return lepus_pool_allocate(&pool_, bytes, alignment);
    }
    /**
     * @brief 释放由本 arena 分配的内存，小对象片归还所属组。
     * @param p 先前分配的指针。
     * @return 释放成功返回 true，指针非法或重复释放返回 false。
     */
    bool release(void *p) override
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (SlabPool::holds(p)) return slabs_.release(&pool_, p);
        return lepus_pool_release(&pool_, p) != 0;
    }
    /**
     * @brief 判断指针是否落在本 arena 的内嵌存储内。
     * @param p 待检查的指针。
     * @return 属于本 arena 返回 true，否则返回 false。
     */
    bool owns(const void *p) const override
    {
        std::lock_guard<std::mutex> lock(mutex_);
        return lepus_pool_owns(&pool_, p) != 0;
    }
    /**
     * @brief 读取底层池的当前统计。
     * @return 存活与累计分配统计快照。
     */
    Stats stats() const override
    {
        std::lock_guard<std::mutex> lock(mutex_);
        return { pool_.stats.live_bytes, pool_.stats.live_blocks, pool_.stats.peak_bytes, pool_.stats.total_blocks };
    }
};
}  // namespace Memory
namespace Memory
{
/**
 * @brief 按指定对齐向分配器申请内存，失败时记录失败快照并抛出 std::bad_alloc。
 * @param owner 目标分配器，为空时使用默认分配器。
 * @param bytes 请求字节数。
 * @param alignment 要求的 2 的幂对齐值。
 * @return 分配成功的内存指针。
 */
inline void *allocate(Memory::RuntimeAllocator *owner, std::size_t bytes, std::size_t alignment)
{
    if (!owner) owner = Memory::defaultRuntimeAllocator();
    void *p = owner->allocateAligned(bytes, alignment);
    if (!p)
    {
        /* 分配失败快照不依赖池；记录预算和活动量后抛出 std::bad_alloc，
         * 由执行边界报告失败。 */
        const RuntimeAllocator::Stats stats = owner->stats();
        allocationFailureSignal().recordFailure(AllocationFailureReason::AllocatorExhausted,
                                      bytes, stats.liveBytes, stats.liveBlocks, owner->capacity());
        if (owner) std::fprintf(stderr, "运行时分配器：arena 用尽（要 %zu 字节）\n", bytes);
        throw std::bad_alloc();
    }
    return p;
}
/**
 * @brief 归还由运行时分配器分配的内存；空指针直接返回，无效指针中止进程。
 * @param owner 原分配器；为空时尝试默认分配器及早期后备池。
 * @param p 待释放的内存指针。
 */
inline void release(Memory::RuntimeAllocator *owner, void *p) noexcept
{
    if (!p) return;
    if (owner)
    {
        if (owner->release(p)) return;
    }
    else
    {
        auto *selected = Memory::defaultRuntimeAllocator();
        if (selected->release(p)) return;
        auto *fallback = Memory::fallbackRuntimeAllocatorSlot().load();
        if (fallback && fallback != selected && fallback->owns(p) && fallback->release(p)) return;
    }
    std::fputs("运行时分配器：无效或重复释放 arena 内存\n", stderr);
    std::abort();
}
template <class T>
class Allocator
{
public:
    using value_type = T;
    using propagate_on_container_move_assignment = std::true_type;
    using propagate_on_container_swap = std::true_type;
    using propagate_on_container_copy_assignment = std::false_type;
    Memory::RuntimeAllocator *owner = Memory::currentRuntimeAllocator();
    /** @brief 构造绑定到当前线程分配器的容器分配器。 */
    Allocator() noexcept = default;
    /**
     * @brief 构造绑定到指定运行时分配器的容器分配器。
     * @param p 目标分配器。
     */
    explicit Allocator(Memory::RuntimeAllocator *p) noexcept : owner(p) {}
    /**
     * @brief 从其它元素类型的分配器转换，保留同一 owner。
     * @param other 源分配器。
     */
    template <class U>
    Allocator(const Allocator<U> &other) noexcept : owner(other.owner)
    {
    }
    /**
     * @brief 容器拷贝构造时返回默认分配器而非复制 owner。
     * @return 新的默认分配器。
     */
    Allocator select_on_container_copy_construction() const noexcept { return Allocator(); }
    /**
     * @brief 为 count 个 T 分配未构造的存储。
     * @param count 元素个数。
     * @return 指向存储的 T 指针；字节数溢出抛出 std::bad_array_new_length，分配失败抛出 std::bad_alloc。
     */
    T *allocate(std::size_t count)
    {
        if (count > std::numeric_limits<std::size_t>::max() / sizeof(T)) throw std::bad_array_new_length();
        return static_cast<T *>(Memory::allocate(owner, count * sizeof(T), alignof(T)));
    }
    /**
     * @brief 归还由本分配器分配的存储，不调用析构。
     * @param p 待归还的指针。
     * @param count 元素个数（未使用）。
     */
    void deallocate(T *p, std::size_t) noexcept { Memory::release(owner, p); }
    /**
     * @brief 判断两个分配器是否绑定同一 owner。
     * @param other 比较对象。
     * @return owner 相同返回 true。
     */
    template <class U>
    bool operator==(const Allocator<U> &other) const noexcept
    { return owner == other.owner; }
    /**
     * @brief 判断两个分配器是否绑定不同 owner。
     * @param other 比较对象。
     * @return owner 不同返回 true。
     */
    template <class U>
    bool operator!=(const Allocator<U> &other) const noexcept
    { return !(*this == other); }
};
template <class T>
struct Deleter
{
    Memory::RuntimeAllocator *owner = nullptr;
    void *allocation = nullptr;
    void (*destroy)(void *) = nullptr;
    Deleter() = default;
    Deleter(Memory::RuntimeAllocator *o, void *p, void (*d)(void *)) : owner(o), allocation(p), destroy(d) {}
    template <class U>
    Deleter(const Deleter<U> &d) noexcept : owner(d.owner), allocation(d.allocation), destroy(d.destroy)
    {
    }
    void operator()(T *p) const noexcept
    {
        if (!p) return;
        if (!destroy) std::abort();
        destroy(allocation);
        Memory::release(owner, allocation);
    }
};
#ifdef LEPUS_CUSTOM_ALLOCATOR
template <class T>
using ContainerAllocator = Allocator<T>;
template <class T>
using UniquePtr = std::unique_ptr<T, Deleter<T>>;
/**
 * @brief 在当前运行时分配器上构造 T 并返回带自定义删除器的独占指针。
 * @param args 转发给 T 构造函数的实参。
 * @return 持有新建对象的 UniquePtr；构造抛异常时先归还原始存储。
 */
template <class T, class... Args>
UniquePtr<T> makeUnique(Args &&...args)
{
    auto *owner = Memory::runtimeAllocator();
    void *storage = Memory::allocate(owner, sizeof(T), alignof(T));
    try
    {
        T *object = new (storage) T(std::forward<Args>(args)...);
        return UniquePtr<T>(object, Deleter<T>(owner, storage, [](void *p) { static_cast<T *>(p)->~T(); }));
    } catch (...)
    {
        Memory::release(owner, storage);
        throw;
    }
}
/**
 * @brief 用当前运行时分配器构造 T 并返回共享指针。
 * @param args 转发给 T 构造函数的实参。
 * @return 持有新建对象的 std::shared_ptr。
 */
template <class T, class... Args>
std::shared_ptr<T> makeShared(Args &&...args)
{ return std::allocate_shared<T>(Allocator<T>(), std::forward<Args>(args)...); }
#else
template <class T>
using ContainerAllocator = std::allocator<T>;
template <class T>
using UniquePtr = std::unique_ptr<T>;
/**
 * @brief 使用标准分配器构造 T 并返回独占指针。
 * @param args 转发给 T 构造函数的实参。
 * @return 持有新建对象的 std::unique_ptr。
 */
template <class T, class... Args>
UniquePtr<T> makeUnique(Args &&...args)
{ return std::make_unique<T>(std::forward<Args>(args)...); }
/**
 * @brief 使用标准分配器构造 T 并返回共享指针。
 * @param args 转发给 T 构造函数的实参。
 * @return 持有新建对象的 std::shared_ptr。
 */
template <class T, class... Args>
std::shared_ptr<T> makeShared(Args &&...args)
{ return std::make_shared<T>(std::forward<Args>(args)...); }
#endif
#ifdef LEPUS_CUSTOM_ALLOCATOR
template <class Signature>
class Function;
template <class R, class... Args>
class Function<R(Args...)>
{
    struct Callable
    {
        virtual ~Callable() = default;
        virtual R call(Args... args) = 0;
        virtual std::shared_ptr<Callable> clone() const = 0;
    };
    template <class F>
    struct Holder final : Callable
    {
        F function;
        explicit Holder(F f) : function(std::move(f)) {}
        R call(Args... args) override { return std::invoke(function, std::forward<Args>(args)...); }
        std::shared_ptr<Callable> clone() const override { return makeShared<Holder<F>>(function); }
    };
    std::shared_ptr<Callable> callable_;

public:
    Function() = default;
    Function(std::nullptr_t) {}
    Function(const Function &f) : callable_(f.callable_ ? f.callable_->clone() : nullptr) {}
    Function(Function &&) noexcept = default;
    Function &operator=(const Function &f)
    {
        Function copy(f);
        callable_.swap(copy.callable_);
        return *this;
    }
    Function &operator=(Function &&) noexcept = default;
    Function &operator=(std::nullptr_t)
    {
        callable_.reset();
        return *this;
    }
    template <class F, class = std::enable_if_t<!std::is_same_v<std::decay_t<F>, Function> && std::is_invocable_r_v<R, F &, Args...>>>
    Function(F f) : callable_(makeShared<Holder<std::decay_t<F>>>(std::move(f)))
    {
    }
    /**
     * @brief 判断是否持有可调用目标。
     * @return 已绑定可调用对象返回 true。
     */
    explicit operator bool() const noexcept { return bool(callable_); }
    /**
     * @brief 判断可调用包装是否为空。
     * @param f 待检查的包装。
     * @return 未绑定目标返回 true。
     */
    friend bool operator==(const Function &f, std::nullptr_t) noexcept { return !f.callable_; }
    /**
     * @brief 判断可调用包装是否非空。
     * @param f 待检查的包装。
     * @return 已绑定目标返回 true。
     */
    friend bool operator!=(const Function &f, std::nullptr_t) noexcept { return bool(f.callable_); }
    /**
     * @brief 判断可调用包装是否为空（nullptr 在左）。
     * @param f 待检查的包装。
     * @return 未绑定目标返回 true。
     */
    friend bool operator==(std::nullptr_t, const Function &f) noexcept { return !f.callable_; }
    /**
     * @brief 判断可调用包装是否非空（nullptr 在左）。
     * @param f 待检查的包装。
     * @return 已绑定目标返回 true。
     */
    friend bool operator!=(std::nullptr_t, const Function &f) noexcept { return bool(f.callable_); }
    /**
     * @brief 调用绑定的可调用目标；为空时抛出 std::bad_function_call。
     * @param args 转发给目标的参数。
     * @return 目标调用的返回值。
     */
    R operator()(Args... args) const
    {
        if (!callable_) throw std::bad_function_call();
        return callable_->call(std::forward<Args>(args)...);
    }
};
#else
template <class T>
using Function = std::function<T>;
#endif
template <class T>
using Vector = std::vector<T, ContainerAllocator<T>>;
template <class T>
using Deque = std::deque<T, ContainerAllocator<T>>;
template <class T>
using List = std::list<T, ContainerAllocator<T>>;
template <class K, class V, class C = std::less<K>>
using Map = std::map<K, V, C, ContainerAllocator<std::pair<const K, V>>>;
template <class K, class C = std::less<K>>
using Set = std::set<K, C, ContainerAllocator<K>>;
template <class K, class V, class H = std::hash<K>, class E = std::equal_to<K>>
using UnorderedMap = std::unordered_map<K, V, H, E, ContainerAllocator<std::pair<const K, V>>>;
template <class K, class H = std::hash<K>, class E = std::equal_to<K>>
using UnorderedSet = std::unordered_set<K, H, E, ContainerAllocator<K>>;
#ifdef LEPUS_CUSTOM_ALLOCATOR
class String : public std::basic_string<char, std::char_traits<char>, Allocator<char>>
{
    using Base = std::basic_string<char, std::char_traits<char>, Allocator<char>>;

public:
    using Base::Base;
    using Base::operator=;
    String() = default;
    String(const String &) = default;
    String(String &&) noexcept = default;
    String &operator=(const String &) = default;
    String &operator=(String &&) noexcept = default;
    String(const Base &s) : Base(s) {}
    String(Base &&s) : Base(std::move(s)) {}
    /**
     * @brief 从 std::string 拷贝构造运行时字符串。
     * @param s 源标准字符串。
     */
    String(const std::string &s) : Base(s.data(), s.size()) {}
    /**
     * @brief 从字符串视图拷贝构造运行时字符串。
     * @param s 源字符串视图。
     */
    String(std::string_view s) : Base(s.data(), s.size()) {}
    /** @brief 转换为 std::string，按字节拷贝内容。 */
    operator std::string() const { return std::string(data(), size()); }
    /** @brief 按 UTF-8 字节转换为 std::filesystem::path。 */
    operator std::filesystem::path() const { return std::filesystem::u8path(data(), data() + size()); }
    /**
     * @brief 截取子串并仍使用当前运行时分配器。
     * @param pos 起始下标。
     * @param count 截取长度，默认为到末尾。
     * @return 截取得到的运行时字符串。
     */
    String substr(std::size_t pos = 0, std::size_t count = Base::npos) const { return String(Base::substr(pos, count)); }
    friend String operator+(String a, const String &b)
    {
        a.append(b);
        return a;
    }
    friend String operator+(String a, const char *b)
    {
        a.append(b);
        return a;
    }
    friend String operator+(const char *a, const String &b)
    {
        String r(a);
        r.append(b);
        return r;
    }
    friend String operator+(String a, const std::string &b)
    {
        a.append(b.data(), b.size());
        return a;
    }
    friend String operator+(const std::string &a, const String &b)
    {
        String r(a);
        r.append(b);
        return r;
    }
    friend String operator+(String a, char b)
    {
        a.push_back(b);
        return a;
    }
    friend String operator+(char a, const String &b)
    {
        String r(1, a);
        r.append(b);
        return r;
    }
};
#else
using String = std::string;
#endif
/**
 * @brief 把可转换为字符串的标量转为运行时 String。
 * @param value 待转换的数值。
 * @return 数值的十进制文本。
 */
template <class T>
String toString(T value)
{ return String(std::to_string(value)); }
/**
 * @brief 把运行时 String 的 UTF-8 字节解释为平台路径。
 * @param text UTF-8 路径文本。
 * @return 对应的 std::filesystem::path。
 */
inline std::filesystem::path u8path(const String &text) { return std::filesystem::u8path(text.data(), text.data() + text.size()); }
#ifdef LEPUS_CUSTOM_ALLOCATOR
/** @brief 为使用运行时分配器的字符串流补充返回 String 的 str()。 */
template <class Stream>
class TextStream : public Stream
{
public:
    using Stream::Stream;
    using Stream::str;
    /**
     * @brief 取流缓冲中的文本并转为运行时 String。
     * @return 流内容拷贝。
     */
    String str() const { return String(Stream::str()); }
};
using OutputStringStream = TextStream<std::basic_ostringstream<char, std::char_traits<char>, Allocator<char>>>;
using InputStringStream = TextStream<std::basic_istringstream<char, std::char_traits<char>, Allocator<char>>>;
using StringStream = TextStream<std::basic_stringstream<char, std::char_traits<char>, Allocator<char>>>;
#else
using OutputStringStream = std::ostringstream;
using InputStringStream = std::istringstream;
using StringStream = std::stringstream;
#endif
/**
 * @brief 取绑定默认运行时分配器的容器分配器，供长生命周期容器使用。
 * @return 默认分配器对应的 ContainerAllocator。
 */
template <class T>
ContainerAllocator<T> persistentAllocator()
{
#ifdef LEPUS_CUSTOM_ALLOCATOR
    return ContainerAllocator<T>(Memory::defaultRuntimeAllocator());
#else
    return ContainerAllocator<T>();
#endif
}
}  // namespace Memory
#ifdef LEPUS_CUSTOM_ALLOCATOR
namespace std
{
/** @brief 为运行时 String 提供 std::hash 特化。 */
template <>
struct hash<Memory::String>
{
    /**
     * @brief 对字符串字节内容求哈希。
     * @param s 待求哈希的运行时字符串。
     * @return 哈希值。
     */
    size_t operator()(const Memory::String &s) const noexcept { return hash<string_view>()(string_view(s.data(), s.size())); }
};
}  // namespace std
#endif
#endif
