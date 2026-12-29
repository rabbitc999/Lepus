# Return expressions, named closures and field derivation

<!-- LANGUAGE NAVIGATION -->
**English** · [简体中文](../29-declaration-sugars.md)
<!-- END LANGUAGE NAVIGATION -->

[Documentation index](README.md) · [中文](29-declaration-sugars.md)

The authoritative productions are in [`source/lepus.gram`](../../source/lepus.gram). HareParse generates the parser; Lepus semantic functions construct and lower the AST. IR here means quadruples.

## Returning a control expression

```lepus
fn make() -> String {
    return {
        let mut local : String = "owned";
        yield local;
    };
}
fn choose(bool yes) -> int32 { return if (yes) { 1 } else { 2 }; }
fn count() -> int64 { return loop { yield 3; }; }
```

Blocks, loops, if expressions and match expressions reuse value exits. Every normally completing path must produce a value, and branch result types must match exactly. Branches do not unify through numeric widening or user conversions. Integer literals still receive the enclosing function's return type as context.

```text
stmt := RETURN expr SEMI { M_ReturnValue(expr) }

Return(ControlExpr E)
  => Block(Declare hidden : FunctionResult = E, Return(hidden))
```

The AST owns a dedicated hidden result declaration, marked together with its control expression by `returnExpression`. `LowerLocalDecl` supplies the function's return type; `LoopValueType` checks precise branch types. `LowerLoop` creates the expression's join slot. Evaluation happens once, before scope cleanup and ordinary function return.

Nested `return` and named loop exits (`break label;`) are rejected within the returned control expression. Replace early-returning `?` propagation with explicit matching and `yield value;`. Plain `break;` still exits only the nearest loop and produces no expression result. Validation stops at a nested `fn` or named function boundary, so independent callbacks retain their own return statements.


Generic functions follow the same path: `fn take<T>(T value) -> T { return { let mut local : T = value; yield local; }; }`. Loop, if and match can also return T. Monomorphization substitutes the concrete type before result-slot creation, branch checking and move/copy lowering. Generics do not bypass identical branch types, borrowing or cleanup checks. The regression covers integers, String and a struct owning String.

## Ownership and compile-time state

The implementation retains value copying for ordinary assignment and introduces no GC. Move selection uses the actual receiver of `yield`, rather than the nearest brace. Internal helpers retain names such as `PrepareBreakValue` and `lowerBreak`.

| Information | Implementation | Purpose |
| --- | --- | --- |
| Storage identity and projections | `MVar.emitted`, `Place.root/path` | Distinguish shadowed names, fields, indices and aliases |
| Declaration scope | `g_scope`, `MBlockContext.valueScopeDepth` | Classify internal owners and external sources |
| Owners and cleanup obligations | `g_ownedScopes` | Preserve Drop, Closeable, field and deferred cleanup order |
| Borrow source sets | Bind/Allocate flow nodes and `Fact` | Reject escaping references in results and closures |
| Invalid storage | `FlowState.invalid`: Moved/Freed/Dropped | Detect reads, writes and alias access after consumption |
| Branch and loop joins | `checkFlow` fixed-point analysis | Reject accesses invalid on any incoming path |

`PrepareBreakValue` handles tuple elements independently. Direct owned variables declared inside the receiving expression are consumed; outside variables are copied, and fresh temporaries are taken over. A compiler-only exit marker also permits consuming an internal immutable owner at the end of its lifetime. Source-level `move` still requires `T &mut`. References do not own their targets and cannot consume external storage. Returned references remain subject to source-lifetime checks.

```text
lowerBreak(value, receiver):
    for each tuple element or value:
        if direct owner is declared inside receiver:
            evaluate once; transfer into receiver.joinSlot
            mark source Moved; clear source without Drop
        else:
            copy into receiver.joinSlot
        verify borrowed sources outlive receiver
    clean scopes above receiver in reverse order
    jump receiver.exit

lowerReturnControl(E):
    hidden = evaluate E once through its joinSlot
    transfer hidden into the ordinary return slot
    clean remaining scopes while retaining the returned owner
    return the ordinary slot
```

Transfer/copy are compiler pseudocode, not new runtime opcodes. Existing `LowerLanguageMove` performs live-memory checks, storage reads, source clearing and aggregate move marking. Existing string, object and aggregate paths perform copies. Cleanup remains on its control-flow edges and is protected by move state; consuming on one branch must not globally erase another branch's cleanup. Deferred callbacks cannot access an already consumed source through a dangling alias.

See [`M_ReturnValue`](../../source/semantics/return_expression_ast.cpp), [`PrepareBreakValue` and `LowerLanguageMove`](../../source/semantics/boxing.cpp), [`LowerLoop`](../../source/semantics/lowering.cpp), and [borrow dataflow](../../source/lepus_borrow_flow.hpp).

Runtime arrays follow the same rule. An internal array in `return { let mut values : String[] = new[2]; ... yield values; };` transfers its length-bearing allocation; the source handle is cleared and source element cleanup is skipped. An external runtime array receives a new allocation and per-element deep copies of strings, objects and aggregates. Hidden result bindings accept length-bearing block, if, match and loop expressions as well as allocations and calls. This compiler-only consumption does not enable source-level `move array`; fixed arrays retain their existing storage/return constraints, and opaque host types are not assumed to own resources.

## Statement-level named functions

```lepus
fn main() {
    let mut value : int64 = 2;
    fn read(int64 amount) -> int64 { return value + amount; }
    fn change(int64 amount) mut -> int64 { value += amount; return value; }
    fn snapshot() copy -> int64 { return value; }
    fn owned() move -> int64 { return value; }
    fn later(int64 amount) -> int64 ;
    later = fn (int64 amount) -> int64 { return amount * 2; };
}
```

Local definitions appear only in `decl_stmt`, never in expression productions. Consequently, `a + fn f() -> int64 { ... }` is a syntax error.

```text
decl_stmt := type name '(' param_list ')' block
           | type name '(' param_list ')' MUT block
           | type name '(' param_list ')' COPY block
           | type name '(' param_list ')' MOVE block
           | type name '(' param_list ')' ';'

NamedFunction(T, name, params, body, capture)
  => Declare name : FnType(T, params) = Lambda(T, params, body, capture)
```

The explicit return type anchors checking. Default capture is &const; `mut` borrows writable state, `copy` creates private state, and `move` transfers ownership. The newly constructed closure is taken over by its binding. Subsequent ordinary function-value assignments retain copy semantics. A local bodyless declaration is a function-value variable for later assignment; a top-level bodyless declaration retains its existing host-function meaning.

Named closures reuse `fn` ownership and lifetime analysis. Returning or storing a closure that still borrows a local does not extend that local's lifetime and must fail compilation. The AST entry point is [`M_NamedFunction`](../../source/semantics/named_function_ast.cpp); there is no separate closure runtime.

## fn prefix and trailing return types

```lepus
fn add(int64 left, int64 right) -> int64 { return left + right; }
fn main() { println("{}", add(3, 4)); }
```

A declaration may omit the result type as `fn name(params)` — the result is then `void` — or place it after the parameter list with `->`. Generics, functions returning closures and statement-level named functions accept the same shape:

| New form | Existing equivalent |
| --- | --- |
| `fn main() { }` | `fn main() { }` |
| `fn calc(int64 x) -> int64 { }` | `fn calc(int64 x) -> int64 { }` |
| `fn calc<T>(T x) -> T { }` | `fn calc<T>(T x) -> T { }` |
| `fn make<T>(T x) -> (T fn(T v)) { }` | `fn make<T>(T x) -> (T fn(T v)) { }` |
| `fn make<T>(T x) -> fn(T v) -> T { }` | same as the row above; the trailing form without parentheses |
| `fn make<T>(T x) -> (fn(T v) -> T) { }` | same as the two rows above; the parenthesised trailing form reads as one unit |

```text
fn name<type params>(params) -> result  =>  result name<type params>(params)
fn name<type params>(params)            =>  void name<type params>(params)
```

The shape lives directly in the authoritative grammar [`lepus.gram`](../../source/lepus.gram); there is no separate text pass. `fn_result` supplies the result type (omitting `->` yields `void`) and `fn_named` describes a named function — the top level refers to it as a function, statement position lowers it to a named closure. Four constraints:

1. A trailing function type is only written in result position, with or without parentheses: `-> fn(T v) -> T` and `-> (fn(T v) -> T)` are equivalent; `fn` immediately followed by `(` is always the lambda `fn (params) { body }`. The two share one prefix, one-token lookahead cannot tell them apart, and the grammar yields to the pre-existing lambda. Declarations and variable types keep writing `int64 fn(int64, int64)` or `(T fn(T v))`.
2. The trailing form erases parameter names automatically, so `fn(T v) -> T` and `fn(T) -> T` share one type identity; default values are still rejected. The leading form stays strict: parameters of a function type carry no names, and `int64 fn(int64 v)` reports that function-type parameters are types only.
3. The arrow return type of a lambda is still the form removed in 0.12.0, so `fn (int64 x) -> int64 { ... }` is rejected. Omit the arrow when the result is inferred, or write `fn (int64 x) -> int64 { ... }`.
4. A named function in statement position is a named closure: `fn read(int64 v) -> int64 { ... }` inside a function body is equivalent to `fn read(int64 v) -> int64 { ... }` and borrows enclosing variables read-only by default. A keyword right after `fn` (`const` / `mut` / `copy` / `move`) is always a capture mode, so a function name accepts identifiers only.

The entry points are [`fn_named` / `fn_result`](../../source/lepus.gram) and [`M_NamedFunctionOf`](../../source/semantics/named_function_ast.cpp).

## Traits generated by member macros

The member macro adds its trait to the host type and supplies the method. The ordinary trait checker validates the generated signature.

```lepus
trait Count { fn count() -> int64 ; }
$macro Count<T>(method:ident) -> member {
$implement Count;
fn method() -> int64 {
    let mut result : int64 = 0;
    $for (field in $fields<T>()) {
    result += 1;
    }
    return result;
}
}
struct Record { int64 number; String text; $Count<Record>(count); }
fn main() { let mut value : Record; let mut counted : Count = value; println("fields={}", counted.count()); }
```

```text
fields=2
```

## Closeable and operator derivation switches

Two conventions live in compile-time annotations: a struct that implements `Closeable` is
automatically `@MoveOnly`, and `@OperatorDerive(trait)` before a declaration removes that
trait's automatic derivation.

```lepus
struct Handle { int64 id; }
impl Closeable for Handle {
    fn close() { println("close {}", self.id); }
}

@OperatorDerive(Add)
struct Chain {
    int64 v;
}
impl Add<int64, int64> for Chain {
    fn leftAdd(int64 other) -> int64 { return self.v + other; }
}
```

```text
switch_directive := "CT_OPERATOR_DERIVE" "(" trait ")"
                 | "CT_OPERATOR_RIGHT" "(" trait ")"
top_decl := switch_directives struct_decl type_decl_end
```

`@OperatorDerive(trait)` fills `noReplace`, `@OperatorRight(trait)` fills `noRight`. The semantic
layer checks that the trait exists, is binary, and really has derivation to cancel
(swap / duality / negation for the first, a right-hand form for the second); a typo, a
duplicate or a trait without derivation is an error. `FindOperator` consults them:

```text
FindOperator(op, left, right):
    direct match               -> use it (annotations never affect direct calls)
    right-direction (RightXxx) -> unchanged
    symmetry swap              -> only if the receiver has no @OperatorDerive(trait)
    duality / negation         -> only if the via trait has no @OperatorDerive(trait)
```

`@OperatorRight(Xxx)` therefore closes only the right-hand direction, while `@OperatorDerive(Add)` closes all
derivation for that trait; both are compile-time annotations placed before the declaration. Generic templates keep their annotations during
`collectGenericDerives` and paste them back in front of every instantiation.

## Lifetime contract directives

Lifetime contracts can be written in a row before a function declaration. `@Borrow(out, in)` means
`out` borrows from `in`; the list form `@Borrow(out, [in1, in2, in3])` means it borrows from each
of them. 保留名 `ret` denotes the return value, so `@Borrow(ret, [a, b])` has the same shape as Rust's
`fn f<'a, 'b>(a: &'a T, b: &'b T) -> &'a T`. `@StaticSource(a)` treats a's origin as `'static`. Grammar:

```text
lifetime_target := identifier | reserved name "ret"
lifetime_names := identifier { "," identifier }
ct_annotation := "CT_BORROW" "(" lifetime_target "," lifetime_name ")"
              | "CT_BORROW" "(" lifetime_target "," "[" lifetime_names "]" ")"
              | "CT_STATIC_SOURCE" "(" lifetime_name ")"
top_decl := ct_annotations func_def
          | ct_annotations "inline" func_def
          | ct_annotations "export" func_def
```

Directives are registered together with the function declaration, before the body is analyzed —
return checks happen inside the body, and call-site propagation has to consult this table from
inside other bodies. Semantics verify four things: the name exists (it is a parameter or local of
this function), 保留名 `ret` sources can only be parameters, `@StaticSource` cannot target a local, and a call
site passing to a `@StaticSource` parameter must use an argument with source depth 0. Two obligations
remain: a function that declares `@Borrow(ret, [...])` must return only borrow roots inside the
declared sources, and `out` of `@Borrow(out, [...])` may only store references from them.

Without a contract, a call site conservatively takes the maximum over all reference argument
origins, so the result of `first(&x, &local)` counts as borrowing `&local` too. With
`@Borrow(ret, [a])`, only `a` propagates, and `outer` can return it.

- Sample: [lifetime contracts](../../example/samples/lifetime_contract.lep); error samples [`lifetime_return_source.lep`](../../example/samples-error/lifetime_return_source.lep), [`lifetime_unknown_name.lep`](../../example/samples-error/lifetime_unknown_name.lep), [`lifetime_static_argument.lep`](../../example/samples-error/lifetime_static_argument.lep), [`lifetime_store_source.lep`](../../example/samples-error/lifetime_store_source.lep), [`lifetime_static_local.lep`](../../example/samples-error/lifetime_static_local.lep).
- See [resource lifetimes and borrow control flow](22-resource-lifetime.md).


## Regressions

See [return ownership](../../example/samples/return_expression.lep), [named closures](../../example/samples/named_function.lep), struct and enum derivation, and the [semantic/lifetime gate](../../tests/lepus_declaration_sugars.py).
