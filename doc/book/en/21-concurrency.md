# Chapter 21 Concurrency and Threads

<!-- LANGUAGE NAVIGATION -->
**English** · [简体中文](../21-并发与线程.md)
<!-- END LANGUAGE NAVIGATION -->

Sequential tools finish one job before starting the next. When two jobs are independent, tasks can run in parallel; when work mostly waits for network input, one thread can interleave several connections. These approaches manage resources differently, so this chapter starts with how a task begins, communicates and finishes.

Concurrency primitives live in the auto-loaded `std::core` module, with no extra imports: tasks are created with `spawn` / `spawnWith`, channels with `channel`, and shared state is managed by `Arc`, `Weak`, `Atomic`, `RwLock` and `Mutex`. The `Send` / `Sync` marker traits decide whether values can cross tasks or be shared.

## 21.1 Create and Join a Task

<!-- verify-book -->
```lepus
fn worker() -> int64 {
    println("worker");
    return 7;
}

fn main() {
    let mut task = spawn(worker);
    let value = task.join();
    println("done {}", value);
}
```

```text
worker
done 7
```

`spawn(worker)` accepts a parameterless static function `T fn()` and returns a `Task<T>` handle. A task must return a value; `void` is not allowed. That return value is the result obtained when the task finishes. The task may start before or after `spawn` returns, so do not infer scheduling order from source position. `join` waits for the task and retrieves its result, so `done 7` always appears after `worker`.

The task handle is `@MoveOnly`; copying it does not clone the underlying task. A handle cannot be joined twice after completion. Without `join`, main simply does not actively wait for the task, and the order of the two lines is no longer guaranteed.

## 21.2 Supply Initial Data

<!-- verify-book -->
```lepus
fn report(int64 score) -> int64 {
    println("score:{}", score);
    return score;
}

fn main() {
    let mut score : int64 = 70;
    let mut task = spawnWith<int64, int64>(score, report);
    score = 90;
    let seen = task.join();
    println("main:{} {}", score, seen);
}
```

```text
score:70
main:90 70
```

The parameter of `report` belongs to the task. `spawnWith<T, A>(argument, work)` copies an initial value that satisfies the cross-thread transfer rules at creation time. Changing the caller's local `score` to 90 afterwards does not change the 70 received by the task.

Cross-thread values include scalars, strings, containers and recursively copyable ordinary value structs. References, arrays, owning resources and `Any` cannot cross threads, and capturing closures cannot be task entries. A copyable struct can carry a configuration with several values. `join` establishes the final output order.

## 21.3 Communicate Through Channels

`channel<T>(capacity)` creates a bounded multi-producer multi-consumer channel and returns `(Sender<T>, Receiver<T>)`. Capacity must be between 1 and 1048576, and a run keeps at most 1024 active channels. `Sender<T>` is copyable, and all copies refer to the same queue; `Receiver<T>` is `@MoveOnly`, so the receiving end has a single owner.

Senders call `send`, `trySend` or `sendFor`: success returns `READY`, while a full queue, closed channel or timeout returns the corresponding status code. Receivers call `receive`, `tryReceive` or `receiveFor`, obtaining a `Receive<T>` with `status` and `value`; read `value` only when `isReady()` is true. `close()` closes the sending side, and the receiver drains queued messages before receiving `CLOSED`.

<!-- verify-book -->
```lepus
fn producer(Sender<int64> out) -> int64 {
    assert(out.send(10) == READY);
    assert(out.send(20) == READY);
    out.close();
    return 1;
}

fn main() {
    let (sender, receiver) = channel<int64>(2);
    let mut task = spawnWith<int64, Sender<int64>>(sender, producer);
    let a = receiver.receive();
    let b = receiver.receive();
    assert(a.isReady() && b.isReady() && a.value + b.value == 30);
    assert(receiver.receive().status == CLOSED);
    println("sum={} done={}", a.value + b.value, task.join());
}
```

```text
sum=30 done=1
```

`producer` receives only the copyable sending end, enqueues two messages and closes it. Main keeps the receiving end and reads 10 and 20 in FIFO order. Receiving again after close yields `CLOSED`, and the final `join` confirms task completion. An empty string is not the same as a closed channel; a typed channel uses `CLOSED` to express termination explicitly.

### Claim shared state with compare-and-exchange

`Atomic<T>` is an atomic slot supporting `load`, `store`, `swap`, `fetchAdd` and `compareExchange`. To share it across tasks, place it in `Arc<T>`: copying `Arc<Atomic<int64>>` only increments the reference count, and all copies access the same slot. `compareExchange(expected, desired)` performs the comparison and write as one atomic operation: when the current value equals `expected`, it writes `desired` and returns `true`; otherwise it returns `false`. With a separate `load()` followed by `store()`, another task could claim the same work between the two calls.

The example uses 0 for unclaimed, and 1 and 2 for the two tasks. Main collects both exchange results through a channel and joins the tasks. Scheduling decides the winner, so the program checks the number of successes and the allowed final slot values.

<!-- verify-book -->
```lepus
struct Claim {
    Arc<Atomic<int64>> state;
    Sender<bool> outcomes;
    int64 id;
}

fn claim(Claim job) -> int64 {
    let slot = job.state.get();
    let won : bool = slot.compareExchange(0, job.id);
    assert(job.outcomes.send(won) == READY);
    return job.id;
}

fn main() {
    let state = Arc<Atomic<int64>>::create(Atomic<int64>::create(0));
    let (sender, receiver) = channel<bool>(2);
    let mut job : Claim;
    job.state = state;
    job.outcomes = sender;
    job.id = 1;
    let mut first = spawnWith<int64, Claim>(job, claim);
    job.id = 2;
    let mut second = spawnWith<int64, Claim>(job, claim);

    let a = receiver.receive();
    let b = receiver.receive();
    assert(a.isReady() && b.isReady() && a.value != b.value);
    let x = first.join();
    let y = second.join();
    let slot = state.get();
    let valid = slot.load() == 1 || slot.load() == 2;
    assert(valid);
    println("claimed={} state_ok={}", x + y, valid);
}
```

```text
claimed=3 state_ok=1
```

A single comparison protects only this integer slot. Other fields updated after a successful claim need their own synchronization protocol. On failure, exit, reload or retry according to the protocol. If a slot can change from 0 to another value and back to 0, compare-and-exchange sees only the current value and cannot detect intervening changes.

## 21.4 Timeout, Close and Cancellation

Receive status codes are defined in `std::core`: `READY` is 0, `TIMEOUT` is 1, `CLOSED` is 2, `CANCELLED` is 3, `FULL` is 4, `FAILED` is 5 and `INVALID` is 6. Timed communication takes a nonnegative millisecond count; -1 waits indefinitely. A timeout does not damage the channel and simply returns `TIMEOUT`; `tryReceive` and `trySend` are zero-time attempts.

<!-- verify-book -->
```lepus
fn main() {
    let (sender, receiver) = channel<int64>(1);
    assert(receiver.tryReceive().status == TIMEOUT);
    assert(sender.send(10) == READY);
    assert(sender.trySend(20) == FULL);
    let value = receiver.receiveFor(50);
    assert(value.isReady() && value.value == 10);
    sender.close();
    assert(receiver.receive().status == CLOSED);
    println("value={} statuses={} {}", value.value, TIMEOUT, CLOSED);
}
```

```text
value=10 statuses=1 2
```

`Task.cancel()` issues a cooperative cancellation request. A task responds through `stopRequested()` or a cancellable `sleepFor` wait. It is not forcibly killed in the middle of an assignment, which could leave resources half-updated or break the language's cleanup rules. `sleepFor(millis)` takes nonnegative milliseconds and returns `READY`; negative values are rejected. `Task.isFinished()` queries whether the task has finished, while `join` still reclaims the task and retrieves its result.

<!-- verify-book -->
```lepus
fn waitForStop() -> int64 {
    while (!stopRequested()) { }
    return -1;
}

fn main() {
    let mut task = spawn(waitForStop);
    sleepFor(10);
    task.cancel();
    let result = task.join();
    println("stopped={} finished={}", result, task.isFinished());
}
```

```text
stopped=-1 finished=1
```

To inspect a task failure as data, return an explicit status value or result struct from the task; do not infer success merely from the absence of an error message. Cancellation must be observed and returned by the task itself, and a timeout does not mean the task failed.

## 21.5 Choose Tasks, Channels or Shared State

The HTTP file server's sockets belong to their creating context and cannot be passed to `spawnWith` directly. Chapter 27 manages several nonblocking connections in one thread: when no data is ready this round, it advances the next connection, and when data arrives it makes a small step.

This concurrency avoids one slow client blocking other connections, but it does not automatically parallelize CPU-heavy computation across cores. Choose tasks, channels or shared state based on data ownership and where work waits:

- When tasks only pass messages, prefer `channel` for explicit ownership and termination states.
- When several tasks read and write the same data, use `Arc<Atomic<T>>`, `Arc<RwLock<T>>` or `Mutex<T>`.
- `RwLock<T>` read guards allow read access and write guards allow write access; both guards are `!Send` and `!Sync` and cannot cross tasks.
- Task entries must be non-capturing static functions; pass an explicit `Arc` handle for shared mutable state instead of relying on globals.

A cross-thread read-write lock can be accessed by copying the inner lock handle. In the example below, a task adds 5 to the shared value, and main waits and reads the result:

<!-- verify-book -->
```lepus
fn addFive(int64 &mut value) -> int64 {
    value = value + 5;
    return value;
}

fn update(Arc<RwLock<int64>> shared) -> int64 {
    let lock = shared.get();
    return lock.withWrite(addFive);
}

fn main() {
    let mut shared = Arc<RwLock<int64>>::create(RwLock<int64>::create(1));
    let mut task = spawnWith<int64, Arc<RwLock<int64>>>(shared, update);
    let updated = task.join();
    println("updated={}", updated);
}
```

```text
updated=6
```

`withWrite` runs a closure under the write lock and writes the result back; `withRead` provides read-only access; `Mutex<T>::withLock` provides exclusive access. Closures may access the protected value, but do not wait for another task or acquire the same lock again inside the callback, or the program can deadlock.
