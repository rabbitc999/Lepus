# Any, explicit generics and data utilities

<!-- LANGUAGE NAVIGATION -->
**English** · [简体中文](../23-any-generics-data.md)
<!-- END LANGUAGE NAVIGATION -->

[Documentation index](README.md) · [Any, explicit generics and data utilities](23-any-generics-data.md)

Generated runtime assets must match the compiler. Recompile source, regenerate host glue and rebuild caches after changing type contracts.

## Collection storage and traversal order

The public APIs remain `List<T>`, `Set<T>` and `Map<K,V>`, with the same type parameters, literals
and value semantics. List uses ArrayList storage and preserves element positions; copies own
independent values. Intrinsic scalar keys provide intrinsic hashing. Custom keys implementing
`Hash<T>` use HashMap / HashSet storage, resolving collisions through `Equal<bool,T>`.
Custom keys with Equal but no Hash automatically use ArrayMap / ArraySet and linear lookup.
Composite Set elements without Hash also use array storage and retain their existing value or
identity comparison rules.

Map and Set promise neither sorted nor insertion order, including after deletion. `keyAt`, `valAt`,
`at`, for-in and default `toString()` use current storage positions. In an unchanged Map, keyAt and
valAt at the same position describe the same entry. Collect into a List and sort explicitly when
stable presentation is required. Copying, clearing, default field initialization and consuming
iteration retain the key policy. Active element borrows still prevent moving or removing List
elements. See the [collection storage regression](../../example/samples/collection_storage.lep).

## Any and type checks

The public boxed type `Object` is now `Any`, available from the automatically loaded core module. Copying, destruction, trait conversion and borrow checks retain their existing rules. The new name does not permit local addresses to escape through a longer-lived box.

`nameof` and the box's `.name()` method are not application API. Internal dispatch tags are not application identifiers and must not be stored in files, protocols or databases.

| Removed spelling | Current spelling |
| --- | --- |
| `Object value` | `Any value` |
| `value.name() == nameof(int64)` | `isType<int64>(&value)` |
| `value.name() == 0` | `value.isEmpty()` |
| Checked `getValue()` extraction | Prefer `tryGet<T>(&value)`, returning `None` on a mismatch |
| Borrowed extraction | `tryGetReference<T>(&value)` or `tryGetMut<T>(&value)` |

```lepus
fn main() {
    let mut value : Any;
    assert(value.isEmpty());
    value.set((int64)7);
    assert(isType<int64>(&value));
    let mut number : Option<int64> = tryGet<int64>(&value);
    assert(number.unwrap() == 7);
    assert(!tryGet<String>(&value).isValue());
    println("Any: {}", number.unwrap());
}
```

`isType<T>` checks the exact stored type without numeric conversions. `tryGet<T>` copies an owned value. Reference extraction respects the lifetime of both the box and the original object; trait extraction also checks the implementation and receiver mutability. The existing `getValue` and `getReference` methods remain available and report runtime errors on mismatches.

## Any target conversions and heterogeneous containers

An explicit `Any` target automatically boxes supported concrete values. This applies to arguments, returns, explicit generic instantiations such as `identity<Any>(value)`, generic fields, enum payloads, and container element/key/value positions. Existing Any values copy directly without another boxing layer. A user-defined direct `ImplicitConvert<Any>` takes precedence.

```lepus
fn identity<T>(T value) -> T { return value; }
fn main() {
    let mut values : List<Any> = [1, "two", true];
    values.push(1.5);
    let mut value : Any = identity<Any>("generic");
    let mut record : Map<String, Any> = {"count": 3, "name": "Lepus"};
    let mut unique : Set<Any>;
    let mut key : Any = "key";
    unique.add(key);
    unique.add(key);
    assert(unique.len() == 1);
    value.clear();
    assert(value.isEmpty());
}
```

`List<Any>`, `Set<Any>`, and either or both Any positions in `Map<K,V>` are supported. The explicit target determines collection literals. Typed containers do not become dynamically typed, and omitted generic arguments do not default to Any. Return block/if/match branches must still agree on their concrete result type before the whole result is boxed.

`Any.clear()` requires a writable receiver, releases the owned payload, and restores the empty state. The box remains reusable. Boxing preserves exact types and evaluates the source once. Strings and containers retain owned value copies; full-expression and scope cleanup remain deterministic, without GC. Use `isType<T>`, `tryGet<T>`, or the reference extraction helpers.

**Any keys compare by identity.** Copies retain identity, so inserting the same box twice deduplicates and its copy can query a map entry. Independent boxing of equal payloads creates distinct keys. Preserve an `Any key` for heterogeneous-key queries; prefer `Map<String, Any>` for lookup by string contents. Boxing does not extend borrowed lifetimes. Multi-slot structs/enums/arrays retain the existing address-boxing restrictions; local or temporary storage cannot escape, and unsupported void/resource values cannot be boxed.

## Direct trait reference binding

```lepus
trait Readable { fn read() -> int64 ; };
struct Counter {
    int64 value;
}
impl Readable for Counter {
    fn read() -> int64 { return self.value; }
}
fn consume(Readable &const view) -> int64 { return view.read(); }
fn main() {
    let mut counter : Counter;
    counter.value = 7;
    Readable &const view = &counter;
    println("{} {}", view.read(), consume(&counter));
}
```

Trait reference targets accept references to concrete types implementing that trait in initializers, assignments, arguments, and returns. No Any intermediary is needed. Lowering directly creates the existing address-and-type-tag view and reuses trait dispatch. Read-only sources cannot acquire mutable permissions. Copying the view copies its handle, not the underlying object; the original object must outlive every view. Missing implementations and escaping local references remain compile-time errors.

## Explicit generic arguments

Missing type arguments no longer default to Any. Function inference and defaults explicitly written in a template declaration remain supported.

```lepus
struct MyBox<T> { T value; };
struct ExplicitDefault<T = Any> { T value; };
fn main() {
    let mut number : MyBox<int64>;
    number.value = 7;
    let mut dynamic : MyBox<Any>;
    dynamic.value.set("explicit");
    let mut chosen : ExplicitDefault<>;
    chosen.value.set(true);
}
```

For example, replace `Pair<int64>` with `Pair<int64, String>`, or explicitly choose `Pair<int64, Any>` when type erasure is required.

Type arguments resolve in the caller's module; defaults and constraints resolve at the template definition. References, tuples, function types and nested containers preserve their component types' sources. When an allowed user name shadows a core type, standard-library templates retain their standard types: `MyBox<String>` can select a user type, while `MyBox<std::core::String>` selects the standard string. Qualify ambiguous imports. Any remains reserved. See the [generic tutorial](../book/en/18-generics.md) for a complete example.

## Heap boxing with `Box<T>`

`std::core::Box<T>` owns one heap-allocated value. Create it with `Box<T>::newBox(value)`.  A Box is move-only. `get()` returns a copy of a copyable payload. `take()` consumes the box and moves out the payload. Calling `close()` or leaving scope releases the storage and destroys any remaining payload. A default-constructed box is empty. Use `isEmpty()` to check it. Calling `get()` or `take()` on an empty box triggers an assertion.

A recursive enum can store child nodes as `Box<Node>` payloads. Pass the result of `Box<Node>::newBox(...)` directly to a variant constructor and each payload takes ownership of its box. Use `move` to transfer ownership from an existing box variable.

```lepus
let number = Box<int64>::newBox(42);
assert(number.get() == 42);
let mut value : int64 = number.take();
```

## Compatible quadruple formats and historical measurements

Normal compilation generates LLVM code directly from the AST without quadruple files. The following `.quad` (MGQI v1), `.layout` (LEPY v1), and `.data.bin` formats apply to the standalone AST library compatibility export and historical measurements. Quads share a string table and encode counts, positions and references with unsigned LEB128. Layout records retain names, offsets, sizes and strides. Raw `.data.bin` bytes remain unchanged. Duplicate `.data` text and `.data.h` arrays are no longer emitted; rebuilding the same prefix removes old copies.

The runtime exporter detect binary formats automatically and still accept legacy text. Decoders check versions, overflow, truncation, string references and trailing data. This is serialization without encryption.

Measured on Windows / MinGW `-O2`, 2026-10-13, comparing identical content (bytes):

| Sample | Quad text → binary | Layout text → binary | Four old files → three new files | Reduction |
| --- | ---: | ---: | ---: | ---: |
| std_io_extended | 903,013 → 216,295 | 33,548 → 2,038 | 976,988 → 223,797 | 77.1% |
| std_cli | 764,630 → 184,923 | 26,979 → 2,574 | 822,671 → 191,457 | 76.7% |

Old totals include `.quad`, `.layout`, `.data`, `.data.bin`; new totals omit `.data`. The unchanged raw images contain 5,464 and 3,960 bytes respectively. Old `.data.h` arrays are excluded from this comparison.

The `lepus-artifact-tests` CMake target benchmarks in-memory decoding for at least 250 ms per format, including structure allocation and destruction, excluding disk and compiler work. For the two samples, quad decoding averaged 19,213.7 → 2,766.85 µs (6.9×) and 16,294.9 → 2,398.31 µs (6.8×). Layout decoding averaged 300.935 → 3.969 µs and 284.044 → 4.734 µs. These are decoding measurements, not whole-compilation speedups. Optional text quad/layout path arguments allow measurements on other inputs. Tests also verify structural, source-location, assembled-instruction and layout equivalence and reject malformed inputs.

Map `.iter()` and `.intoIter()` yield only `Pair<K, V>`: `first` is the key and `second` is the value. They do not yield tuples or individual keys/values.

`Pair<K, V>::create((key, value))` constructs a Pair from a tuple; `pair.toTuple()` returns `(K, V)`. Both conversions copy owned fields according to value semantics.

`Pair<K, V>::create(key, value)` and `Pair<K, V>::create((key, value))` are equivalent overloads. There is no `from` method.

Type arguments can be inferred from the inputs: both `Pair::create(key, value)` and `Pair::create((key, value))` work directly. Explicit `Pair<K, V>` arguments continue to check both fields against the requested types.
