# Chapter 19 Function Values and Closures

<!-- LANGUAGE NAVIGATION -->
**English** · [简体中文](../19-函数值与闭包.md)
<!-- END LANGUAGE NAVIGATION -->

Pass a predicate to separate traversal from selection. A closure also retains the environment needed by that behavior.

## 19.1 Pass a Predicate

<!-- verify-book -->
```lepus
fn filter(List<int64> xs, bool fn(int64) keep) -> List<int64> {
    let mut out : List<int64>;
    for (int64 x in xs)
    {
        if (keep(x))
        {
            out.push(x);
        }
    }
    return out;
}

fn main() {
    let mut xs : List<int64>;
    xs.push(3);
    xs.push(8);
    xs.push(15);
    xs.push(42);
    let mut evens : List<int64> = filter(xs, fn(int64 x)
    {
        x % 2 == 0
    });
    let mut big : List<int64> = filter(xs, fn(int64 x)
    {
        x > 10
    });
    println("{} {}", evens[0], evens[1]);
    println("{}", big.len());
}
```

```text
8 42
2
```

filter accepts a list and a bool fn(int64) predicate. Its loop calls keep and collects matching values. main supplies an even-number predicate, then a greater-than-ten predicate, producing 8 and 42, then length 2. Constructing the anonymous function does not execute the traversal.

## 19.2 Four Capture Modes

| Form | Stored relationship | Updates | Source afterward |
| --- | --- | --- | --- |
| fn const or plain fn | Read-only reference | Cannot write through capture | Must remain alive; later values are visible |
| fn mut | Mutable reference | Writes the source | Shares the same source |
| fn copy | Owned copy | Updates independent state | Original remains usable |
| fn move | Transferred value | Updates owned state | Original binding is unusable |

Copying a reference copies the reference, not its target, and does not extend target lifetime.

## 19.3 const Reads the Source

<!-- verify-book -->
```lepus
fn main() {
    let mut n : int64 = 1;
    let read = fn () -> int64 { n };
    let explicitRead = fn const () -> int64 { n };
    n = 2;
    println("{} {}", read(), explicitRead());
}
```

```text
2 2
```

Both closures borrow n read-only. After n becomes 2, both read 2. const restricts writing; it is not a snapshot. A closure cannot outlive a borrowed source.

## 19.4 mut Writes Back

<!-- verify-book -->
```lepus
fn main() {
    let mut n : int64 = 1;
    let tick = fn mut (int64 step) -> int64 {
        n += step;
        return n;
    };
    println("{}", tick(3));
    println("{}", n);
}
```

```text
4
4
```

tick borrows n mutably. Its call adds the parameter 3 to the source 1, stores 4 and returns it. Reading n afterward also produces 4. The body executes on invocation, not construction. Borrow checks still apply, and copying a borrowing closure does not duplicate n.

## 19.5 copy Retains Independent State

<!-- verify-book -->
```lepus
fn main() {
    let mut n : int64 = 5;
    let counter = fn copy (int64 step) -> int64 {
        n += step;
        return n;
    };
    n = 100;
    println("{} {}", counter(2), n);
    let second = counter;
    println("{} {}", second(3), counter(1));
}
```

```text
7 100
10 8
```

counter captures 5 before the caller changes n to 100. Its first call advances its own state to 7. second then copies that current environment: it advances to 10 independently, while counter advances to 8. Calls do not recopy the original initial value.

Strings and collections follow their copy rules. Closures containing noncopyable resources cannot freely be copied. References inside an owned environment retain their lifetime requirements.

## 19.6 move Transfers Ownership

<!-- verify-book -->
```lepus
fn main() {
    let mut text : String = "inside";
    let take = fn move () -> String {
        text += "!";
        return text;
    };
    let mut text : String = "outside";
    println("{} {}", take(), text);
    println("{}", take());
}
```

```text
inside! outside
inside!!
```

take owns the original string and appends a marker on every call. The new String text declaration creates a distinct binding containing outside. Merely assigning to the moved original would be rejected.

Move capture can transfer noncopyable resources into the environment. Their lifetime follows that owner. Borrowing closures cannot access a moved or destroyed source; their last use may precede the move if analysis permits.

### Counterexample: moving and then capturing the same value with mut

Creating owned transfers text into its environment. Creating writer then attempts to borrow the original binding mutably, so the borrow checker rejects the program. The diagnostic excerpt below uses the compiler’s Chinese language setting.

<!-- verify-book-error: check -->
```lepus
fn main() {
    let mut text : String = "ready";
    let owned = fn move () -> String {
        return text;
    };
    println("{}", owned());
    let writer = fn mut () -> String {
        text += "!";
        return text;
    };
    println("{}", writer());
}
```

```text
[LEP1205] 借用来源已移动或销毁，不能继续访问
```

### Counterexample: returning a mut closure that borrows a local

The closure next mutably borrows total. The factory’s local total expires on return, so the caller cannot receive that closure. Move total into the closure environment to give it independent state. The diagnostic excerpt below uses the compiler’s Chinese language setting.

<!-- verify-book-error: check -->
```lepus
fn bad() -> (int64 fn()) {
    let mut total : int64 = 0;
    let next = fn mut () -> int64 {
        total += 1;
        return total;
    };
    return next;
}
fn main() {}
```

```text
[LEP1204] 返回值中的引用不能超过局部来源的生命周期
```

## 19.7 Per-Variable Capture Lists

<!-- verify-book -->
```lepus
fn main() {
    let mut a : int64 = 2;
    let mut b : int64 = 3;
    let mut c : int64 = 4;
    let mut d : int64 = 5;
    let mixed = fn [copy a, mut b, const c, move d] (int64 step) -> int64 {
        a += step;
        b += step;
        d += step;
        return a + b + c + d;
    };
    a = 100;
    c = 10;
    let mut d : int64 = 200;
    println("{}", mixed(1));
    println("{} {} {} {}", a, b, c, d);
}
```

```text
23
100 4 10 200
```

a is copied, b mutably borrowed, c read-only borrowed and d moved. After construction, changing external a does not change its snapshot; changing c remains visible; redeclaring d creates a new binding.

The call uses internal a=3, source b=4, source c=10 and internal d=6, yielding 23. External output remains 100, 4, 10, 200.

Other locals used by the closure default to `&const`. One mode after the list can set a different default. For example, `fn [mut b] copy(int64 step)` mutably borrows b and copies the other captures. The example above can also use `fn copy[a] mut[b] const[c] move[d](int64 step)`. Generic closures place the list after their type parameters, as in `fn<T> [mut b] copy(T step)`.

The compiler rejects duplicate names, unknown names, and names that match a parameter. Explicit entries capture variables even when the body does not use them. Array and resource rules still apply.

## 19.8 Return Closures with Valid Environments

<!-- verify-book -->
```lepus
fn makeNamedCounter() -> (int64 fn()) {
    let mut current : int64 = 0;
    fn next() move -> int64 {
        current++;
        return current;
    }
    return next;
}

fn main() {
    let mut base : int64 = 10;
    fn read() -> int64 {
        return base;
    }
    fn increment() mut -> int64 {
        base++;
        return base;
    }
    fn isolated() copy -> int64 {
        base += 100;
        return base;
    }
    let mut initial : int64 = read();
    let mut changed : int64 = increment();
    let mut snapshot : int64 = isolated();
    println("{} {} {} {}", initial, changed, snapshot, base);

    let counter = makeNamedCounter();
    let mut first : int64 = counter();
    let mut second : int64 = counter();
    println("{} {}", first, second);

    fn callback(int64 value) -> int64 ;
    callback = fn (int64 value) -> int64 {
        return value + 1;
    };
    println("{}", callback(5));
}
```

```text
10 11 110 11
1 2
6
```

makeNamedCounter moves its local current into the returned next function. In main, read borrows base, increment writes it through mut and isolated owns a copy. Named-function suffixes express the same capture relationships as anonymous-function prefixes. Owned environments can still contain references whose targets must survive.

## 19.9 Composition and Recursion

<!-- verify-book -->
```lepus
fn compose<T>(T fn(T) a, T fn(T) b) -> (T fn(T)) {
    return fn copy(T x)
    {
        a(b(x))
    };
}

fn increment(int64 value) -> int64 {
    return value + 1;
}

fn twice(int64 value) -> int64 {
    return value * 2;
}

fn main() {
    let combined = compose(increment, twice);
    println("{}", combined(6));
}
```

```text
13
```

compose returns a function and copies a and b so its environment survives the call. combined(6) executes twice first, then increment, yielding 13.

<!-- verify-book -->
```lepus
fn main() {
    int64 fn(int64) fac;
    fac = fn(x)
    {
        if (x >= 1)
        {
            fac(x - 1) * x
        }
        else
        {
            1
        }
    };
    println("fac(3)={}", fac(3));
}
```

```text
fac(3)=6
```

Declare fac before assigning the recursive body. Arguments decrease to zero, whose branch supplies 1, then multiplication yields 6. This example covers small nonnegative inputs, not overflow or excessive recursion.

## 19.10 Generic and Named Function Forms

let identity = fn<T>(T value) { value }; supports inferred or explicit type arguments. Specializations are selected at compile time, sharing one captured state across typed calls. Copying the closure applies its environment copy rules.

Named functions support leading result types or fn name(...) -> Type. Consult Appendix C for deeply nested signatures. Environment construction, copying and indirect calls have costs; use the supported host function-value protocol rather than casting a closure into a machine function pointer.

### Pass a function as an argument

The parameter states a function signature and accepts an ordinary function of that signature.

<!-- verify-book -->
```lepus
fn twice(int64 n) -> int64 {
    return n * 2;
}
fn apply(int64 fn(int64) action, int64 n) -> int64 {
    return action(n);
}
fn main() {
    println("{}", apply(twice, 21));
}
```

```text
42
```
