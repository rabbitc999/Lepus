# 07 Standard library overview

<!-- LANGUAGE NAVIGATION -->
**English** · [简体中文](../07-stdlib-overview.md)
<!-- END LANGUAGE NAVIGATION -->

This release keeps only the core library `std::core`, with iterators merged into it; compiler-injected `std::algorithms` is used by documentation convention. See the [library API reference](../library/README.md) and [function index](../library/symbols.md) for declarations, parameters, defaults, return values, error boundaries and complete programs.

`std::core` is auto-loaded and needs no import; an explicit `import std::core;` is also valid. Compiler-injected `std::algorithms` needs no source import either. No other standard-library module ships with this release.

Standard-library failures use `Result<T, Error>` with an owned trait payload that retains the concrete error. Text errors use `MessageError::from(text)` before boxing as `Error`. Custom `Result<T, E>` values may retain a concrete `E`; when `E` implements `Error`, `?` can propagate into a function returning `Result<U, Error>`.

```lepus
fn main() {
    let values = intIter(1, 5).map((int64 x) => x * 2).collect();
    println("{}", values.len());
}
```

---

## 1. Core module `std::core` (auto-loaded)

Use `String` and `List<T>` directly, or spell them `std::core::String` and `std::core::List<T>`. An explicit `import std::core;` is also valid.

| Capability | Examples |
| --- | --- |
| Output and formatting | `println(fmt, …)`, `format(fmt, …)` |
| Assertions | `assert(cond)` |
| Length | `len(x)` (strings / containers) |
| Strings | `std::core::String`; byte-oriented indexes and slices |
| Containers | `List<T>`, `Map<K,V>`, `Set<T>` |
| Type-erased box | `std::core::Any` (for runtime polymorphism) |
| Resource handles | `File` and `Process` come from host glue |
| Lazy iterators | `Iter<T>`, `intIter`, `map` / `filter` / `collect` chains, `IterNext<T>` |
| Concurrency and tasks | `spawn` / `spawnWith`, `channel`, `Arc` / `Weak` / `Atomic` / `RwLock` / `Mutex`, `Send` / `Sync` |

This release does not include arbitrary-precision integers, decimal big numbers or reflection. Concurrency primitives live in `std::core`; separate `std::thread`, `std::concurrency`, `std::clock` and `std::event` modules are not provided. See [tasks, channels and shared state](30-thread-concurrency.md).

---

## 2. Kept modules

| Module | Contents |
| --- | --- |
| `std::core` | auto-loaded strings, containers, formatting, assertions, core resource handles and lazy iterators |
| `std::algorithms` | compiler-injected `foldValue`, `sortValue`, `zipValue` and other generic algorithms |

Iterator adapters (`map` / `filter` / `collect`, etc.) are now part of `std::core` and need no import. An `Iter` dot call is rewritten by the compiler into a free function of the same name: `cursor.map(mapper)` is equivalent to `map(cursor, mapper)`.

---

## 3. Usage conventions

**Follow each resource type's lifetime protocol.** Files and process handles support their documented explicit close or scope cleanup.

**There are no standard-library modules beyond core `std::core` and injected `std::algorithms`.**

Module availability follows the target host bindings, system libraries and build configuration. Embedded Linux uses ordinary Linux hosts without a separate module-blocking deployment mode. See [deployment](06-deployment.md).

---

## 4. Where to find complete APIs

- [`source/std/`](../../source/std) — kept module sources, `source/std/<name>.lep`
- [`source/abi/`](../../source/abi) — host C ABI services and necessary C++ adapters; `aot_modules.inc` organizes demand-driven native bindings
- [`example/samples/`](../../example/samples/) — runnable samples organised by feature
- [`doc/library/`](../library/README.md) — one API reference page per module

---

## 5. Next

| You want | Where |
| --- | --- |
| Call your own C/C++ from Lepus | [Host integration and C ABI](08-host-integration.md) |
| Capabilities beyond the standard library | [Language reference](04-language-reference.md) |
| Runnable samples for a feature | [`example/samples/`](../../example/samples/) |
