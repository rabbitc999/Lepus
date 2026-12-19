# Chapter 2 A Guessing Game

<!-- LANGUAGE NAVIGATION -->
**English** · [简体中文](../02-猜数字.md)
<!-- END LANGUAGE NAVIGATION -->

Let us write a program that answers a guess. It holds the number 42 and responds with too small, too large, or found. A fixed answer makes it possible to compare the same inputs on every run.

## 2.1 Compare once

Place these statements in main:

```lepus
let mut answer : int64 = 42;
let mut guess : int64 = 30;
println("{}", guess < answer);
```

The first two lines store the answer and guess. The comparison produces a bool; the default formatter prints the true result as 1. Change 30 to 60 and it prints 0.

## 2.2 Choose a message

Replace the print with:

```lepus
if (guess < answer)
{
    println("small");
}
else
{
    println("not small");
}
```

if evaluates its condition and executes the first body when true. Otherwise it executes the else body. Only one branch runs. Parentheses around the condition are optional: `if guess < answer` is equivalent to the `if (guess < answer)` written above. This version still combines larger and equal guesses, so we will add another comparison and repeat the process.

## 2.3 Read a guess each round

Save the complete program as guess.lep. Enter 30, 60, and 42 on separate lines. The expected output excludes the terminal's input echo.

<!-- verify-book-input: "30\n60\n42\n" -->
```lepus
fn main() {
    let mut answer : int64 = 42;
    loop
    {
        let mut guess : int64 = inputInt();
        if (guess < answer)
        {
            println("small");
        }
        elif (guess > answer)
        {
            println("large");
        }
        else
        {
            println("found");
            break;
        }
    }
}
```

```text
small
large
found
```

The first section enters main and sets answer once, outside the loop. int64 is the integer type used here; Chapter 3 examines types in more detail.

The second section starts at `loop`. Its body repeats while the condition is true. Each round calls inputInt to obtain a new guess, because the read is inside the loop.

The third section chooses a response. Input 30 takes the smaller branch. Input 60 reaches elif only after the first condition fails. Input 42 satisfies neither comparison and reaches else. There, println runs before break exits the loop. Without break the program keeps waiting. `else if` is another spelling of `elif`.

## 2.4 Count the guesses

A counter must remember previous rounds, so declare it outside the loop, increment after reading, and print it when the guess is correct. Declaring it inside the loop resets it each time.

This first version assumes valid integer input. Chapter 14 handles invalid input and end-of-input as errors rather than incorrect guesses. For now, test all three normal paths.

### Isolate the hint branch

Fix the target and guess to check the comparison.

<!-- verify-book -->
```lepus
fn main() {
    let mut target : int64 = 7;
    let mut guess : int64 = 5;
    if (guess < target) {
        println("too low");
    }
}
```

```text
too low
```
