# Chapter 27 — C++ Operators: Precedence

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_operators_precedence.asp>
>
> **Learning objectives**
> - Understand operator precedence.
> - Use parentheses to control evaluation.
> - See constant folding of precedence expressions.
> - Patch a folded result in Ghidra and re-sign.

---

## Part A — The Lesson

Operators have precedence:

```
* / %      higher
+ -        lower
< <= > >=
== !=
&&
||
=          lowest
```

Example:

```cpp
int a = 2 + 3 * 4;     // 14, not 20
int b = (2 + 3) * 4;   // 20
```

`*` runs before `+` unless parentheses change the order.

Both expressions are constant, so the compiler folds them at compile time:

- `2 + 3 * 4` becomes `14`
- `(2 + 3) * 4` becomes `20`

There is no runtime arithmetic.

---

## Part B — Build and Run

Use `book/examples/ch27/precedence.cpp`:

```cpp
#include <iostream>
using namespace std;

int main() {
    int a = 2 + 3 * 4;
    int b = (2 + 3) * 4;
    cout << "a = " << a << endl;
    cout << "b = " << b << endl;
    return 0;
}
```

Build and run:

```sh
cd book/examples/ch27
clang++ -g -O0 -o precedence precedence.cpp
./precedence
```

Output:

```
a = 14
b = 20
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch27
lldb ./precedence
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) disassemble --name main
```

Look for:

```
0x100000500  mov  w8, #0xe      ; 14
0x100000504  stur w8, [x29, #-0x8]
0x100000508  mov  w8, #0x14     ; 20
0x10000050c  stur w8, [x29, #-0xc]
```

There is no `mul` or `add` for these expressions; they were folded.

Change `a` at runtime:

```
(lldb) expression a = 99
(lldb) continue
```

Quit:

```
(lldb) quit
```

---

## Part D — Ghidra Static Hacking

### Step 1: Launch Ghidra

```sh
~/ghidra-launch.sh
```

### Step 2: New project

1. **File → New Project → Non-Shared Project → Next**.
2. Directory `~/book`, name `ch27`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch27/precedence`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `precedence`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `a = `.
2. Follow the reference to `main`.

### Step 6: Patch `a`

1. Press `G` → `0x100000500`.
2. Right-click `mov w8, #0xe` (14).
3. **Patch Instruction** → `mov w8, #0xf` (15).
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch27/precedence-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch27
chmod +x precedence-patched
codesign --remove-signature precedence-patched
codesign -s - precedence-patched
xattr -d com.apple.quarantine precedence-patched 2>/dev/null
./precedence-patched
```

Output:

```
a = 15
b = 20
```

---

## Key takeaways

- Precedence determines the order of operations.
- Parentheses override precedence.
- Constant expressions are folded at compile time.
- Patching the folded constant changes the result.

---

## Exercises

1. Change the source to `2 * 3 + 4` and find the folded value.
2. Use parentheses to force `20` and confirm the constant.
3. Patch `b` from `20` to `21`.
4. Explain why there is no `mul` instruction for `2 + 3 * 4`.

---

**Next:** [Chapter 28 — C++ Type Conversion](chapter-28-cpp-type-conversion.md)
