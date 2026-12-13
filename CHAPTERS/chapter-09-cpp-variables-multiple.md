# Chapter 9 — C++ Variables: Multiple Variables

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_variables_multiple.asp>
>
> **Learning objectives**
> - Declare several variables in one statement.
> - See each variable get its own stack slot.
> - Understand that `int x, y, z;` is three separate variables.
> - Patch one of several initializers.

---

## Part A — The Lesson

You can declare multiple variables of the same type on one line:

```cpp
int x = 5, y = 6, z = 50;
cout << x + y + z;
```

This is exactly the same as:

```cpp
int x = 5;
int y = 6;
int z = 50;
```

You can also declare without initial values:

```cpp
int x, y, z;
x = 5;
y = 6;
z = 50;
```

Each name is a separate variable with its own storage.

---

## Part B — Build and Run

Use `book/examples/ch09/multiple.cpp`:

```cpp
#include <iostream>
using namespace std;

int main() {
    int x = 5, y = 6, z = 50;
    cout << x + y + z << endl;
    return 0;
}
```

Build and run:

```sh
cd book/examples/ch09
clang++ -g -O0 -o multiple multiple.cpp
./multiple
```

Output:

```
61
```

---

## Part C — LLDB Hacking

```sh
lldb ./multiple
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) disassemble --name main
```

You should see three nearby constants:

```
mov w8, #0x5
str w8, [sp, ...]
mov w8, #0x6
str w8, [sp, ...]
mov w8, #0x32        ; 50
str w8, [sp, ...]
```

Then the addition:

```
ldr w8, [sp, ...]    ; x
ldr w9, [sp, ...]    ; y
add w8, w8, w9       ; x + y
ldr w9, [sp, ...]    ; z
add w0, w8, w9       ; (x + y) + z
```

Each name has its own stack slot, even though they were declared on one line.

### Change one variable

```
(lldb) expression x = 100
(lldb) continue
```

Output:

```
156
```

---

## Part D — Ghidra Static Hacking

1. Import `multiple`, analyze.
2. Find `main`.
3. The decompiler shows something like:

   ```c
   int x = 5;
   int y = 6;
   int z = 0x32;
   std::operator<<(std::cout, (x + y) + z);
   ```

### Patch `z`

Find `mov w8, #0x32` (50) and patch it to `mov w8, #0x64` (100).

Export, re-sign, run:

```sh
./multiple-patched
```

Output:

```
111
```

---

### Code-sign and run

Apple Silicon refuses to run a modified Mach-O until it is re-signed. After
exporting `multiple-patched` from Ghidra, run:

```sh
cd book/examples/ch09
chmod +x multiple-patched
codesign --remove-signature multiple-patched
codesign -s - multiple-patched
xattr -d com.apple.quarantine multiple-patched 2>/dev/null
./multiple-patched
```


## Key takeaways

- `int x = 5, y = 6, z = 50;` creates three separate variables.
- Each gets its own stack slot.
- The compiler keeps them separate even on one source line.
- Patching one initializer affects only that variable.

---

## Exercises

1. Declare `int a, b, c;` and assign values later. Find the assignments.
2. Change `y` to `60` at runtime and predict the output.
3. Patch `x` instead of `z` and verify the new sum.
4. Explain why `x + y + z` needs two `add` instructions.

---

**Next:** [Chapter 10 — C++ Variables: Identifiers](chapter-10-cpp-variables-identifiers.md)
