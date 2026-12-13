# Chapter 3 — C++ Syntax: Statements

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_syntax.asp> (Statements)
>
> **Learning objectives**
> - Understand what a statement is.
> - Write multiple statements and see them become instructions.
> - Recognize declaration, assignment, and output statements in assembly.
> - Patch an arithmetic statement in Ghidra.

---

## Part A — The Lesson

A **statement** is a complete instruction to the compiler. Most statements end
with a semicolon.

```cpp
int x = 5;      // declaration + initialization
x = x + 1;      // assignment
cout << x;      // output
return 0;       // return
```

### Multiple statements

You can write one statement per line, or several on one line:

```cpp
int x = 5; x = x + 1; cout << x;
```

The compiler handles them in order.

### Statements vs. expressions

An expression produces a value (`x + 1`). A statement is a complete action
(`x = x + 1;`). A semicolon turns an expression into an expression statement.

### Blocks

A block `{ ... }` contains zero or more statements. It does not need a
semicolon after the closing brace when it is a function body or control-flow
body.

---

## Part B — Build and Run

Use `book/examples/ch03/statements.cpp`:

```cpp
#include <iostream>
using namespace std;

int main() {
    int x = 5;
    x = x + 1;
    cout << x << endl;
    return 0;
}
```

Build and run:

```sh
cd book/examples/ch03
clang++ -g -O0 -o statements statements.cpp
./statements
```

Output:

```
6
```

---

## Part C — LLDB Hacking

```sh
lldb ./statements
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) disassemble --name main
```

Key instructions:

```
0x1000004b0  mov    w8, #0x5        ; int x = 5
0x1000004b4  str    w8, [sp, #0x8]
0x1000004b8  ldr    w8, [sp, #0x8]  ; x = x + 1
0x1000004bc  add    w8, w8, #0x1
0x1000004c0  str    w8, [sp, #0x8]
0x1000004c4  ldr    w1, [sp, #0x8]  ; cout << x
0x1000004c8  ...
0x1000004d0  bl     operator<<(int)
```

Each source statement maps to a small group of instructions:

- `int x = 5;` → `mov` + `str`
- `x = x + 1;` → `ldr` + `add` + `str`
- `cout << x;` → `ldr` + `bl`

### Step through

```
(lldb) next
(lldb) next
(lldb) register read w8
(lldb) next
(lldb) register read w8
```

You can watch `w8` go from `5` to `6`.

---

## Part D — Ghidra Static Hacking

1. Import `statements` into Ghidra and analyze.
2. Find `main` (it is tiny; use the Symbol Tree or the entry point).
3. The decompiler shows:

   ```c
   int main(void) {
       int x = 5;
       x = x + 1;
       std::operator<<(std::cout, x);
       return 0;
   }
   ```

### Patch: turn `+1` into `-1`

At `0x1000004bc` the instruction is:

```asm
add w8, w8, #0x1
```

Patch it to:

```asm
sub w8, w8, #0x1
```

Export as **Original File** → `statements-patched`, re-sign, run:

```sh
./statements-patched
```

Output:

```
4
```

The statement still runs, but the arithmetic changed.

---

### Code-sign and run

Apple Silicon refuses to run a modified Mach-O until it is re-signed. After
exporting `statements-patched` from Ghidra, run:

```sh
cd book/examples/ch03
chmod +x statements-patched
codesign --remove-signature statements-patched
codesign -s - statements-patched
xattr -d com.apple.quarantine statements-patched 2>/dev/null
./statements-patched
```


## Key takeaways

- A statement is one complete action; `;` ends most statements.
- Each statement becomes a short sequence of instructions.
- Blocks group statements; they do not emit code themselves.
- Patching one instruction changes one statement.

---

## Exercises

1. Add `x = x * 2;` and find the `mul` instruction in lldb.
2. Change `int x = 5;` to `int x = 50;` and observe the `mov` immediate.
3. Patch `add` to `mul` in Ghidra and predict the output.
4. Explain why `x = x + 1;` needs three instructions (`ldr`, `add`, `str`).

---

**Next:** [Chapter 4 — C++ Output: Print Text](chapter-04-cpp-output-print-text.md)
