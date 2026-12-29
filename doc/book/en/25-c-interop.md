# Chapter 25 C ABI and host interoperation

<!-- LANGUAGE NAVIGATION -->
**English** · [简体中文](../25-与C互操作.md)
<!-- END LANGUAGE NAVIGATION -->

C libraries provide databases, system services and mature algorithms. Crossing the boundary requires agreement on widths, layout, pointers, results and resource responsibility. Finding a symbol does not establish that a call is correct.

Build the trait through prototypes, marshalling, resource/error handling and synchronous callbacks. A declaration fragment still needs a real compatible library to run, and deployed applications retain their actual library dependencies.

## 25.1 Declare the actual host prototype

Begin with the library's real C prototype rather than guessing a declaration that compiles. Identify its name, result and parameters, then verify widths, pointer directions and structure layouts. Symbol existence is only the first step.

The `@Native("C", library, symbol)` annotation connects the declaration to a calling convention, library and exported symbol; its three arguments are the convention, library path and native symbol name. Int64 is not a universal substitute for platform pointers or integers, and a declaration cannot repair an incompatible native implementation.

See the [C ABI buffer example](../../examples/abi_buffers/demo.lep), which requires building its native.c library.

Declare the actual C prototype: an int32_t return is different from void even when both use an int32_t pointer argument. This fragment corresponds to void bump(int32_t*), called with &value:

```lepus
@Native("C", "./native.dll", "bump")
fn bump(int32 &mut value) ;
```

`@Native("C", "./native.dll", "bump")` associates the following prototype with C symbol bump in the specified dynamic library. Its three strings identify the calling convention, library path and symbol. The trailing semicolon declares a prototype without a Lepus body. The actual native implementation must match the signature and platform ABI.

Mut& expresses possible writes to the supplied integer source, while void supplies no ordinary result. This fragment requires a real native.dll, compatible exports and calling code before it can run. Renaming a library suffix does not complete a port, and Lepus logical addresses cannot simply be passed as C pointers.


Library paths are relative to the source declaring the function, and local names may differ from exported symbol names. The linked project includes complete struct, array and optional-reference examples.

A host can associate a registered C entry with a language trait method. This example uses the compiler's built-in counter entries; see the [complete C API example](../../../example/samples/c_api_host.lep) and its [C implementation](../../../source/abi/abi_demo.c).

<!-- verify-book -->
```lepus
type HostHandle<T> = uint64;
impl uint64 : ExplicitConvert<HostHandle<int32>> = demo_counter_from_uint;
impl HostHandle<int32> : ExplicitConvert<uint64> = demo_counter_to_uint;

trait HostValue {
    fn hostValue() -> int64 ;
};
impl HostHandle<int32> : HostValue = demo_counter_to_uint;

fn main() {
    let mut counter : HostHandle<int32> = cast<HostHandle<int32>>((uint64)42);
    println("{}", counter.hostValue());
}
```

```text
42
```

The first line declares a nominal generic handle backed by `uint64`. The next two `impl` declarations select explicit conversion entries between the integer and handle. `cast` uses these conversions; the language handle is not a C pointer.

`HostValue` declares a method returning `int64`. The following `impl` associates that method with `demo_counter_to_uint` in the C function table. `main` converts 42 to the concrete handle, calls the trait method and prints 42. A table name selects a registered entry; it cannot stand in for an arbitrary machine function address.

## 25.2 References, arrays and marshalling

A single-object reference and an array parameter are different declarations. Host arrays require a length and valid buffer; returned arrays need the supported length annotation. A language array object is not itself a machine buffer address. Establish who allocates, copies, mutates and frees variable-sized data.

## 25.3 Resources and failure boundaries

Check status codes and close handles on every return path. Copy borrowed host buffers when the library reuses them under its contract. External binaries can violate prototypes or write out of bounds; static language checks cannot establish all of their behavior.

## 25.4 Function values and synchronous callbacks

Use the supported host context and function-value protocol for synchronous callbacks. Validate arguments, returns, captures, reentry and failure propagation. A captured function value is not a machine function pointer. Deployment also needs the external libraries and their licenses.

### 26.4.1 Providing host capabilities through a C function table

The earlier `@Native` declarations call existing C prototypes from Lepus. A host can also register functions for the runtime to call by name. The public header is `source/abi/lepus_abi.h`. See the complete [C11 host program](../../../example/host-c-api/main.c) and its [build instructions](../../../example/host-c-api/README.md).

Begin with its addition entry:

```c
/**
 * @brief 把两个已经检查的整数槽相加。
 * @param frame 本次同步调用帧。
 */
static void LEPUS_ABI_CALL add(LepusAbiFrame *frame)
{
    int64_t left = 0, right = 0;
    if (!lepus_abi_argument_integer(frame, 0, &left)) return;
    if (!lepus_abi_argument_integer(frame, 1, &right)) return;
    lepus_abi_return_integer(frame, left + right);
}
```

`LepusAbiFrame` describes this call, with arguments stored in typed 64-bit slots. `lepus_abi_argument_integer` checks the index and slot kind. Return immediately when it fails so that the computation does not continue with an invalid argument. The last line writes an integer result. The example passes 20 and 22 and receives 42.

Registration also requires a target descriptor and argument count. This fragment uses the previously declared `add`:

```c
LepusAbiInfo abi = lepus_abi_local_info(0);
const LepusAbiRecord records[] = { { "host::add", add, 2 } };
const LepusAbiModuleDescriptor module = {
    sizeof(module), &abi, records, 1
};
```

The first line obtains version, target, calling convention and layout from the current C compiler rather than copying numbers from another target. The record associates a name and entry with two arguments. The module descriptor passes the entire table to `lepus_abi_registry_register`; inspect its returned status before continuing.

The complete program creates a registry with `lepus_abi_registry_create`, then registers, seals and calls it, and finally releases it with `lepus_abi_registry_destroy`. Registration copies names, while entry code must remain alive. A name collision or allocation failure rolls back all new entries from that module. A sealed table supports lookup and calls but no further mutations.

Errors use the caller's bounded `LepusAbiError` buffer together with a separate status code. A C entry reports failure with `lepus_abi_fail`; partial output is not returned as a successful result. Host implementations must not throw C++ exceptions across the public C boundary.

### 26.4.2 Byte views, owned values and callback contexts

Addition does not access the language heap, so its example can use a null `frame.runtime`. Strings, logical memory, host records and language function values need a context supplied by the runtime. Obtain opaque handles through their corresponding traits instead of fabricating a context in C.

`lepus_abi_bytes` returns a byte view and length without guaranteeing a terminating zero. Stop using the view after the synchronous borrow. Allocation, growth, release or reentry into language code invalidates the previous pointer. Keep a copy in your own valid storage when stable text is needed, and process its actual length.

`lepus_abi_string` copies input bytes into a language string; pair the resulting owned handle with `lepus_abi_string_release`. Temporary logical buffers use `lepus_abi_temporary` and `lepus_abi_temporary_release`. Generated aggregate adapters use `lepus_abi_tracked_temporary` to join the runtime cleanup queue; early release removes its registration before the address can be reused. These handles and pointers returned by `malloc` have different owners; use the release operation belonging to the creator.

To invoke a captured Lepus function value, use `lepus_abi_invoke`, provide slot kinds and check the result kind. The runtime maintains the environment, handles synchronous reentry and propagates failure. Machine callbacks in `@Native` prototypes use synchronous adapter trampolines. A runtime function handle itself cannot be cast to a machine function pointer.

Follow the [actual C host](../../../tests/fixtures/c_api_library_host.c) and [C callback library](../../../tests/fixtures/c_api_owned_callback.c) for a full round trip. A C function table calls an exported Lepus function, which captures an offset in a closure. The C library invokes its synchronous trampoline and returns owned text. The language adapter releases that C buffer under its contract before propagating the result or failure. The normal result is 42, and the buffer is released once.

### Check a boundary function independently

Run the fixed-width scalar function before connecting it to a host interface.

<!-- verify-book -->
```lepus
fn next_code(int32 value) -> int32 {
    return value+(int32)1;
}
fn main() {
    println("{}", next_code((int32)41));
}
```

```text
42
```

### Summary

Review agreement of prototypes, data transfer, ownership and failure reporting. Distinguish input from output pointers, object references from contiguous arrays, and borrowed buffers from owned copies.

Environment-bearing functions require supported callback protocols. Pointer casts cannot remove environment or failure-propagation obligations. Contain low-level complexity behind small, checkable traits for business code.

Next: [Chapter 26](26-aot-export.md).
