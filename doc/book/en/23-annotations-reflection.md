# Chapter 23 Compile-time annotations and ownership directives

<!-- LANGUAGE NAVIGATION -->
**English** · [简体中文](../23-注解与反射.md)
<!-- END LANGUAGE NAVIGATION -->

This release removes runtime and compile-time reflection. This chapter keeps only features that do not depend on reflection: compile-time annotations, operator replacement limits, borrow provenance declarations and ownership directives on value parameters. Programs that query runtime type metadata cannot run on the current compiler.

Annotations describe declarations; they do not execute business behavior. Operator directives limit replacement, borrow declarations identify result sources, and ownership directives state who owns a value argument. Check each mechanism against its body and call site instead of generalizing one output to every combination.

## 23.1 Explicit annotations

`@annotation name(parameters)` declares an annotation type; parameters may have defaults. Annotations can be attached to structs, traits, enums, fields, methods, constructors and functions. They store declaration information, and application code interprets it.

<!-- verify-book -->
```lepus
@annotation Route(path: String, level: int32 = 2)

@Route("/health", level: 1)
fn health() -> int64 {
    return 200;
}

fn main() {
    println("{}", health());
}
```

```text
200
```

`@Route` supplies a path and overrides level with one. `main` calls `health` directly; the output comes from the ordinary function body, not from annotation-driven dispatch.

## 23.2 Operator replacement and receivers

Custom operators need explicit operand roles, return types and receiver mutation rules. These examples inspect behavior when compound or right-operand replacement is disabled. Familiar symbols do not imply built-in numeric conversions for arbitrary types.

<!-- verify-book -->
```lepus
@OperatorDerive(Add)
struct Vec {
    int64 v;
}

impl Add<int64, int64> for Vec {
    fn leftAdd(int64 other) -> int64 {
        return self.v + other;
    }
}

fn main() {
    let mut a : Vec;
    a.v = 10;
    println("left={}", a + 5);
}
```

```text
left=15
```

Vec implements `Add<int64, int64>`. `leftAdd` receives the right-hand integer and returns an integer. For `a + 5` it reads `a.v` equal to ten and returns fifteen without converting `a` itself to `int64`.

`@OperatorDerive(Add)` restricts replacement behavior without removing the explicitly implemented left addition. The body only reads `self.v`, so `a.v` is unchanged. A valid `a + 5` does not establish that `a += 5`, `5 + a` or other combinations are valid.

<!-- verify-book -->
```lepus
@OperatorRight(Add)
struct Chain {
    int64 v;
}

impl Add<int64, int64> for Chain {
    fn leftAdd(int64 other) -> int64 {
        return self.v + other;
    }
}

fn main() {
    let mut chain : Chain;
    chain.v = 7;
    println("chain + 1 = {}", chain + 1);
}
```

```text
chain + 1 = 8
```

Chain also supplies `leftAdd`. With `chain.v` equal to seven, `chain + 1` returns eight. `@OperatorRight(Add)` restricts right-operand replacement; Chain is on the left here and retains its implemented left addition. A familiar plus sign does not promise commutativity for a custom type.

## 23.3 Describe borrow provenance

A `@Borrow` annotation describes the relationship between a returned borrow and its input source. It does not keep destroyed objects alive or cancel restrictions on overlapping mutable access.

<!-- verify-book -->
```lepus
@Borrow(ret, a)
fn first(int64 &mut a, int64 &mut b) -> int64 &mut {
    return a;
}

fn outer(int64 &mut x) -> int64 &mut {
    let mut local : int64 = 5;
    return first(&x, &local);
}

fn main() {
    let mut number : int64 = 30;
    let mut selected : int64 &mut = outer(&number);
    selected = 31;
    println("{} {}", number, selected);
}
```

```text
31 31
```

`@Borrow(ret, a)` states that `first`'s returned borrow comes only from `a`. `outer` passes an external `x` and a local temporary; the returned source remains `x`, so destroying `local` does not invalidate it. A source declaration must agree with the implementation.

Without an explicit return-source contract, an ordinary function call conservatively combines the possible sources of all reference arguments. The following example is rejected even though `first`'s body returns `a`.

<!-- verify-book-error: LEP1204 -->
```lepus
fn first(int64 &mut a, int64 &mut b) -> int64 &mut { return a; }

fn escape(int64 &mut stable) -> int64 &mut {
    let mut temporary : int64 = 2;
    let mut selected : int64 &mut = first(&stable, &temporary);
    return selected;
}

fn main() {}
```

```text
LEP1204
```

## 23.4 Choose the smallest special mechanism

Prefer ordinary methods when they express the business rule. Chapter 9 covers cleanup, Chapter 22 covers member macros, and Chapter 25 covers C ABI. Check each mechanism at its own boundary instead of stacking directives and guessing their meaning from one run.

When a source file must keep a legacy name, write `#NoNamingCheck` on its own line. A trailing comment is allowed, and the directive applies to the whole file.

<!-- verify-book -->
```lepus
#NoNamingCheck
module LegacyName;

fn main() {
    println("legacy");
}
```

```text
legacy
```

## 23.5 Ownership in value parameters

An ordinary named top-level function may put an ownership directive before the type of a value parameter. Each directive applies only to the parameter it marks.

| Directive | Caller | Callee |
| --- | --- | --- |
| `@MoveOnly` | Hand over an existing value with `move`, or pass an owned temporary directly | Takes ownership of the argument |
| `@CopyOnly` | Provide a copyable value. Passing a direct `move` is an error | Gets an independent copy that it can modify |

<!-- verify-book -->
```lepus
struct Parcel {
    String label;
};

fn inspect(@CopyOnly Parcel parcel) -> String {
    parcel.label = parcel.label + " (copy)";
    return parcel.label;
}

fn send(@MoveOnly Parcel parcel) {
    println("发送 {}", parcel.label);
}

fn main() {
    let mut parcel : Parcel;
    parcel.label = "Lepus";
    println("{}", inspect(parcel));
    println("原件 {}", parcel.label);
    send(move parcel);
}
```

```text
Lepus (copy)
原件 Lepus
发送 Lepus
```

Writing `send(parcel)` produces a diagnostic asking for an explicit move or an owned temporary. Writing `inspect(move parcel)` produces a diagnostic that `@CopyOnly` rejects the move argument.

## Summary

Annotations provide declaration information and do not execute business logic. Operator directives limit replacement, borrow declarations identify result sources, and ownership directives state responsibility for value arguments. Prefer ordinary methods and choose the smallest special mechanism when needed.

Next: [Chapter 24](24-unsafe.md).
