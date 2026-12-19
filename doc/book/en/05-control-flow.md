# Chapter 5 Control flow

<!-- LANGUAGE NAVIGATION -->
**English** · [简体中文](../05-控制流.md)
<!-- END LANGUAGE NAVIGATION -->

Results depend on which statements execute, in what order and how often. Control flow selects branches, repeats operations and exits structures. This chapter connects each decision to concrete state changes.

Begin with if-produced values, then range accumulation, loop results and nested exits. Track both variable values and nesting depth, especially the distinct scopes affected by yield, break, continue and return.

## 5.1 Begin with a classification

<!-- verify-book -->
```lepus
fn classify(int64 value) -> String {
    if value < 0
    {
        return "负数";
    }
    elif value == 0
    {
        return "零";
    }
    else
    {
        return "正数";
    }
}

fn main() {
    println("{} {} {}", classify(-3), classify(0), classify(8));
}
```

```text
负数 零 正数
```

The parentheses around an `if` or `elif` condition are optional. Both `if x == 0 { ... }` and `if (x == 0) { ... }` work. classify returns at the first matching branch. main calls it for -3, 0 and 8, producing one string each. Change the final input to zero before moving on to expression-valued branches.

## 5.2 Conditional chains and expressions

Begin with selecting a boolean based on whether p is odd. An if can choose a result on an assignment's right-hand side as well as choose statements. Both result sources then appear in one expression instead of separate later assignments.

Conditions produce bool and result arms supply compatible types. If, elif and else are tried in order, stopping after a match; else if is equivalent to elif. The example first uses final expressions, then yield after local steps.

Parentheses around a condition are optional. `if (p % 2 == 1)` and `if p % 2 == 1` are the same test, with the condition ending at the opening brace of the branch; the same holds for elif, else if, while and for-in. `loop` has no condition and never used parentheses. The three-part `for (init; cond; step)` keeps its parentheses, which delimit the three clauses.

<!-- verify-book -->
```lepus
fn main() {
    let mut p : int32 = 5;
    let mut odd : bool = if p % 2 == 1
    {
        true
    }
    else
    {
        false
    };
    let mut category : int32 = if (p % 3 == 1)
    {
        1
    }
    elif (p % 3 == 2)
    {
        2
    }
    else
    {
        3
    };
    odd = if (p % 2 == 0)
    {
        false
    }
    else
    {
        let mut value : bool = true;
        yield value;
    };
    println("{} {}", odd, category);
}
```

```text
1 2
```

P is 5, so its remainder modulo two is one and the first if produces true for odd. For category, the remainder modulo three is two: the first condition fails, elif succeeds and supplies 2. The else branch does not execute.

The later assignment to odd tests evenness, fails and enters else. That block declares a local value and explicitly yields it. Earlier branches use a final expression; this block uses statements followed by yield. Odd ends true either way. Boolean formatting here displays true as 1, giving `1 2`. Branch results must still have compatible types.


## 5.3 Loops and ranges

For-in traverses a range or iterator protocol. `a..b` excludes its upper bound, while `a..=b` includes it. While tests before each iteration; loop relies on exits in its body. Define endpoints and state updates before counting iterations.

<!-- verify-book -->
```lepus
fn main() {
    let mut total : int64 = 0;
    for (int64 k in 0..5)
    {
        total = total + k;
    }
    println("{}", total);
}
```

```text
10
```

Total is initialized outside the loop so every iteration updates the same accumulator. `0..5` yields 0, 1, 2, 3 and 4, excluding five. Each yielded value is added to total.

The successive totals are 0, 1, 3, 6 and 10. Println runs once after iteration, not once per element. Moving the declaration inside would reset the accumulator each time. Whether an interval includes its upper endpoint comes from the API contract rather than an informal reading of “to five.”

Intervals also serve as boolean tests: `x in (a,b)` is equivalent to `a < x && x < b`, and `x in (a,=b)`, `x in (=a,b)`, `x in (=a,=b)` use a leading `=` on an endpoint to include it. The left side is evaluated once; the test fits directly into if and while conditions, assertions and match guards. See the syntax quick reference in appendix C.


### C-style for and standalone loop

Use a three-part for when initialization, condition, and update belong together. The initializer may declare loop-local variables without changing an outer variable of the same name. Continue executes the update before checking the next condition. Each part may be omitted; an empty condition means true. Initialization and update expressions may be comma-separated and execute left to right.

<!-- verify-book -->
```lepus
fn main() {
    let mut i : int64 = 99;
    let mut total : int64 = 0;
    for (int64 i = 0; i < 5; i++) {
        if (i == 2) { continue; }
        total += i;
    } else { assert(i == 5); }
    for (let last in 1..4) {} else { assert(last == 3); }
    for (let empty in 0..0) {} else { assert(empty == 0); }
    let mut rounds : int64 = 0;
    loop {
        rounds++;
        if (rounds == 2) { break; }
    }
    println("{} {} {}", total, i, rounds);
}
```

```text
8 99 2
```

The loop skips i equal to 2 and adds 0, 1, 3 and 4, producing 8. Its local i leaves the outer 99 unchanged. A standalone loop needs no semicolon. A loop expression used in initialization, assignment, or return still follows its enclosing statement terminator. Keeping the counter in for avoids an extra standalone scope block.

Both for forms may have else, and their loop variables remain in scope through that branch. C-style for exposes the final initialized state; for-in exposes the last value or its ordinary default on empty input. Copyable borrowed iterator elements are saved independently before the next iterator call can invalidate them. Handle noncopyable borrowed elements inside the body; references without a valid origin cannot be read on empty paths. Plain break enters the fallback, while value-producing yield delivers its result and skips the fallback.

## 5.4 Obtain a result from a loop

A value-producing loop uses yield. An else branch handles completion without such a result. A valueless loop cannot serve as an integer expression. The example covers both a found value and a no-match path.

<!-- verify-book -->
```lepus
fn main() {
    let mut found : int64 = for (int64 value in 0..10)
    {
        if (value > 5)
        {
            yield value;
        }
    }
    else
    {
        yield -1;
    };
    let mut label : String = while (false)
    {
        "运行"
    }
    else
    {
        "结束"
    };
    println("{} {}", found, label);
}
```

```text
6 结束
```

The first for appears on an assignment's right-hand side. It examines zero through nine; the first value greater than five is six. Yield supplies six as the for expression's result and ends the search. Else supplies minus one only when the body has not produced a result.

The while condition is false immediately, so its body never supplies `运行`. Else supplies its own string, `结束`, instead. The program prints `6 结束`. Here loop else completes the path that produced no body result; its execution should be understood from loop-expression semantics, not guessed from an ordinary if.


## 5.5 Exit levels and cleanup

Continue advances an iteration and break exits a loop. Label a loop and use `break label;` to exit it; a value exit needs a receiver. Leaving scopes triggers cleanup, covered in Chapter 9.

Increment and compound assignment mutate their target. Split dependent reads and writes into ordered statements.

<!-- verify-book -->
```lepus
fn main() {
    let mut visited : int64 = 0;
    outer: loop
    {
        loop
        {
            visited++;
            break outer;
        }
        visited += 100;
    }

    let mut total : int64 = 0;
    let mut values : List<int64>;
    values.push(2);
    values.push(4);
    values.push(6);
    for (item in values)
    {
        total += item;
    }
    println("{} {}", visited, total);
}
```

```text
1 12
```

Visited begins at zero. The inner loop increments it to one. The statement `break outer;` exits the labeled outer loop, skipping its addition of 100.

The second part builds a list containing two, four and six, then adds each item to total to obtain twelve. The output combines independent results: exit scope explains visited equal to one, and container iteration explains total equal to twelve. Trace both state updates and the nesting boundaries crossed by exits.


### Skip one iteration

After skipping a negative value, the loop still processes later elements.

<!-- verify-book -->
```lepus
fn main() {
    let mut total : int64 = 0;
    for (value in -1..3) {
        if (value < 0) {
            continue;
        }
        total += value;
    }
    println("{}", total);
}
```

```text
3
```

### Summary

Ask when the condition is tested, where state changes and where each exit leads. For value-producing structures also ask whether every reachable path supplies a compatible result. This separates missing updates, endpoint mistakes and missing-result paths.

Exits also leave scopes. Chapter 9 adds cleanup actions to these same paths once their control flow is clear.

Next: [Chapter 6](06-structs.md).
