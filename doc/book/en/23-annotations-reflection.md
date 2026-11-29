# Chapter 23 Annotations, Reflection and Compile-Time Annotations

<!-- LANGUAGE NAVIGATION -->
**English** · [简体中文](../23-注解与反射.md)
<!-- END LANGUAGE NAVIGATION -->

Metadata avoids repeated mappings when tools need field names, types or declaration attributes. Annotations describe declarations, reflection queries or accesses objects through supported APIs, and serialization encodes external representations.

Route and Profile separate these responsibilities before field access enters a validation workflow. Application code still decides authorization, ranges and exposed fields even when metadata removes repetitive mapping.

Compile-time annotations restrict operator replacement, describe the source of a returned reference, and suppress naming warnings in one source file. [Chapter 22](22-macros.md) covers interface derivation through member macros. to define operator replacement, describe where a returned reference comes from, and suppress naming warnings in one source file. [Chapter 22](22-macros.md) covers interface derivation through member macros.

## 23.1 Query one reflected type

<!-- verify-book -->
```lepus
import std::reflect;

@Reflect
struct Point
{
    int64 x;
    int64 y;
};

void main()
{
    Option<StructInfo> info = getStructInfo<Point>();
    println("{}", info.isValue());
    match (info) {
        Value(description) => { println("{} {}", description.name, description.fields.len()); }
        None => { println("类型未暴露反射信息"); }
    }
}
```

```text
1
program::Point 2
```

@Reflect requests runtime metadata for Point. getStructInfo returns an Option, and match handles metadata and absence separately. Point is registered here, so Value provides its name and field count; None handles a type without exposed metadata.

## 23.2 Expose metadata explicitly

Attach route information to a function first. Path describes an association and level data an application may interpret; neither is the function's input or output. An annotated function still executes its ordinary body.

An annotation declaration specifies the data's shape and an application supplies its values. The example deliberately calls the function directly to distinguish metadata from execution. Actual routing requires logic that consumes that metadata.

<!-- verify-book -->
```lepus
@annotation Route(path: String, level: int32 = 2)

@Route("/health", level: 1)
int64 health()
{
    return 200;
}

void main()
{
    println("{}", health());
}
```

```text
200
```

The annotation declaration defines Route's metadata: path requires a String and level is int32 with default two. The annotation on health supplies a path and explicitly overrides level with one. These values describe the declaration.

Main calls health directly, its body returns 200 and println prints that integer. No HTTP server or metadata-driven request dispatch appears here. The value's resemblance to an HTTP status does not establish that a network response was sent.


## 23.3 Query field metadata

`getStructInfo<Profile>()` describes the declaration. The example checks the name
and type ID of `score`, then uses ordinary member access for the object's values.

<!-- verify-book -->
```lepus
import std::reflect;

@Reflect
struct Profile
{
    String name;
    int64 score;
};

void main()
{
    let info = getStructInfo<Profile>().unwrap();
    assert(info.fields[1].name == "score");
    assert(info.fields[1].typeId == getTypeId<int64>());

    Profile profile;
    profile.name = "新名";
    profile.score = 80;
    println("{} {}", profile.name, profile.score);
}
```

```text
新名 80
```

## 23.4 Serialization boundaries

Parse external data and validate structure and field constraints. An integer age can still be invalid, and an existing class ID can still exceed a teacher’s scope. Select response fields explicitly; reflected password hashes must not be exported automatically.

Chapter 22 uses `$std::json::Json<T>(toJson, fromJson);` and @std::json::Field to select external keys and skipped fields. That choice does not grant runtime field-query access: @Reflect remains independent. Successful decoding still needs business and permission checks.

## 23.5 Metadata and generation responsibilities

Use reflection for repetitive type mappings and keep business decisions at explicit function boundaries. Chapter 28 separates field validation, related records and authorization in a database-backed application.

### Place metadata inside a complete data flow

The Profile example has three independent conditions: the type exposes reflection information, the field name identifies a real field, and the requested value type matches the field. An existing score does not permit reading it as String. A missing field does not establish that score metadata is broken. Preserve these distinctions when handling failures to identify incorrect API calls, external field names or unavailable model information.

Separate external parsing, validation, business-object mutation and output selection. For a grade update, parse an integer, check its range, verify the student and course, confirm the account's authority, and only then update and persist. Reflection reduces mapping code but does not choose validation order or transaction boundaries.

Annotations require an interpreter in application logic. Route defines declaration data; directly calling health does not demonstrate HTTP route registration. A service still needs to consume the information, establish dispatch and handle requests. Declaring metadata and executing business behavior are separate actions.

Runtime reflection and compile-time generation operate at different stages. getStructInfo returns typed field metadata at runtime; Chapter 22 uses $fields and $for to inspect fields at compile time, and member macros can use the results to generate ordinary methods and implement interfaces. Generated code follows type, borrowing and resource checks. Runtime field queries still require explicit exposure; compile-time generation does not use runtime field-name lookup. See the [reflection reference (Chinese)](../../19-reflection.md).

### Check for struct metadata first

Check whether a type is registered before accessing its metadata.

<!-- verify-book -->
```lepus
import std::reflect;

@Reflect
struct Entry {
    int64 count;
}
void main() {
    println("{}", getStructInfo<Entry>().isValue());
}
```

```text
1
```

### Summary

Metadata still requires interpretation, querying, validation and failure handling before business behavior occurs. Confirm exposed information, field identity and requested type before permitted access. External output additionally requires selected public fields and encoding.

Runtime reflection and compile-time derivation have separate supported scopes. Host integration next makes explicit type, layout and ownership contracts even more important.

## 23.6 Operator replacement and receivers

Custom operators need explicit operand roles, return types and receiver mutation rules. These examples inspect behavior when compound or right-operand replacement is disabled. Familiar symbols do not imply built-in numeric conversions for arbitrary types.

<!-- verify-book -->
```lepus
@OperatorDerive(Add)
struct Vec : Add<int64, int64>
{
    int64 v;

    int64 leftAdd(int64 other)
    {
        return self.v + other;
    }
};

void main()
{
    Vec a;
    a.v = 10;
    println("left={}", a + 5);
}
```

```text
left=15
```

Vec implements Add<int64, int64>. LeftAdd receives the right-hand integer and returns an integer. For a+5 it reads a.v equal to ten and returns fifteen without converting a itself to int64.

@OperatorDerive(Add) restricts the associated replacement behavior without removing this explicitly implemented left addition. The body only reads self.v, so a.v is unchanged. A valid a+5 does not establish that a+=5, 5+a or other combinations are valid; those have their own interface and directive requirements.


<!-- verify-book -->
```lepus
@OperatorRight(Add)
struct Chain : Add<int64, int64>
{
    int64 v;

    int64 leftAdd(int64 other)
    {
        return self.v + other;
    }
};

void main()
{
    Chain chain;
    chain.v = 7;
    println("chain + 1 = {}", chain + 1);
}
```

```text
chain + 1 = 8
```

Chain also supplies leftAdd. With chain.v equal to seven, chain+1 returns eight. @OperatorRight(Add) restricts right-operand replacement; Chain is on the left here and retains its implemented left addition.

The example deliberately executes only that direction and does not establish a valid 1+chain. Swapping operands is not automatically a permitted algebraic transformation for a custom type. Receiver, result type and effects come from the implementation, so a familiar plus sign does not promise commutativity.


## 23.7 Describe borrow provenance

A @Borrow annotation describes the relationship between a returned borrow and its input source. It does not keep destroyed objects alive or cancel restrictions on overlapping mutable access.

<!-- verify-book -->
```lepus
@Borrow(ret, a)
int64 mut& first(int64 mut& a, int64 mut& b)
{
    return a;
}

int64 mut& outer(int64 mut& x)
{
    int64 local = 5;
    return first(&x, &local);
}

void main()
{
    int64 number = 30;
    int64 mut& selected = outer(&number);
    selected = 31;
    println("{} {}", number, selected);
}
```

```text
31 31
```

The @Borrow annotation states that first's returned borrow comes only from a. Although b is also accepted, the body returns a, so the result's lifetime need not depend on every parameter source.

Outer passes an external x and local temporary. The returned source remains x, so destroying local does not invalidate it. Selected therefore refers to number in main, and writing 31 updates both observations. A source declaration must agree with the implementation; it cannot disguise a local reference as an external borrow.


A single source can use @Borrow(ret,a). In contrast, @Borrow(a,b) means that destination a saves a reference from b, exactly like @Borrow(a,[b]); it is not shorthand for two return sources. Use @Borrow(ret,[a,b]) for either possible return source. The list is an upper bound, and even an unused listed source constrains a caller.

The same contract applies to generic functions, whose direct calls may still infer type arguments. Contracts travel with module function signatures to importers. Cross-module generic calls check concrete origins, and forwarding inside a module must preserve the relationship. Bodies are checked at concrete instantiation; an unused declaration does not verify every type combination. Branch and loop joins conservatively retain possible origins without proving arbitrary numerical conditions complementary. Prefer an explicit if/else when every branch must change the origin. The executable [generic borrowing and control-flow sample](../../../example/samples/generic_borrow_control_flow.lep) covers integer, floating-point and String instances.

Contracts check initialization, aliases, rebinding and joins; they neither extend local storage nor revive moved values. Function-value types currently cannot carry contracts, so functions with @Borrow or @StaticSource must be called directly. A closure may make such a direct call while retaining normal capture and argument checks. Host implementations and unsafe raw addresses do not acquire a complete safety proof from this annotation. See the [resource lifetime reference](../../en/22-resource-lifetime.md) for output borrows and other limits.

Without an explicit return-source contract, an ordinary function call conservatively combines the possible sources of all reference arguments. The assigned result must stay within every source lifetime. The following example is rejected even though first's body returns a.

<!-- verify-book-error: LEP1204 -->
```lepus
int64 mut& first(int64 mut& a, int64 mut& b) { return a; }

int64 mut& escape(int64 mut& stable)
{
    int64 temporary = 2;
    int64 mut& selected = first(&stable, &temporary);
    return selected;
}

void main() {}
```

```text
LEP1204
```

## 23.8 Choose the smallest special mechanism

Prefer ordinary methods when they express the business rule. Chapter 9 covers cleanup, reflection in this chapter and Chapter 25 C ABI. Check each mechanism at its own boundary instead of stacking directives and guessing their meaning from one run.

### Suppress naming warnings in one source file

Write `#NoNamingCheck` on its own line when a source file needs to keep names that differ from the naming rules. A trailing line comment is allowed. The directive applies to the entire file. For example, the module name `legacy::OldName` can be retained in that file. Imported files and other warning rules retain their own settings. The editor uses the same compiler check.

### Suppress naming checks in source

This file keeps a legacy module name and still runs as a complete program.

<!-- verify-book -->
```lepus
#NoNamingCheck
module LegacyName;

void main() {
    println("legacy");
}
```

```text
legacy
```

## 23.9 Ownership in value parameters

In an ordinary named top-level function, put an ownership directive before the type of a value parameter. Each directive applies to the parameter it marks.

| Directive | Caller | Callee |
| --- | --- | --- |
| `@MoveOnly` | Hand over an existing value with `move`, or pass an owned temporary directly | Takes ownership of the argument |
| `@CopyOnly` | Provide a copyable value. Passing a direct `move` is an error | Gets an independent copy that it can modify |

### Copy, then move

`Parcel` is copyable. After calling `inspect`, the label in the original parcel is still `Lepus`. The expression `move parcel` hands it over to `send`. The original binding can no longer be read after the call.

<!-- verify-book -->
```lepus
struct Parcel {
    String label;
};

String inspect(@CopyOnly Parcel parcel) {
    parcel.label = parcel.label + " (copy)";
    return parcel.label;
}

void send(@MoveOnly Parcel parcel) {
    println("发送 {}", parcel.label);
}

void main() {
    Parcel parcel;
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

Writing `send(parcel)` produces a diagnostic asking for an explicit move or an owned temporary. A factory can pass its new parcel straight into `send(makeParcel())`. Writing `inspect(move parcel)` produces a diagnostic that `@CopyOnly` rejects the move argument.

### Where the directives apply

`@MoveOnly` accepts aggregates with concrete layouts and primitive scalars, including `Box<T>`, ordinary structs, and `int64`. `@CopyOnly` requires a copyable type. These parameters are required, and a function that declares one must be called directly. Use `T const&` or `T mut&` when you need a borrow.

### Summary

Operator directives limit replacement, and borrow declarations identify result sources. Check each against its body and call site instead of generalizing one output to every combination.

Use ordinary methods for business behavior and the smallest special mechanism when needed. Unsafe operations next also require explicit premises, with more proof obligations assigned to their author.

Next: [Chapter 24](24-unsafe.md).
