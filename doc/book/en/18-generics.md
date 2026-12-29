# Chapter 18 Generics

<!-- LANGUAGE NAVIGATION -->
**English** · [简体中文](../18-泛型.md)
<!-- END LANGUAGE NAVIGATION -->

> This release removes some standard-library modules and the big-number/reflection features used by this chapter. Treat the examples as design reference and adapt them to the kept modules in [the standard library overview](../../en/07-stdlib-overview.md) before running them on the current compiler.


An algorithm depending on a small set of operations can parameterize the varying types. Generics retain static checking while concrete types, constants and constraints determine valid instantiations.

Distinguish type parameters, integer constants, associated types and generic traits, then place control expressions inside generic functions. Explain each parameter's role and its effect on instantiated fields, methods and results.

Prefer omitting function type arguments when the arguments determine them. After importing `std::algorithms`, write `foldValue(items, 0, add)`; the list element type, initial value, and callback must be compatible. Type declarations still use `List<int64>`. Add explicit type arguments or a module qualifier when inference cannot determine a unique meaning.

## 18.1 Parameterize a repeated calculation

<!-- verify-book -->
```lepus
fn maxOf<T>(T a, T b) -> T {
    if (a > b)
    {
        return a;
    }
    return b;
}

fn main() {
    println("{}", maxOf(3, 9));
    println("{}", maxOf("apple", "pear"));
}
```

```text
9
pear
```

maxOf returns a when a>b and b otherwise. Calls infer int64 and String respectively. Each concrete type must support the comparison and return paths, yielding 9 and pear. A type parameter alone does not guarantee that every type supports >; constraints make requirements explicit.

## 18.2 Type and constant parameters

A fixed-capacity buffer varies in both element type and slot count. Writing a structure for every combination would repeat its fields and methods, so parameterize those varying parts.

Buffer uses T for its element type and an int64 constant N for its dimension. Both become concrete at use, but they have different roles. Observe them through the data shape and len result below.

<!-- verify-book -->
```lepus
struct Buffer<T, N: int64>
{
    T data[N]; }; impl Buffer<T, N> {
    fn len() -> int64 {
        return N;
    }
};
fn main() {
    let mut buffer : Buffer<int64, 4>;
    buffer.data[0] = 7;
    println("{} {}", buffer.len(), buffer.data[0]);
}
```

```text
4 7
```

Buffer's T is an element type parameter and N is an int64 constant parameter. N determines the shape of data[N], rather than being a freely mutable length field. Len returns that type-level capacity.

`Buffer<int64, 4>` supplies integer elements and four slots. Writing slot zero gives the output four and seven. Valid indices are zero through three; the returned length four is not the final index. Different N values affect the instantiated type and layout rather than acting like ordinary runtime assignments.

### Transparent type aliases

A module-level `type alias` gives a type another name. This example names `uint8` as `Byte` and gives `Block` defaults for its element type and capacity. `TextResult` fixes the error type of `Result` while leaving the success type for the caller to supply.

<!-- verify-book -->
```lepus
struct Buffer<T, N: int64>
{
    T data[N];
};

type alias Byte = uint8;
type alias Block<T = Byte, N: int64 = 4> = Buffer<T, N>;
type alias TextResult<T> = Result<T, String>;

fn main() {
    let mut block : Block;
    block.data[0] = 7;
    let mut same : Block<> = block;
    let mut direct : Buffer<uint8, 4> = same;
    println("{}", direct.data[0]);

    let mut numbers : Block<int64>;
    numbers.data[3] = 42;
    println("{}", numbers.data[3]);

    let mut result : TextResult<int64> = Fail("missing");
    match (result)
    {
        Ok(value) => { println("{}", value); }
        Fail(message) => { println("{}", message); }
    }
}
```

```text
7
42
missing
```

`let mut block : Block;` omits the angle brackets because both `T` and `N` have defaults. `Block`, `Block<>`, and `Buffer<uint8, 4>` denote the same type, so assignment between them works directly. `Block<int64>` supplies the element type and takes the default capacity of 4. `TextResult` requires its type argument, so the example uses `TextResult<int64>`. It expands to `Result<int64, String>`, with the usual `Ok` and `Fail` variants for construction and matching.

To use an alias across modules, you can qualify it with its module name. The target type and defaults resolve in the declaring module, while explicit arguments resolve in the module that uses the alias. An alias can refer to another alias as long as the chain is acyclic.

## 18.3 Express required capabilities

Generic code cannot assume every T supports addition, hashing or a particular field. State required behavior as constraints. Associated types describe dependent types such as a container element type.

<!-- verify-book -->
```lepus
trait Container
{
    type Item;
    fn get(int64 index) -> Item ;
};
struct Numbers { }
impl Container for Numbers {
    type Item = int64;
    fn get(int64 index) -> Item {
        return index + 10;
    }
}
fn first<C: Container>(C value) -> C.Item {
    return value.get(0);
}
fn main() {
    let mut numbers : Numbers;
    println("{}", first<Numbers>(numbers));
}
```

```text
10
```

Container declares an associated type Item, which each implementation defines. Numbers sets it to int64, and get returns index+10, making index zero produce ten.

First's `C: Container` constraint permits calling get. Its `C.Item` return type ties the result to that same implementation's associated type. Main selects Numbers explicitly, establishing an int64 result. An associated type is neither a string containing a type name nor a field that changes arbitrarily at runtime.

Compile-time metadata retains this relationship: Container as implemented by Numbers binds Item to int64, whereas Container's requirement alone is unbound. Chapter 22 shows how to test hasDefinition before generating code that depends on the concrete type.


The trait itself can be generic. Source<int64> specifies integer output, ScoreSource implements it, and the caller uses that trait.

<!-- verify-book -->
```lepus
trait Source<T>
{
    fn read() -> T ;
};
struct ScoreSource { }
impl Source<int64> for ScoreSource {
    fn read() -> int64 { return 42; }
}
fn printScore(Source<int64> source) {
    println("{}", source.read());
}
fn main() {
    let mut source : ScoreSource;
    printScore(source);
}
```

```text
42
```

Source<T> parameterizes read's result. ScoreSource implements the concrete trait Source<int64>, so its read must return int64. It returns a fixed 42 rather than reading a file or input.

PrintScore accepts a Source<int64> trait value, and main supplies a matching implementation. Trait dispatch calls read and prints 42. The trait type argument remains fixed: Source<String> is not thereby an interchangeable argument. The shared printing logic need not be duplicated for every concrete implementation.


## 18.4 Returns and control flow

Return types constrain every reachable path. Generic functions follow the same if, match and loop result rules as other functions. Pending inference does not justify missing returns.

<!-- verify-book -->
```lepus
fn fromLocal<T>(T value) -> T {
    return
    {
        let mut local : T = value;
        yield local;
    };
}

fn chooseValue<T>(bool first, T left, T right) -> T {
    return if (first)
    {
        let mut local : T = left;
        yield local;
    }
    else
    {
        yield right;
    };
}

fn main() {
    let mut word : String = "generic";
    let mut copied : String = fromLocal<String>(word);
    let mut number : int64 = chooseValue<int64>(false, 4, 9);
    println("{} {} {}", word, copied, number);
}
```

```text
generic generic 9
```

FromLocal uses T consistently for its parameter, local and result. Instantiating it as String subjects the whole path to string copy, move and cleanup rules. Local yields the block's result, which return passes outward. Word is later printed, so it cannot be invalidated early merely to produce a return value.

`chooseValue<int64>` receives false, skips the left arm and yields right, nine. Both word and copied therefore display generic, followed by nine. Generics reuse program structure while concrete types still govern checking inside every branch; template locals do not become untyped storage.


## 18.5 Instantiation and validation

Concrete instances give the backend type information but can increase compilation work and artifact size. Test the combinations the application uses; one scalar case does not establish behavior for owned values, references or resources. Chapter 22 covers macro type parameters and `res` inference.

### Where type arguments are resolved

Type names in generic code retain scope. This example deliberately declares a user type named String, then selects the standard string through its qualified name. They remain distinct types when passed to a generic function.

<!-- verify-book -->
```lepus
struct String
{
    int64 code;
}

fn echo<T>(T value) -> T {
    return value;
}

fn main() {
    let mut token : String;
    token.code = 7;
    let mut copied : String = echo<String>(token);
    let mut label : std::core::String = echo<std::core::String>("标签");
    println("{} {}", copied.code, label);
}
```

```text
7 标签
```

The first declaration creates the current module's String with one integer field. The bare name in `echo<String>` resolves at the call site, selecting that user type. The qualified name in the next call selects the standard string for both parameter and result.

Containers, tuples, references and function types preserve the source of their component types. Defaults resolve at the template definition: `MyBox<T = String>` keeps that module's String when a caller writes `MyBox<>`; explicit arguments still come from the caller. Qualify ambiguous names introduced by direct imports. Any remains reserved and cannot be redeclared this way.

### Derivation is checked for each concrete instance

A member macro in a generic type generates methods for each concrete instance. The compiler checks the fields after the type arguments are known.

<!-- verify-book -->
```lepus
import std::macro;

struct MyBox<T>
{
    T value;
    $std::macro::Clone<MyBox<T>>(clone);
}

fn main() {
    let mut number : MyBox<int64>;
    number.value = 7;
    let mut copiedNumber : MyBox<int64> = number.clone();
    println("{}", copiedNumber.value);

    let mut text : MyBox<String>;
    text.value = "kept";
    let mut copiedText : MyBox<String> = text.clone();
    text.value = "changed";
    println("{}", copiedText.value);
}
```

```text
7
kept
```

The first five lines define MyBox and request Clone. The field still has type T; at the first use it becomes int64, so copiedNumber.value is 7.

The second half selects String. The clone independently owns its text. Changing text.value leaves copiedText.value unchanged, so the second output remains kept. Ordinary copying, explicit cloning and resource transfer retain their usual rules.

A user-defined field type must provide the required Clone protocol. Deriving the outer template does not supply the inner requirement. Modules may each declare MyBox; each definition retains its own derivation and operator settings. Diagnostics and previews point back to the member macro call, and concrete instances are checked separately.
### Call the same template on two types

The calls infer integer and string types and preserve the respective result types.

<!-- verify-book -->
```lepus
fn identity<T>(T value) -> T {
    return value;
}
fn main() {
    println("{} {}", identity(42), identity("tea"));
}
```

```text
42 tea
```

### Summary

Type parameters choose types, constants can determine array shape, constraints permit operations and associated types connect implementation choices to results. These are distinct static relationships rather than interchangeable runtime data.

Instances retain copy, move, borrow and cleanup rules. Substitute the current arguments when diagnosing a template, then inspect the resulting path as ordinary code. Chapter 19 passes varying behavior as function values.

## 18.6 Named Factories in Generic Structs

<!-- verify-book -->
```lepus
struct Cell<T>
{
    T value; }; impl Cell<T> {
    static fn create(T value) -> Cell<T> {
        self.value = value;
        return self;
    }
};
fn main() {
    let boxed = Cell::create((int64)42);
    println("{}", boxed.value);
}
```

```text
42
```

Cell<T> uses T for both its field and factory argument. create writes self.value and returns self, producing an initialized owned result rather than a dangling reference. The int64 argument determines T. Read back 42 to verify initialization; a factory need not be named new.

## 18.7 Implementing a Propagation Protocol

<!-- verify-book -->
```lepus
enum Step {
    Value(int64 value), Empty;
}
impl Try<int64, NoneResidual> for Step {
    fn branch() -> TryBranch<int64, NoneResidual> {
        match (self)
        {
            Value(value) =>
            {
                return Continue(value);
            }
            Empty =>
            {
                return Break(None);
            }
        }
        panic("unreachable");
    }
}
fn addOne(Step step) -> Option<int64> {
    let mut value : int64 = step?;
    return Value(value + 1);
}
fn main() {
    match (addOne(Value(4))) {
        Value(next) => { println("{} {}", next, addOne(Empty).isNone()); }
        None => { println("no next value"); }
    }
}
```

```text
5 1
```

Step separates a usable integer from absence. branch maps its variants to Continue and Break under Try. addOne extracts 4 and returns Value(5), or propagates Empty into None without performing addition. main verifies both paths. The trait, success type and residual conversion must all agree.

Next: [Chapter 19](19-closures.md).
