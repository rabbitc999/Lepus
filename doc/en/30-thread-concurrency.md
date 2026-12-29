# Tasks, channels and shared state

<!-- LANGUAGE NAVIGATION -->
**English** · [简体中文](../30-thread-concurrency.md)
<!-- END LANGUAGE NAVIGATION -->

[Documentation index](README.md) · [中文](30-thread-concurrency.md)

All concurrency primitives live in the auto-loaded `std::core` module; `import std::thread;` and `import std::concurrency;` are no longer needed. The thread runtime is enabled by default. Passing `--no-threads` to `run` or `build` builds disables thread execution; creating tasks or using channels then reports “Multithreading is disabled; remove --no-threads when building with run/build”.

## Tasks and isolation

`spawn<T>(T fn() work)` creates a parameterless static task, while `spawnWith<T,A>(A argument, T fn(A) work)` copies an initial argument at creation time; both return `Task<T>`. Task entries must be non-capturing static functions with a non-`void` return value. `join()` waits for the task and returns that result. `Task<T>` is `@MoveOnly` and cannot clone the underlying task by copying; `cancel()` issues a cooperative cancellation request, `isFinished()` queries completion, and `detach()` abandons the result.

Each worker thread has an isolated heap and a snapshot of global data, so ordinary globals are not shared between tasks. Cross-thread values include scalars, strings, containers (List/Map/Set) and recursively copyable ordinary value structs. References, arrays, owning resources, `Any` and capturing closures cannot cross threads. A panic inside a task still terminates the process under the runtime-level failure rule.

`stopRequested()` lets a task observe a cooperative cancellation request. `sleepFor(millis)` accepts nonnegative milliseconds and returns `READY`; negative values are rejected. Cancellation never forcibly kills a thread in the middle of an assignment; the task should check the request at safe points and return normally.

## Bounded channels

`channel<T>(capacity)` creates a bounded multi-producer multi-consumer channel and returns `(Sender<T>, Receiver<T>)`. Capacity must be 1..1048576, and a run keeps at most 1024 active channels. `Sender<T>` is copyable and all copies refer to the same queue; `Receiver<T>` is `@MoveOnly`. Payloads are copied by value under the cross-thread transfer rules; the payload type is fixed by first use, and a mismatch reports an error.

Sending uses `send`, `trySend` and `sendFor`, returning `READY` on success or the corresponding status on a full queue, closed channel or timeout. Receiving uses `receive`, `tryReceive` and `receiveFor`, returning `Receive<T>` with `status` and `value`; read `value` only when `isReady()` is true. `close()` closes the sending side, and the receiver drains queued messages before receiving `CLOSED`. Queue storage stays alive while waiting, and remaining channels are cleaned up when the run ends.

Status codes are defined in `std::core`:

| Constant | Value | Meaning |
| --- | --- | --- |
| READY | 0 | operation completed |
| TIMEOUT | 1 | wait timed out or nonblocking receive had no value |
| CLOSED | 2 | channel closed |
| CANCELLED | 3 | execution cancelled |
| FULL | 4 | nonblocking send hit a full queue |
| FAILED | 5 | task failed |
| INVALID | 6 | invalid handle |

## Shared state and locks

`Arc<T>` is an atomic reference-counted shared-ownership handle: `Arc<T>::create(value)` captures an immutable snapshot; copying the handle or calling `clone()` adds a strong reference; `close()` releases the current handle; and the last strong reference releases the payload. `Arc<T>::get()` returns an independent value copy in the calling thread; editing the original or the returned copy does not update the shared snapshot. `Weak<T>` is created with `downgrade()`, can be copied and sent across threads, and provides `upgrade()` to obtain an `Arc<T>` plus `isExpired()`, which observes only the state at the moment of the call.

`Atomic<T>` provides an atomic slot with `create`, `load`, `store`, `swap`, `fetchAdd`, `compareExchange` and `id`; `fetchAdd` and `compareExchange` accept only `int64` slots. `RwLock<T>` provides read and write guards: `read()` / `withRead` for read-only access and `write()` / `withWrite` for writable access. Guards release automatically on scope exit and are both `!Send` and `!Sync`, so they cannot cross tasks. `Mutex<T>` provides exclusive access through `lock()` / `withLock` and also uses a write guard that releases automatically.

Payloads of `Arc<T>` and `Weak<T>`, channel messages and task initial arguments share the same cross-thread transfer rules; borrowed references, arrays, exclusive resources and `Any` cannot be shared payloads. When several tasks update one state, put `Atomic<T>`, `RwLock<T>` or `Mutex<T>` in an `Arc` and share it through explicit handles instead of globals. Do not wait for another task or acquire the same lock again inside a lock callback, or the program can deadlock.

## Send and Sync

`Send` and `Sync` are automatic marker traits in `std::core`: the compiler derives them from struct and enum fields and reference forms. `Arc<T>` explicitly implements `Send` and `Sync`, while read and write guards explicitly reject them. Generic constraints `T: Send` / `T: Sync` check the result on concrete type arguments; `T &const` requires `T: Sync`, while `T &mut`, `T &cell` and `T *mut` do not satisfy `Send` / `Sync`.

`&arc`, `&weak`, `&atom` and `&rwlock` are language-level concurrent holder modifiers equivalent to `Arc<T>`, `Weak<T>`, `Atomic<T>` and `RwLock<T>` respectively; see the [language reference](04-language-reference.md).

## Choices and boundaries

Tasks suit independent work, channels suit explicit message ownership and termination states, and `Arc` with locks suits shared state that needs coordinated access. Each task has its own heap and global data snapshot, so resources owned by the creating context, such as sockets, cannot be passed to `spawnWith` directly; interleaving nonblocking polling for several connections in one thread avoids one slow client blocking the others. Fixed worker threads executing CPU-heavy tasks do not provide additional guarantees beyond ordinary parallel execution.

The current core library does not include explicit event queues, timer sources or a separate monotonic clock module; timed communication uses millisecond arguments directly. For concurrency usage see [Chapter 21 of the book](../book/en/21-concurrency.md) and the [language reference](04-language-reference.md).
