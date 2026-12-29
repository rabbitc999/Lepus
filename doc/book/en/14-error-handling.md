# Chapter 14 Error Handling

<!-- LANGUAGE NAVIGATION -->
**English** · [简体中文](../14-错误处理.md)
<!-- END LANGUAGE NAVIGATION -->

> This release removes some standard-library modules and the big-number/reflection features used by this chapter. Treat the examples as design reference and adapt them to the kept modules in [the standard library overview](../../en/07-stdlib-overview.md) before running them on the current compiler.


Option represents presence or absence; Result represents success or failure. Keep these states distinct from legitimate zero or empty values.

## 14.1 A Missing Search Result

<!-- verify-book -->
```lepus
fn findFirst(List<int64> xs, int64 target) -> Option<int64> {
    for (int64 x in xs)
    {
        if (x == target)
        {
            return Value(x);
        }
    }
    return None;
}

fn main() {
    let mut xs : List<int64>;
    xs.push(3);
    xs.push(7);
    println("{}", findFirst(xs, 7).unwrap());
    println("{}", findFirst(xs, 9).unwrapOr(-1));
    match (findFirst(xs, 3))
    {
        Value(v) => { println("found = {}", v); }
        None => { println("no"); }
    }
}
```

```text
7
-1
found = 3
```

findFirst returns Value on a match and None after exhausting the list. main unwraps a known match, supplies a fallback for a missing value, and handles both cases with match. Unwrapping absence fails; it is not a presence test.

## 14.2 Carry Success Data and Failure Information

`std::core` defines a common error trait and a result alias. Both are available by their short names.

```lepus
trait Error {
    fn toString() -> String ;
};

type alias StdResult<T> = Result<T, Error>;
```

`Error` requires `toString()` to provide a displayable description. `MessageError` is the standard implementation for text diagnostics. `MessageError::from(text)` constructs an error that owns the supplied text. A struct implementing `Error` can carry additional data. Chapter 17 shows how to distinguish concrete errors.

<!-- verify-book -->
```lepus
fn checkedScore(int64 value) -> StdResult<int64> {
    if (value < 0 || value > 100)
    {
        return MessageError::from("invalid score");
    }
    return Ok(value);
}

fn addBonus(int64 value) -> StdResult<int64> {
    let mut score : int64 = checkedScore(value)?;
    return Ok(score + 5);
}

fn main() {
    match (addBonus(70))
    {
        Ok(score) => { println("{}", score); }
        Fail(error) => { println("{}", error.toString()); }
    }
    match (addBonus(-1))
    {
        Ok(score) => { println("{}", score); }
        Fail(error) => { println("{}", error.toString()); }
    }
}
```

```text
75
invalid score
```

`checkedScore` returns `Ok(value)` for scores from zero through one hundred. Otherwise it constructs a text error and returns it through the `Fail` payload.

main prints 75 for the valid input and invalid score for the rejected input. An error is not a successful score or a magic sentinel integer.

`StdResult<int64>` denotes the same type as `Result<int64, Error>`. The declared return type selects its unique matching Fail payload automatically, so the error object can be returned directly. Initialization, assignment and arguments with known target types follow the same rule, including Option and custom single-payload enum variants. Equal matches require an explicit variant: a String cannot choose between Ok and Fail in Result<String, String>. Keeping Ok on successful returns can still make the two paths easier to read.

## 14.3 Propagate When Computation Cannot Continue

checkedScore(value)? extracts an Ok payload or immediately returns Fail from addBonus. The latter path never adds five. Propagation neither repairs nor retries the operation; main decides how to display failure.

The enclosing return type must support the protocol. A void main cannot arbitrarily propagate Result. Option propagates absence through its own protocol. Early returns still perform established scope cleanup.

## 14.4 Recover Where a Decision Can Be Made

Libraries return Result so callers can retry, prompt or stop. Converting every file error into empty text would erase the difference between an empty file and a failed read. The log project attaches the path and lets its entry report failure. Concrete trait payloads and custom Try move to Chapters 17 and 18.

### Keep the parse failure branch

Valid and invalid inputs yield success and failure, respectively.

<!-- verify-book -->
```lepus
import std::json;

fn main() {
    println("{} {}", parse("42").isOk(), parse("{").isErr());
}
```

```text
1 1
```
