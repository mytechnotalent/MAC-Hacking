# Chapter 22 — C++ Operators: Operators

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_operators.asp> (Operators)
>
> **Learning objectives**
> - Meet the five operator groups.
> - See operators become instructions.
> - Patch an `add` into a `sub` in Ghidra and re-sign.

---

## Part A — The Lesson

C++ operators fall into groups:

| Group | Examples |
|---|---|
| Arithmetic | `+` `-` `*` `/` `%` `++` `--` |
| Assignment | `=` `+=` `-=` `*=` `/=` `%=` |
| Comparison | `==` `!=` `>` `<` `>=` `<=` |
| Logical | `&&` `\|\|` `!` |
| Bitwise | `&` `\|` `^` `~` `<<` `>>` |

Operators combine values into expressions:

```cpp
int x = 10, y = 3;
cout << x + y;
cout << x * y;
cout << (x > y);
```

The compiler turns each operator into instructions.

---

## Part B — Build and Run

Use `book/examples/ch22/operators.cpp`:

```cpp
#include <iostream>
using namespace std;

int main() {
    int x = 10, y = 3;
    cout << "x + y = " << x + y << endl;
    cout << "x - y = " << x - y << endl;
    cout << "x * y = " << x * y << endl;
    cout << "x / y = " << x / y << endl;
    cout << "x % y = " << x % y << endl;
    return 0;
}
```

Build and run:

```sh
cd book/examples/ch22
clang++ -g -O0 -o operators operators.cpp
./operators
```

Output:

```
x + y = 13
x - y = 7
x * y = 30
x / y = 3
x % y = 1
```

---

## Part C — LLDB Hacking

### Step 1: Start lldb

```sh
cd book/examples/ch22
lldb ./operators
```

### Step 2: Break at `main`

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
```

### Step 3: Disassemble

```
(lldb) disassemble --name main
```

Look for:

```
ldur w8, [x29, #-0x8]   ; x
ldur w9, [x29, #-0xc]   ; y
add  w1, w8, w9         ; x + y
subs w1, w8, w9         ; x - y
mul  w1, w8, w9         ; x * y
sdiv w1, w8, w9         ; x / y
sdiv w9, w8, w10        ; x % y
mul  w9, w9, w10
subs w1, w8, w9
```

### Step 4: Change values at runtime

```
(lldb) expression x = 100
(lldb) expression y = 5
(lldb) continue
```

Output changes to `105`, `95`, `500`, `20`, `0`.

### Step 5: Quit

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
2. Directory `~/book`, name `ch22`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch22/operators`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `operators`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `x + y`.
2. Follow the reference to `main`.

### Step 6: Patch `add` to `sub`

1. Press `G` → `0x10000052c`.
2. Right-click `add w1, w8, w9`.
3. **Patch Instruction** → `sub w1, w8, w9`.
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch22/operators-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch22
chmod +x operators-patched
codesign --remove-signature operators-patched
codesign -s - operators-patched
xattr -d com.apple.quarantine operators-patched 2>/dev/null
./operators-patched
```

Output:

```
x + y = 7
x - y = 7
...
```

The label says `x + y`, but the code subtracts. Instructions do not lie; labels
can.

---

## Key takeaways

- Operators are instructions.
- The same source label can remain while the operation changes.
- Patching one instruction changes one operator.
- Re-sign every patched binary.

---

## Exercises

1. Patch `mul` to `add` and predict the output.
2. Patch `subs` to `adds` for `x - y`.
3. Find `%` and explain its three instructions.
4. Why does `/` use `sdiv` for signed integers?

---

**Next:** [Chapter 23 — C++ Operators: Arithmetic](chapter-23-cpp-operators-arithmetic.md)
