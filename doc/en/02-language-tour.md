# 02 Language tour

<!-- LANGUAGE NAVIGATION -->
**English** · [简体中文](../02-language-tour.md)
<!-- END LANGUAGE NAVIGATION -->

Fourteen runnable snippets walking through what Lepus looks like.

- Each one is compiled and executed for real; the output is printed below it. To run one yourself,
  save it as `x.lep` and run `lepus run x.lep`.
- This tour shows **surface syntax only**. Why value semantics are designed this way, when a reference
  is rejected, when resources are released — all in [Core concepts](03-core-concepts.md). The complete
  syntax entries are in [Language reference](04-language-reference.md).

If you have written C, Java, Go or Rust, most of this will look familiar at a glance — deliberately so.
Lepus borrows C-family expression and block syntax so the learning cost lands on what you already know.

---

## 1. Types and variables

```lepus
fn main() {
    let mut small : int8 = 127;
    let mut count : int64 = 0;
    let mut ratio : float64 = 3.5;
    let mut ready : bool = true;
    let mut initial : char = 'M';
    let mut name : String = "Lepus";
    println("{} {} {} {} {} {}", small, count, ratio, ready, initial, name);
}
```

```text
127 0 3.5 1 M Lepus
```

Integers carry their width explicitly: `int8` / `int16` / `int32` / `int64`; unsigned is `uint8` …
`uint64`; floating point is `float32` / `float64`. There is no implicit narrowing — cast explicitly with `(int32)x`.

Floating literals without a suffix have type `float64`. Since v0.18.1, the lowercase
`f` suffix fixes the type to `float32`: `1f`, `1.25f`, and `1e2f` are examples.
`let value = 1.25f;` infers `float32` and can be passed directly to a `float32`
parameter. The literal is rounded to 32-bit precision before any widening:
`let mut rounded : float64 = 16777217f;` therefore stores `16777216`.
Uppercase `F` is not a suffix; `f` in a hexadecimal integer remains a hexadecimal digit.

The lowercase `u` suffix marks an unsigned integer literal: `1u`, `0xffu`, or `b_101u`.
Without context its type is `uint64`, covering `0u` through `18446744073709551615u`.
An unsigned integer context checks the target width: `let mut value : uint8 = 255u;` is valid,
while `256u` is out of range. Converting to a signed type requires an explicit cast.
`-1u`, `-(1u)`, and `-+1u` are compile-time errors; use `-1` or `-(int64)1u`
for a signed negative value. This restriction concerns unary minus on the literal;
unsigned binary arithmetic still wraps, so `0u - 1u` yields the maximum `uint64` value.

`{}` in `println` is a positional placeholder, not `printf`'s `%d` — the type is inferred from the
argument, and a mistake is a compile-time error.

`String` is shorthand for `std::core::String`, from the automatically loaded core module `lang`. Drop the
prefix when there is no name clash.

---

## 2. Control flow

```lepus
fn classify(int64 value) -> int64 {
    if (value < 0) { return -1; }
    elif (value == 0) { return 0; }
    else { return 1; }
}
fn main() {
    let mut sum : int64 = 0;
    {
        let mut i : int64 = 1;
        while (i <= 5) {
 sum = sum + i;
            i = i + 1;
        }
    }
    println("sum={} classify(7)={}", sum, classify(7));
}
```

```text
sum=15 classify(7)=1
```

Conditions use `if / elif / else`; loops use `while`, `for-in`, and `loop`. Parentheses around a condition are optional: `if flag { … }` equals `if (flag) { … }`. The three-part `for (init; cond; step)` still requires parentheses. The latter two forms are:

- `loop { … yield v; }` — loop with a value result; `yield` carries the expression;
- `for T item in collection { … }` — iterate a container; `for (T item in collection) { … }` is equivalent.

`match` is next.

---

## 3. Enums and pattern matching

```lepus
enum Message {
    Quit,
    Move(int32 x, int32 y),
    Text(String text)
};
fn show(Message message) {
    match (message) {
        Message::Quit => { println("quit"); }
        Message::Move(x, y) => { println("move {} {}", x, y); }
        Message::Text(text) => { println("text {}", text); }
    }
}
fn main() {
    show(Message::Quit);
    show(Message::Move(3, 7));
    show(Message::Text("hello"));
}
```

```text
quit
move 3 7
text hello
```

Enum variants can carry fields (algebraic data types). `match` supports literals, ranges and guards
(`if`), and checks exhaustiveness — missing a variant is a compile error, not a runtime fallback.

---

## 4. Value semantics and references (a first look)

```lepus
fn main() {
    let mut original : String = "hello";
    let mut copy : String = original;
    copy[0] = 'H';
    println("{} {}", original, copy);
    let mut value : int64 = 7;
    let mut ref : int64 &mut = &value;
    ref = 9;
    println("{}", value);
}
```

```text
hello Hello
9
```

`copy = original` copies the value; mutating `copy` does not touch `original` — no aliasing, no
"who owns it" question.

References are written `T &mut` (writable) or `T &const` (read-only); `T &` is equivalent to
`T &const`. References are **non-null**: they must point at something that really exists. There is no
`null`, and therefore no null-pointer dereference.

Syntax only, for now. When the engine rejects a reference (for example, storing it somewhere that
outlives its target), and how move/release control-flow checking works: [Core concepts](03-core-concepts.md).

---

## 5. A value that may be absent: Option and Result

```lepus
fn find_even(int64 value) -> Option<int64> {
    if (value % 2 == 0) { return Option<int64>::Value(value); }
    return Option<int64>::None;
}
fn main() {
    match (find_even(3)) {
        Option<int64>::Value(v) => { println("value {}", v); }
        Option<int64>::None => { println("none"); }
    }
}
```

```text
none
```

> The present variant is called **`Value`**, not Rust's `Some`. This is the easiest name to trip over.

The version whose failure carries information is `Result<T, E>`, with `?` for early return:

```lepus
fn parse_value(bool valid) -> Result<int64, Error> {
    if (valid) { return Result<int64, Error>::Ok(20); }
    return Result<int64, Error>::Fail(MessageError::from("bad input"));
}
fn doubled(bool valid) -> Result<int64, Error> {
    let mut value : int64 = parse_value(valid)?;
    return Result<int64, Error>::Ok(value * 2);
}
fn main() {
    match (doubled(true)) {
        Result<int64, Error>::Ok(v) => { println("ok={}", v); }
        Result<int64, Error>::Fail(e) => { println("err={}", e.toString()); }
    }
}
```

```text
ok=40
```

`expr?` returns the error to the caller immediately on `Fail`, and unwraps the value on `Ok`. There are
no exceptions; errors are part of the return value.

---

## 6. Structs, traits and generics

```lepus
trait Shape { fn area() -> int64 ; };
struct Circle {
    int64 r;
}
impl Shape for Circle {
    fn area() -> int64 { return 3 * r * r; }
}
struct Square {
    int64 side;
}
impl Shape for Square {
    fn area() -> int64 { return side * side; }
}
fn total<T: Shape>(T shape) -> int64 { return shape.area(); }
fn main() {
    let mut c : Circle;
    c.r = 2;
    let mut s : Square;
    s.side = 3;
    println("{} {}", total<Circle>(c), total<Square>(s));
}
```

```text
12 9
```

`T: Shape` is a trait constraint. Generics are monomorphised at compile time; the call site is
resolved statically, with no vtable overhead.

For **runtime** polymorphism, box the object into `std::core::Any` and take a trait reference out
(`let mut view : Shape &mut = boxed.getReference();`); the concrete type is decided at run time. See
[`example/samples/interface.lep`](../../example/samples/interface.lep).

Structs can also declare constructors (called as `T v = new T(...)`), `Drop` destructors and operator
overloads — see [Language reference](04-language-reference.md).

---

## 7. Collections and iterators

```lepus
struct Player {
    String name;
    int64 score;
};
fn main() {
    let mut players : List<Player>;
    let mut a : Player;
    a.name = "amy";
    a.score = 30;
    let mut b : Player;
    b.name = "bob";
    b.score = 55;
    players.push(a);
    players.push(b);
    let mut best : int64 = 0;
    for (Player p in players) {
        if (p.score > best) { best = p.score; }
    }
    println("best={} count={}", best, players.len());
}
```

```text
best=55 count=2
```

`List<T>`, `Map<K, V>` and `Set<T>` are built in, with `push` / `len` / `[]` / `has` / `remove` and
friends. `for-in` iterates by value.

Chained iteration is part of `std::core` and needs no import:

```lepus
fn square(int64 value) -> int64 { return value * value; }
fn even(int64 value) -> bool { return value % 2 == 0; }
fn main() {
    let picked = intIter(1, 6).map(square).filter(even).collect();
    println("{} {}", picked.len(), picked[0]);
}
```

```text
2 4
```

`intIter(1, 6)` is half-open; `map` / `filter` are lazy and `collect()` forces evaluation.

---

## 8. Arrays and tuples

```lepus
fn main() {
    int64 fixed[3];
    fixed[0] = 1;
    fixed[1] = 2;
    fixed[2] = 3;
    let mut total : int64 = 0;
    {
        let mut i : int64 = 0;
        while (i < 3) {
 total = total + fixed[i];
            i = i + 1;
        }
    }
    let mut runtime : int64[] = new[4];
    runtime[0] = 10;
    println("fixed={} runtime0={}", total, runtime[0]);
}
```

```text
fixed=6 runtime0=10
```

Two kinds of array: `T a[N]` with the length in the type, and `T a[] = new[n]` whose length is
decided at run time. Out-of-bounds access is detected and reported with a location; it is not
undefined behaviour.

Tuples use parentheses and members are read via `[0]` / `[1]`:

```lepus
fn describe(int64 id) -> (int64, String) {
    return (id, "player");
}
fn main() {
    let info = describe(7);
    println("{} {}", info[0], info[1]);
}
```

```text
7 player
```

---

## 9. Function types and fn closures

```lepus
fn main() {
    int64 fn(int64) square = fn (int64 x) -> int64 { x * x };
    let mut base : int64 = 5;
    let offset = fn(int64 x) { x + base };
    println("{} {}", square(4), offset(4));
}
```

```text
16 9
```

`R fn(A, B)` is the function type and can appear on variables, parameters and fields. Lambdas use
`fn(params) { body }`; the return type may be omitted (inferred from the body). External locals are captured by `&const` by default; `fn const(...)` is equivalent. Reads observe later changes in the source, while writes are rejected. `fn mut(...)` captures by `&mut` and writes back to the source. `fn copy(...)` owns mutable independent copies. `fn move(...)` transfers captured values into the closure and forbids reading or writing the old bindings; declare new bindings before reuse. Copying a closure duplicates owned state and preserves references to borrowed sources. Reference captures must not outlive their sources; owned captures may escape only when their contents do not borrow shorter-lived storage. Capture lists use `fn copy[a, b] mut[c] const[d] move[e](int64 x) { ... }`; unlisted external locals use `&const` by default. One trailing default mode may override this: `fn copy[a, b] mut(int64 x)` borrows other locals by `&mut`. Multiple defaults, such as `copy[a, b] mut const(...)`, are rejected.

---

## 10. Strings

```lepus
fn main() {
    let mut name : String = "Lepus";
    let mut joined : String = name + " " + format("{}", 2026);
    println("{}", joined);
    println("first={} upper={}", name[0], name.toUpper());
}
```

```text
Lepus 2026
first=M upper=LEPUS
```

`+` concatenates, `[]` indexes a character, `format` formats. Splitting, searching, case
String provides case conversion, splitting, search and trimming methods directly; no extra import is needed.

---

## 11. Macros

```lepus
$macro SQUARE(x) -> {
((x) * (x))
}
fn main() {
    println("detail square5={}", $SQUARE(5));
}
```

```text
detail square5=25
```

Things starting with `$` are macros: `$macro NAME(x) -> { ... }` defines one, called as
`$NAME(…)`; a parameterless object macro is written `$macro NAME` and called `$NAME`. Inside a macro
body you can also use `$stringify(...)`, `$concat(a, b)` and `$line`.

Use `$if` / `$elif` / `$else` inside macros to select templates at compile time. Import modules with `import`.

---

## 12. A glance at error reporting

A missing semicolon after `int64 value = 1` on line 2 of `hello.lep` makes the parser point to the closing brace on the next line.

```text
语法错误：hello.lep 第 3 行第 1 列：期望 分号(;) / 逗号(,) 之一，实际是 右花括号(})
 3 | }
   | ~
```

Common tokens have readable names such as `semicolon(;)` and `right brace(})`. Lexical and syntax diagnostics follow the selected display language. Set `LEPUS_LANG` to `zh` or `en`, or use `--lang zh` or `--lang en` to override it. With `LEPUS_LANG=en`, the same error reads as follows. See [Toolchain](09-toolchain.md).

```text
Syntax error: hello.lep:3:1: expected one of semicolon(;) / comma(,), found right brace(})
 3 | }
   | ~
```

---

## 13. What is not covered here

The tour stops here. The other half of Lepus has its own documents:

| Feature | One line | Where |
| --- | --- | --- |
| Value semantics and ownership | Ordinary assignment copies; `move` explicitly transfers ownership from the source | [Core concepts](03-core-concepts.md) |
| Non-null references and escape checking | A reference cannot outlive its target | [Core concepts](03-core-concepts.md) |
| Resource management without a GC | `Drop` / `Closeable`, deterministic release at end of scope | [Core concepts](03-core-concepts.md) |
| `@Native` directives and the C ABI | Declare external functions / export Lepus functions to C | [Host integration and C ABI](08-host-integration.md) |
| Compile-time annotations | Constraints such as `@MoveOnly` | [Language reference](04-language-reference.md) |
| Native deployment | `build` executables, `--shared` libraries | [Delivery security](05-delivery-security.md) |

---

## 14. Next

| You want | Where |
| --- | --- |
| Understand value semantics and references | [Core concepts](03-core-concepts.md) |
| Look up how to write something | [Language reference](04-language-reference.md) |
| More runnable samples | [`example/samples/`](../../example/samples/) |
| Start a real project | `lepus new my-app`; see [Toolchain](09-toolchain.md) |
