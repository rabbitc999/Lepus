# Chapter 24 Unsafe code and raw storage

<!-- LANGUAGE NAVIGATION -->
**English** · [简体中文](../24-不安全代码.md)
<!-- END LANGUAGE NAVIGATION -->

Containers and host adapters must distinguish reserved storage from constructed values. Confusing capacity, initialization, address strides and cleanup can mistake byte writes for construction or destroy extracted values twice.

Follow unsafe call contexts, RawStorage slot states, BarePtr arithmetic and byte versus value copying. Every example identifies its premises so the low-level operations can eventually sit behind a safe external interface.

## 24.1 An address is not automatically an object

An address can be represented numerically, but a number alone does not prove a readable object exists there. Correct arithmetic still leaves allocation, range, layout and alignment obligations.

Begin with an unsafe function that only adds integers to demonstrate call context. Address queries such as std::core::address must also be read through their contracts. Nothing here dereferences the result; later examples introduce allocation-backed storage and pointers gradually.

<!-- verify-book -->
```lepus
unsafe fn addOffset(int64 address, int64 bytes) -> int64 {
    return address + bytes;
}

fn main() {
    unsafe {
        println("{}", addOffset(100, 8));
    }
}
```

```text
108
```

AddOffset is declared unsafe, requiring an unsafe calling context. Main supplies that context and passes integers 100 and eight. The body only adds them, so it prints 108.

Nothing dereferences 108 or establishes that address 100 belongs to a valid allocation. The arithmetic demonstrates call permission rather than safe real-address access. Unsafe assigns extra obligations to the author rather than disabling every type, boundary or lifetime rule in the program.


## 24.2 Raw capacity and initialization state

RawStorage<T> allocates capacity without constructing every element. initAt initializes an empty slot, takeAt moves a value out and leaves it uninitialized, and dropAt cleans a live value while retaining capacity. Do not destroy an owned value twice.

<!-- verify-book -->
```lepus
fn main() {
    let mut slots : RawStorage<String> = RawStorage<String>::allocate(4);
    unsafe {
        initAt<String>(slots.pointer(0), "hello");
        let mut result : String = takeAt<String>(slots.pointer(0));
        assert(!slots.isInitialized(0));
        println("{} / {}", result, slots.capacity());
    }
    slots.close();
}
```

```text
hello / 4
```

Allocate(4) reserves capacity for four String slots without constructing four strings. InitAt constructs hello in slot zero. TakeAt transfers that owned value into result and marks the slot uninitialized again, which the assertion verifies.

Taking a value does not reduce capacity, so the output is hello and four. Closing slots releases the allocation without destroying the moved-out string again; result has its own owning lifetime. Repeating takeAt or reading before reinitialization violates the state contract. Track capacity, initialized elements and extracted values separately.


<!-- verify-book -->
```lepus
fn main() {
    let mut slots : RawStorage<int64> = RawStorage<int64>::allocate(3);
    unsafe {
        let mut p : BarePtr<int64> = barePointer<int64>(slots.pointer(0));
        let mut q : BarePtr<int64> = p + 2;
        assert(q.castTo<uint8>() - p.castTo<uint8>() == 16);
        assert((2 + p) - q == 0);
        q = q - 1;
        println("{} / {}", q - p, q.castTo<uint8>() - p.castTo<uint8>());
    }
    slots.close();
}
```

```text
1 / 8
```

P forms a BarePtr<int64> view from an allocation-aware slot pointer. Adding two advances by elements. Converting both pointers to uint8 views before subtracting gives sixteen bytes. The second assertion checks that integer-left addition reaches the same position.

Subtracting one leaves q one element or eight bytes beyond p, producing `1 / 8`. Pointer subtraction checks that both pointers come from the same live allocation. BarePtr keeps the allocation identity. Closing slots invalidates the old pointers even if a later allocation reuses the same address.

### Multilevel bare pointers and null comparisons

`T*` is a read-only bare pointer and `T *mut` is writable. Both levels of `T**` are read-only. Both levels of `T *mut *mut` are writable. Use `null` on one side of `==` or `!=` with a bare pointer on the other side. The comparison is safe. Dereferencing requires an `unsafe` block.

<!-- verify-book -->
```lepus
fn main() {
    let mut empty : int64**;
    assert(empty == null);
    let mut value : int64 = 7;
    unsafe {
        let mut pointer : int64* = cast<int64*>(&value);
        let mut outer : int64** = cast<int64**>(&pointer);
        assert(null != outer);
        println("{}", **outer);
    }
}
```

```text
7
```

An `unsafe` function declaration calls for explicit blocks at the call site and around unsafe operations in the implementation. Finish using a borrowed `RawStorage` slot before removing it, dropping it or closing its storage. `withBorrowAt` limits a dynamic slot borrow to one synchronous callback.


## 24.3 Copy bytes versus copying values

Memory primitives follow their byte-level contracts and cannot generally replace owned-value copying. Copying integer bytes differs from copying String ownership metadata, which can corrupt ownership or cleanup state.

<!-- verify-book -->
```lepus
fn main() {
    let mut source : RawStorage<int64> = RawStorage<int64>::allocate(1);
    let mut target : RawStorage<uint8> = RawStorage<uint8>::allocate(8);
    unsafe {
        let mut from : BarePtr<int64> = barePointer<int64>(source.pointer(0));
        let mut to : BarePtr<uint8> = barePointer<uint8>(target.pointer(0));
        memset<int64>(from, (uint8)42, 8);
        memcpy<uint8,int64>(to, from, 8);
        let mut first : uint8 &mut = dereference<uint8>(to);
        let mut last : uint8 &mut = dereference<uint8>(to + 7);
        println("{} / {}", (int64)*first, (int64)*last);
        assert(!source.isInitialized(0));
    }
    source.close();
    target.close();
}
```

```text
42 / 42
```

Source reserves one int64 slot and target eight uint8 slots. Memset uses 42 as a per-byte fill and eight as a byte count; it does not construct an integer with numeric value 42. Memcpy copies those eight bytes, so reading the first and last uint8 yields 42.

Writing bytes does not establish source's typed initialization state, which the assertion confirms remains false. This distinguishes raw memory writes from constructing T. The example concerns integer/byte views, not owned objects such as String. Both storage allocations still require closing at the end.


## 24.4 Encapsulation and invariants

Validate counts and bounds at the safe entry, maintain initialized regions internally and clean only live elements on exit. rawSize describes its raw-storage query; it does not establish host ABI layout, every alignment requirement or a serialization format. See [unsafe storage and ABI](../../en/41-unsafe-abi.md).

### 25.4.1 Language addresses and C host handles

`std::core::address`, `BarePtr` and raw-storage operations follow the language runtime's address conventions. A logical address supplied to C still needs its runtime context. Widening its integer representation does not make it a directly dereferenceable C pointer.

The public C API uses opaque handles for registries, strings and host records. Pair `lepus_abi_registry_create` with `lepus_abi_registry_destroy`, and `lepus_abi_string` with `lepus_abi_string_release`. A borrowed byte view is read using its returned length without acquiring ownership. The next chapter applies these rules in an actual C host program.

### 25.4.2 Primitive lowering and object semantics

Operations with fixed semantics, such as address calculations, scalar reads, byte copying and filling, can lower to LLVM instructions or intrinsics. Operations that maintain allocations, liveness and owned values use the corresponding runtime service. Lowering this chapter's eight-byte `memset` to an LLVM memory intrinsic still does not establish the initialization state of `RawStorage<String>`.

Choose whether an operation handles bytes or constructs, copies, moves or destroys a value before selecting its trait. Owned values retain their language semantics, and C buffers follow their library's release contract. These responsibilities remain when optimization changes the call sequence.

### Counterexample: an unsafe call from safe code

The function only adds integers, and its calling permission is still checked. The diagnostic excerpt below uses the compiler’s Chinese language setting.

<!-- verify-book-error: check -->
```lepus
unsafe fn offset(int64 base, int64 bytes) -> int64 {
    return base+bytes;
}
fn main() {
    println("{}", offset(100, 8));
}
```

```text
调用 unsafe 函数需要显式 unsafe 上下文：program::offset
```

### Summary

Track allocation range, element layout, slot state and borrows. InitAt constructs, takeAt extracts, dropAt destroys an element and close releases storage. Raw byte operations do not automatically maintain those typed states.

An address alone does not prove valid typed access. Safe entry points should check what they can, internal code must preserve remaining invariants and verification should cover failure and exit paths. The next chapter applies these resource and lifetime rules to C interoperation.

Next: [Chapter 25](25-c-interop.md).
