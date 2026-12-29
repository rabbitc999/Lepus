# Appendix B Standard library lookup

<!-- LANGUAGE NAVIGATION -->
**English** · [简体中文](../B-标准库速查.md)
<!-- END LANGUAGE NAVIGATION -->

This release keeps only the core library `std::core` (with iterators merged into it) and compiler-injected `std::algorithms`. Start lookup from the data and intended outcome, then check module names, signatures, failure contracts and resource ownership. Full declarations live in the [library API reference](../../library/README.md).

## B.1 One example

<!-- verify-book -->
```lepus
fn main() {
    let mut sum : int64 = 0;
    for (int64 v in intIter(1, 5))
    {
        sum += v;
    }
    println("sum={}", sum);
}
```

`intIter(1, 5)` yields 1, 2, 3 and 4; the loop accumulates 10. Lazy iterators are now part of `std::core` and need no import; importing a module makes it available but does not execute business operations automatically.

## B.2 Core facilities

The automatically loaded core includes String, List, Map, Set, Pair, Option, Result, Error, MessageError, Any, formatting, assertions and numeric input. Value operations, borrowing and resources retain their type-specific rules. `Iter<T>`, `intIter` and the `map` / `filter` / `collect` adapter chains are also part of core. Concurrency primitives (`spawn` / `spawnWith`, `channel`, `Arc` / `Weak` / `Atomic` / `RwLock` / `Mutex`, `Send` / `Sync`) are part of core as well.

This release does not include arbitrary-precision integers, decimal big numbers or reflection. Concurrency primitives live in `std::core`; separate `std::thread`, `std::concurrency`, `std::clock` and `std::event` modules are not provided. See Chapter 21 and [tasks, channels and shared state](../../en/30-thread-concurrency.md).

## B.3 Kept modules

| Module | Task |
| --- | --- |
| [`std::algorithms`](../../library/std-algorithms.md) | Sorting, searching, folding, mapping, filtering and aggregation |

Iterator adapters (`map` / `filter` / `collect`, etc.) are now part of `std::core` and need no import.

## B.4 Boundaries to check

Resource cleanup and repeated-close behavior belong to each type; do not assume every object has an interchangeable close method. String lengths and slice endpoints use bytes, while code-point operations use explicit UTF-8 methods. Host services and link assets follow the target platform. See the [LLVM build reference](../../en/38-build.md).

## B.5 API and source lookup

Use the [full symbol index](../../library/symbols.md) for signatures and source locations. Module bodies live in [source/std](../../../source/std/) and host services in [source/abi](../../../source/abi/); filenames need not match module names exactly.

## B.6 Verify a combination

Check input types, Result/Option returns, cleanup and platform support. Run a small successful example and a failure path, then validate borrowing and ownership across module boundaries. Concrete trait errors are covered in [Chapter 14](14-error-handling.md).
