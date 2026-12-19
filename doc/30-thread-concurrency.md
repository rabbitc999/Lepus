# 任务、通道与共享状态

<!-- LANGUAGE NAVIGATION -->
[English](en/30-thread-concurrency.md) · **简体中文**
<!-- END LANGUAGE NAVIGATION -->

[文档索引](README.md) · [English](en/30-thread-concurrency.md)

并发原语全部位于自动加载的 `std::core` 中，不再需要 `import std::thread;` 或 `import std::concurrency;`。线程运行时默认启用；`run`／`aot` 构建传入 `--no-threads` 会关闭线程执行，此时创建任务或使用通道会报告「多线程已关闭；run／aot 构建时去掉 --no-threads」。

## 任务与隔离

`spawn<T>(T fn() work)` 创建无参静态任务，`spawnWith<T,A>(A argument, T fn(A) work)` 在创建时复制初始参数，两者都返回 `Task<T>`。任务入口必须是无捕获的静态函数，并且必须有非 `void` 返回值；`join()` 等待任务结束并取回该结果。`Task<T>` 是 `@MoveOnly` 的，不能通过复制克隆底层任务；`cancel()` 发出协作取消请求，`isFinished()` 查询是否已结束，`detach()` 放弃等待结果。

每个工作线程有独立的堆与全局数据区快照，普通全局变量不会在任务之间共享。跨线程传值支持标量、字符串、容器（List／Map／Set）及可递归复制的普通值结构体；引用、数组、拥有资源、`Any` 和带捕获的闭包不能跨线程传递。任务内 panic 仍按运行级失败规则终止进程。

`stopRequested()` 供任务查询协作取消请求；`sleepFor(millis)` 接受非负毫秒并返回 `READY`，负毫秒报错。取消不会在任意赋值中间强行终止线程，任务应在安全位置检查请求并正常返回。

## 有界通道

`channel<T>(capacity)` 创建有界多生产者多消费者通道，返回 `(Sender<T>, Receiver<T>)`。容量须为 1..1048576，每次运行最多保留 1024 个活动通道。`Sender<T>` 可复制，所有副本指向同一队列；`Receiver<T>` 是 `@MoveOnly` 的。通道载荷按值复制并遵循跨线程传值规则，类型由首次使用确定，不匹配会报错。

发送接口为 `send`、`trySend`、`sendFor`，成功返回 `READY`，满队列、关闭或超时返回对应状态码。接收接口为 `receive`、`tryReceive`、`receiveFor`，返回带 `status` 与 `value` 的 `Receive<T>`，仅在 `isReady()` 为真时读取 `value`。`close()` 关闭发送方向，接收方排空已有消息后得到 `CLOSED`。等待期间保持队列存储存活，运行结束统一清理剩余通道。

状态码定义在 `std::core`：

| 常量 | 值 | 含义 |
| --- | --- | --- |
| READY | 0 | 操作完成 |
| TIMEOUT | 1 | 等待超时或非阻塞接收无值 |
| CLOSED | 2 | 通道关闭 |
| CANCELLED | 3 | 执行被取消 |
| FULL | 4 | 非阻塞发送遇到满队列 |
| FAILED | 5 | 任务失败 |
| INVALID | 6 | 无效句柄 |

## 共享状态与锁

`Arc<T>` 是原子引用计数共享所有权句柄：`Arc<T>::create(value)` 捕获不可变快照，复制句柄或调用 `clone()` 增加强引用，`close()` 释放当前句柄，最后一份强引用释放载荷。`Arc<T>::get()` 返回调用线程中的独立值副本；修改原值或取回的副本不会更新共享快照。`Weak<T>` 通过 `downgrade()` 创建，可独立复制和跨线程发送；`upgrade()` 尝试取得 `Arc<T>`，`isExpired()` 只观察查询当时的状态。

`Atomic<T>` 提供原子槽，方法包括 `create`、`load`、`store`、`swap`、`fetchAdd`、`compareExchange` 和 `id`；`fetchAdd` 与 `compareExchange` 仅支持 `int64` 槽。`RwLock<T>` 提供读守卫与写守卫：`read()`／`withRead` 取得只读访问，`write()`／`withWrite` 取得可写访问；读写守卫离开作用域自动释放，并且都是 `!Send`、`!Sync`，不能跨任务传递。`Mutex<T>` 提供独占访问：`lock()`／`withLock`，同样使用可自动释放的写守卫。

`Arc<T>` 与 `Weak<T>` 的载荷、通道消息和任务初始参数使用同一套跨线程传值规则；借用引用、数组、独占资源和 `Any` 不能作为共享载荷。多个任务需要更新同一状态时，把 `Atomic<T>`、`RwLock<T>` 或 `Mutex<T>` 放入 `Arc`，通过显式句柄共享，不要依赖全局变量。不要在持锁回调中等待另一个任务或再次申请同一把锁，以免形成死锁。

## Send 与 Sync

`Send` 与 `Sync` 是 `std::core` 的自动标记 trait：编译器按结构体、枚举字段与引用形态推导，`Arc<T>` 显式实现 `Send` 与 `Sync`，读写守卫显式否定 `Send`／`Sync`。泛型约束 `T: Send`／`T: Sync` 在具体类型实参上检查结果；`T &const` 依赖 `T: Sync`，`T &mut`、`T &cell`、`T *mut` 不满足 `Send`／`Sync`。

`&arc`、`&weak`、`&atom`、`&rwlock` 是语言层的并发持有修饰符，分别等价于 `Arc<T>`、`Weak<T>`、`Atomic<T>`、`RwLock<T>`，详见[语言参考](04-language-reference.md)。

## 选择与边界

任务适合彼此独立的工作，通道适合明确的消息所有权与结束状态，`Arc` 与锁适合需要共同读写的共享状态。每个任务有独立堆和全局数据快照，套接字等由创建上下文拥有的资源不能直接传给 `spawnWith`；单线程内用非阻塞轮询交错多个连接，可以避免慢客户端阻塞其他连接。固定工作线程执行 CPU 密集任务时也不会自动获得多核并行之外的额外保证。

当前核心库不包含显式事件队列、定时源和独立单调时钟模块；限时通信直接使用毫秒参数。并发用法见[书稿第 21 章](book/21-并发与线程.md)与[语言参考](04-language-reference.md)。
