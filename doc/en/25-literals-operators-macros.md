# Context-typed literals, operator inference and macros

<!-- LANGUAGE NAVIGATION -->
**English** · [简体中文](../25-literals-operators-macros.md)
<!-- END LANGUAGE NAVIGATION -->

[文档目录](README.md) · [Context-typed literals, operator inference and macros](25-literals-operators-macros.md)

This guide describes context-typed integer literals, operator inference, and hygienic macro parameters, declarations and derivation. The operator sections cover commutativity, comparison duality, right-hand switches and result types; the macro sections explain each form at its actual expansion stage.


## Integer literals take their type from context

Literals are no longer always `int64`. The target type of an assignment, initialisation, argument, or `return` flows into the expression, and binary arithmetic and bitwise operators take their type from the other operand. Comparisons and logical operators are excluded; with no context a literal is still `int64`.

```lepus
fn twice(int32 value) -> int32 { return value * 2; }
fn main() {
    let mut a : int32 = 1;
    let mut b : int32 = a + 1;                 /* 1 is int32 here; no (int32)1 needed */
    let mut sum : int32 = 1 + 2;               /* both sides literal: typed by the int32 slot */
    println("{} {} {}", a, b, sum);
}
```

```text
1 2 3
```

A decimal literal that does not fit the target type falls back to the default type and is rejected by the existing "narrowing requires a cast" diagnostic — **it is never silently truncated**:

```lepus
fn main() {
    let mut x : int8 = 200;
    println("{}", x);
}
```

```text
lepus: 整数字面量 200 超出 int8 的取值范围（-128..127）
```

Hexadecimal and binary literals are still read as bit patterns, so `let mut x : int8 = 0xFF;` is unaffected.

## Operator overloading: commutativity and comparison duality

`+` `*` `==` `!=` `&` `|` `^` are commutative: a type that declares only the left trait also works on the right-hand side, because the compiler swaps the two operands. `-` `/` `%`, ordering comparisons and shifts are not commutative; the reversed form still needs an explicit right-hand trait.

Declaring only `Less` is enough for `5 > a` (dual), `a >= 5` (negated) and `5 <= a` (dual + negated). `a > 5` is not inferred — that would need `int64 < T`, so the type must also declare `Greater`.

```lepus
struct Vec {
    int64 v;
}
impl Add<int64, int64> for Vec {
    fn leftAdd(int64 other) -> int64 { return self.v + other; }
}
impl Less<bool, int64> for Vec {
    fn leftLess(int64 other) -> bool { return self.v < other; }
}
fn main() {
    let mut a : Vec;
    a.v = 10;
    println("{} {}", a + 5, 5 + a);     /* commutativity */
    println("{} {}", a < 5, 5 > a);     /* dual */
    println("{} {}", a >= 5, 5 <= a);   /* negated / dual + negated */
}
```

```text
15 15
0 0
1 1
```

`&&` and `||` are built-in short-circuit operators and **cannot be overloaded**. The diagnostic now says so directly instead of falling through to the generic "cannot find `Add` / `RightAdd`" message: short-circuiting must decide the left operand first, which does not fit the operator-overloading model of evaluating both operands and then calling a method.

## Right-hand switches: `RightXxx` / `@OperatorRight(Xxx)`

Both commutativity and duality borrow the right operand as the receiver, so a type can state its intent:

- Implement `RightAdd` and the right-hand side is yours: `5 + m` uses `rightAdd` only; if its parameter does not fit, that is an error and it no longer falls back to `Add`.
- Write the compile-time annotation `@OperatorRight(Add)` before the `struct` (no type argument) and the right-hand direction is forbidden outright: `5 + f` fails, while `f + 5` is unaffected.
- `@OperatorRight(Xxx)` wins over `RightXxx`, and an explicit right trait wins over commutativity inference.

```lepus
struct Money {
    int64 cents;
}
impl Add<int64, int64> for Money {
    fn leftAdd(int64 other) -> int64 { return self.cents + other; }    /* m + 5 */
}
impl RightAdd<int64, int64> for Money {
    fn rightAdd(int64 other) -> int64 { return other - self.cents; }   /* 5 + m */
}
@OperatorRight(Add)
struct Forbid {
    int64 v;
}
impl Add<int64, int64> for Forbid {
    fn leftAdd(int64 other) -> int64 { return self.v + other; }
}
fn main() {
    let mut m : Money;
    m.cents = 120;
    println("{} {}", m + 5, 5 + m);
    let mut f : Forbid;
    f.v = 7;
    println("{}", f + 5);
}
```

```text
125 -115
12
```

Writing `5 + f` instead of `f + 5`:

```text
lepus: 右向被编译期注解关闭：Forbid 声明了 @OperatorRight(Add)，int64 + Forbid 不再推导；要去掉该注解，或改为实现 RightAdd<R,T>
```

## One operand pair, several result types

`Add<int64,int64>` and `Add<Vec,int64>` can now coexist: two `leftAdd(int64)` overloads that differ only in return type, which ordinary method overloading cannot express. The **target type** of the expression picks one:

```lepus
struct Vec { int64 v; };
struct A {
    int64 v;
}
impl Add<int64,int64> for A {
    fn leftAdd(int64 other) -> int64 { return self.v + other; }
}
impl Add<Vec,int64> for A {
    fn leftAdd(int64 other) -> Vec {
        let mut r : Vec;
        r.v = self.v * other;
        return r;
    }
}
fn main() {
    let mut a : A;
    a.v = 5;
    let mut x : int64 = a + 3;                 /* the int64 one: 5 + 3 */
    let mut y : Vec = a + 3;                   /* the Vec one: 5 * 3 */
    println("{} {}", x, y.v);
}
```

```text
8 15
```

With no target type (`let z = a + 3;`) the compiler reports the candidates:

```text
lepus: 运算符 + 有多条声明匹配同一对操作数 A / int64，返回类型分别是 int64、Vec（先强转再算；若它们只是返回类型不同，给表达式一个目标类型就能定）
```

**Swapping operands does not change evaluation order.** When `bump() + makeA()` becomes `makeA().leftAdd(bump())`, both operands are still evaluated left to right as written (the left one is parked in a temporary first), so side effects happen in the same order as they would without the swap.

## Compile-time hygienic AST macros

### Braced templates

An expression macro can use `yield value;` directly in its outer braces. The generated statements share a value scope, with the same move and cleanup rules as an ordinary block expression.

Write a braced definition as $macro NAME(parameters) -> expr { ... }. The result can also be stmt, item or member. Use $macro NAME(parameters) -> { ... } to infer the result category. Put the opening brace on the header line. Template braces delimit expansion. Write an ordinary block inside the template to emit a runtime scope.

| Operation | Braced spelling |
| --- | --- |
| Conditional | `$if (condition) { ... } $elif (condition) { ... } $else { ... }` |
| Loops | `$for (field in $fields<T>()) { ... }`, `$while (condition) { ... }`, `$loop { ... }` |
| Syntax matching | `$match (value is ident) { ... } $else { ... }`, or `$if (value is ident) { ... } $else { ... }` |
| Regex matching | `$regex (value is "[0-9]+") { ... } $else { ... }` |

Write a zipped loop as `$for ((a, b) in (left, right)) { ... }`.


The generated parser builds macro definitions, calls and syntax fragments. Semantic analysis expands hygienic ASTs while resolving type dependencies, before quadruple generation. Expansion does not concatenate source and reparse it. Arguments retain their original spelling, location and caller bindings; ordinary declarations introduced by a template are hygienic, and helper names resolve in the definition module.

```lepus
$macro SQUARE(x) -> {
x * x
}
$macro ANSWER -> {
42
}
$macro EMPTY() -> {
42
}
fn main() {
    println("{} {} {}", $SQUARE(1 + 2), $ANSWER, $EMPTY());
}
```

Expression arguments are each evaluated once, from left to right, and their saved values are reused inside the macro. `$SQUARE(1 + 2)` is 9; `$SQUARE(next())` calls next once, while two separate next arguments call it twice. Ordinary parameters have value semantics: modifying one changes its copy, without a warning. Copies can be eliminated only when evaluation count, aliasing, ownership and observable behavior remain equivalent. Statement invocations still require a semicolon. Identifier, type and statement parameters retain their respective syntax and source information.

## Groups, variadic fragments and bindings

Use `$macro BUMP_REF(mut &n)` to modify the caller's writable value, and `$macro READ(&n)` for a readonly borrow. With an ordinary `$macro BUMP(n)` containing `n = n + 1;`, `$BUMP(x)` changes only the saved copy and produces no warning. A mutable reference parameter rejects readonly sources; a readonly reference parameter rejects writes. Aliasing and lifetime checks still apply. The compiler may remove a copy only when observable behavior is preserved.

Ordinary parameter types are inferred from their arguments. An otherwise unconstrained integer literal defaults to int64; pass an explicitly typed value, such as `$SQUARE((int32)3)`, when another width is needed. References contained in a copied value retain their original borrow relationships.

`$macro A` requires `$A`; `$macro A()` requires `$A()`. Square, round and curly groups must match in order and shape; repeated groups are allowed. Each group can end with `...rest` or `..rest`, including an empty capture. An applicable fixed signature takes priority over a variadic signature.

```lepus
$macro ACCUMULATE(mut &out)[...values] -> {
$for (value in values) {
let mut temporary : int64 = value;
out += temporary;
}
}
fn main() {
    let mut temporary : int64 = 100;
    let mut total : int64 = 0;
    $ACCUMULATE(total)[1, 2, 3];
    println("{} {}", total, temporary);
}
```

This prints `6 100`. Each iteration has distinct declaration identities without an added runtime block. Variadic fragments can be forwarded to another macro or spread in a function argument list. `$for` traverses variadic parameters or statically iterates `$fields<T>()` inside a macro. A parameter in a declaration-name position requires a single identifier; that declaration is visible to subsequent caller code. Member selectors and variable references have separate syntax roles.

## Explicit parameter categories

Fixed and variadic parameters can declare their category explicitly:

| Category | Constraint and expansion behavior |
| --- | --- |
| `x: value` | A complete expression, evaluated once before the expansion body; its saved value copy is reused |
| `x: expr` | A complete expression fragment, evaluated at each placement; unused fragments do not execute |
| `name: ident` | One identifier, usable as a generated declaration or member name |
| `T: type` | A complete type fragment used in a type position |
| `body: stmt` | A complete statement fragment used in a statement position |
| `body: block` | A complete block, following existing statement or block-expression rules |
| `p: pattern` | A match pattern with payloads or top-level alternatives, accepted only in pattern positions |

Value parameters evaluate in declaration order before the expansion body. Expression fragments evaluate wherever that body places them. An expr fragment used as an assignment target can modify the caller's variable. Unannotated parameters retain their existing role inference and ordinary expression arguments still evaluate once. `&n: value` and `mut &n: value` retain readonly and mutable borrowing; legacy reference declarations remain valid. References cannot use expr or other syntax-fragment categories.

```lepus
let mut count : int64 = 0;
fn next() -> int64 { count += 1; return count; }
$macro TwiceValue(x: value) -> {
x + x
}
$macro TwiceExpr(x: expr) -> {
x + x
}
fn main() {
    let mut value : int64 = $TwiceValue(next());
    println("{} {}", value, count);
    count = 0;
    let mut expression : int64 = $TwiceExpr(next());
    println("{} {}", expression, count);
}
```

```text
2 1
3 2
```

Category mismatches are rejected before expansion. Value and expr parameters cannot supply declaration names. Each `...xs: value` argument is evaluated once in source order before the body, including unused arguments; nested repetition and forwarding reuse those values. `...xs: expr` runs at each inserted location. Variadics cannot be references. Unannotated variadics retain their syntax-fragment behavior. `p: pattern` accepts a match pattern, including payloads and top-level `|` alternatives, and can only be inserted into a match pattern position. item is a result category, not a parameter category.

## Macro type parameters

Angle brackets are reserved for type parameters:

```lepus
$macro CONVERT<T:value>(value) -> {
cast<T>(value)
}
$macro RESULT<T>(value) -> {
cast<T>(value)
}
fn main() {
    let mut source : int32 = 42;
    let same = $CONVERT(source);
    let mut expected : int32 = $RESULT(42);
    let mut explicitValue : int64 = $RESULT<int64>(42);
}
```

`T:value` uses only that argument's static type. A parameter without a source uses only the expected result type. Explicit types take priority. Inference does not evaluate arguments, insert conversions or switch sources; ordinary value arguments still evaluate once each after expansion, while explicit expr fragments follow their placements. `let x = $RESULT(42)` fails because no expected type is available. Macro value parameters, specialization, partial specialization and arbitrary compile-time function execution are outside this trait.

`res` explicitly selects the expected result type at the call site and can be combined with an argument source:

```lepus
$macro Example<T:res, U:b>(a, b) -> {
    let mut left : T = cast<T>(a);
    let mut right : U = b;
    yield left + cast<T>(right);
}
fn main() {
    let mut result : int32 = $Example((int64)3, (int16)4);
    println("{}", result);
}
```

T is int32, U is int16, and the result is 7. Initialization, assignment, function returns and function arguments with a known parameter type can supply the expected result type. Inference does not evaluate either argument. `<T>` retains the same implicit result-source behavior. Explicit type arguments take priority. Without an expected type, `let` does not make T infer from a instead.

## Complete syntax matching

```lepus
$macro CLASSIFY(value) -> {
$match (value is ident) {
1
} $else (is expr) {
2
} $else (is type) {
3
} $else (is block) {
4
} $else (is stmt) {
5
} $else (is pattern) {
6
} $else {
0
}
}
```

`$match (value is category)` tries its branches in source order; further branches continue with `$else (is category) { ... }`, and a trailing `$else { ... }` is the fallback. The categories are `expr`, `ident`, `type`, `block`, `stmt` and `pattern`, and the same generated parser must consume the whole fragment. The first matching branch wins; an identifier may also be an expression, so order matters. The final `$else` may be omitted. Syntax recognition does not imply valid names or types. Only selected output enters final name, type, capture, borrow and resource checks, while all template syntax must be valid.

The same classification can appear in `$if` conditions, combined with compile-time constants through `&&`, `||` and `!`:

```lepus
$macro ONLY_IDENT(value) -> expr {
$if (value is ident) {
1
} $elif (value is stmt) {
2
} $else {
0
}
$if (value is ident && true) { 3 } $else { 4 }
}
```

`fragment is category` is evaluated only inside compile-time conditions of a macro template, which makes `is` a classification keyword rather than an ordinary identifier. Every other check matches `$match`. A curly argument group is a delimiter rather than an implicit block: pass a complete block as `$A{{ statements; }}`.

## Regular expressions, spelling and origins

```lepus
$macro DECIMAL(value) -> {
$regex (value is "[0-9]+") {
value
} $else {
0
}
}
```

`$regex` uses the full C++ `std::regex` ECMAScript syntax and matches the entire argument spelling after trimming outer whitespace. Internal comments, quotes and newlines remain significant. The language string is decoded once; compiled patterns and invalid patterns are cached. Invalid patterns are compile errors. Capture groups are available inside the regex but do not export variables.

`$stringify(value)` returns original argument text without evaluating or expanding it. `$concat(left, right)` produces a single identifier only. A template-generated identifier keeps its definition context and cannot capture a caller's local binding. Direct source concatenation uses that source context. `$line`, `$file` and `$module` are available directly and refer to the invocation inside a template; forwarding retains original argument origins.

`$replace ADD(a, b) a + b` is a single-line definition using the same AST mechanism. Expansion has recursion and size budgets. Diagnostics retain invocation, definition and argument chains. The editor previews hygienic ASTs one graph per macro call; each graph is a self-contained page that can be embedded in a web page. Type hints come from final static types without exposing internal binding identifiers.

See [AST tests](../../tests/lepus_ast_macros.py), [groups and origins](../../tests/lepus_macro_groups.py), [static types](../../tests/lepus_macro_generics.py) and [syntax and regex branches](../../tests/lepus_macro_branches.py).

## Explicit result categories and module declaration macros

A macro header may end in `-> expr`, `-> stmt`, or `-> item`. Unannotated macros retain their existing expansion rules. An expr macro produces an expression result. A stmt macro produces statements and may be invoked as a standalone call in a function body. An item macro is invoked at module declaration position, followed by a semicolon, and produces functions, structures, enums, traits, or calls to other item macros.

```lepus
$macro RECORD<T>(name:ident) -> item {
struct name {T value;}
}
$macro ANSWER(name:ident) -> item {
fn name() -> int64 {return 42;}
}
$RECORD<int64>(Record);
$ANSWER(answer);
fn main() {let mut record : Record;record.value=answer();assert(record.value==42);}
```

Item macros require explicit type arguments and categorized syntax parameters; runtime value and reference parameters are rejected. Type substitution applies to generated fields, parameters, and return types. Existing `<T:arg>` and `<T:res>` inference remains available in expression macros. Public names come from ident arguments. Internal helper functions and types receive independent names on each invocation. Generated functions may overload, while duplicate signatures fail. Generated types and bodies pass ordinary name, type, borrow, and resource checks. Item macros cannot generate module declarations, imports, or new macro definitions. Recursive declaration expansion reports its origin chain.

See [declaration macro tests](../../tests/lepus_macro_declarations.py).

## Compile-time enum, method and trait metadata

`$variants<T>()`, `$methods<T>()` and `$interfaces<T>()` query a concrete enum's variants, a type's methods and its direct or inherited base traits. The `std::core` qualified forms are equivalent. Each query requires one explicit, instantiated type argument and accepts no value arguments. Descriptors are read-only compile-time values: they cannot escape into runtime variables, use runtime indices or become callable machine addresses.

| Query or descriptor | Properties |
| --- | --- |
| Variant, method or trait collection | `count`, owning type `name` / `id`, constant indexing |
| Variant | `name`, `index`, `id`, `payloads` |
| Payload | `name`, `index`, `id`, precise `type` |
| Method | `name`, `index`, `id`, `declaringType`, `result`, `parameters`, `isStatic`, `isConstructor`, `hasBody`, `isInherited` |
| Receiver and direct effects | `hasReceiver`, `receiverType`, `usesUnsafe`, `hasPropagation`, `hasMutableParameters`, `returnsMutableReference` |
| Parameter | `name`, `index`, `id`, precise `type`, `isVariadic`, `hasDefault` |
| Trait | canonical `name`, `index`, `id`, `type`, `isDirect`, `associatedTypes` |
| Associated-type collection | `count`, constant indexing; obtained through a type or trait descriptor's `associatedTypes` |
| Associated type | `name`, `index`, `id`, `declaringType`, `hasDefinition`, and `type` when bound |
| Payload or parameter collection | `count`, constant indexing |

Variants and payloads retain declaration order. Empty variants have zero payloads. Methods include source declarations and inherited methods, excluding the compiler-supplied `toString`. Overloads have distinct identities. `declaringType` identifies the original owner; `isInherited` distinguishes inherited implementations. Static named factories such as `create` are both static and constructors. Parameters exclude the implicit receiver. Default expressions are not executed by metadata queries.

An instance method's `receiverType` is the actual queried receiver; an inherited method retains its original `declaringType`. Static methods have `hasReceiver == false`, and querying their `receiverType` is an error. `usesUnsafe` and `hasPropagation` describe direct syntax in the current body, excluding nested functions and closures. `hasMutableParameters` and `returnsMutableReference` describe writable references in the signature. These flags do not establish purity, summarize transitive calls, or replace borrow and unsafe checks.

A trait descriptor's `associatedTypes` binds requirements using the current implementation. A type descriptor reads its own definitions and inherited requirements. Own declarations precede source-order traversal of base traits, with names deduplicated. An unbound requirement has `hasDefinition == false`; querying its `type` is an error. Use `$if (item.hasDefinition)` before reading the concrete type. Collections support `$for (item in contract.associatedTypes)`. Queries read the declaration graph during member expansion as well as ordinary checking, and identities do not depend on trait registration order.

Descriptors also expose read-only `sourceFile`, `sourceLine` and `sourceColumn`. Fields, variants, payloads, methods, parameters, associated types and traits retain their own declaration locations. Collections point to their owner, and named types to their type declaration. Positions are one-based; unknown locations use an empty filename and zero coordinates. Generic instances retain original template lines, and cross-module queries retain the queried module's file. Folded scalar properties keep separate metadata provenance for preview navigation and compile-time diagnostics. Locations are not runtime layouts or addresses.

Macro previews summarize result categories, introduced template bindings, shared or mutable parameter borrows and control exits. Full expansion uses resolved semantic targets to distinguish caller control from local control. One-step previews list unresolved exits separately. Creating a function or closure does not execute its body, so that body's exits and borrows are excluded from the current macro's direct effects. Summaries have a separate size limit and mark truncation. They neither establish call-chain purity nor change the existing stmt, expr or legacy control-flow rules.

Traits follow source-order depth-first traversal with first-appearance deduplication. Explicitly listed bases have `isDirect == true`. Querying a trait includes its bases, not itself. Concrete generic arguments remain in type descriptors. `type.qualifiedName` includes the declaring module and concrete generic arguments for nominal types. `type.name` retains its display spelling. Continue through a type's `fields`, `variants`, `methods` or `interfaces` only when the queried type supports that kind of metadata.

```lepus
enum Message { Quit, Text(String text), Move(int64 x, int64 y) };
$macro PAYLOAD_COUNT<T>() -> expr {
let mut total : int64 = 0;
$for (variant in $variants<T>()) {
$for (payload in variant.payloads) {
total += 1;
}
}
total
}
fn main() {
    assert($PAYLOAD_COUNT<Message>() == 3);
    assert(($variants<Message>())[1].payloads[0].type.name == "std::core::String");
}
```

The compile-time loops generate three additions. `$if`, `$compile_assert` and `$compile_error` can inspect each descriptor. Nested sources include `variant.payloads` and `method.parameters`. Write a direct query index as `($variants<T>())[0]` to distinguish it from bracketed macro argument groups. Payloads are not struct fields and cannot be passed to `$member`; inspect enum values with ordinary `match`.

Identities are opaque `uint64` values for the current compilation. They retain concrete type and declaration identity without promising cross-version stability or representing offsets or addresses. See the [type metadata tests](../../tests/lepus_macro_type_metadata.py).

## Compile-time field metadata

`$fields<T>()` queries a concrete ordinary structure in source declaration order, excluding static fields and methods. It reads AST fields at compile time.
