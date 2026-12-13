# Chapter 10 — C++ Variables: Identifiers

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_variables_identifiers.asp>
>
> **Learning objectives**
> - Follow C++ naming rules for variables.
> - Understand case sensitivity.
> - See that names do not exist at runtime.
> - Use `nm`, lldb, and Ghidra to show the difference between source names and
>   machine storage.

---

## Part A — The Lesson

An **identifier** is a name you give a variable, function, class, etc.

Rules:

- May contain letters, digits, and `_`.
- Must start with a letter or `_`.
- Are case-sensitive.
- Cannot be a C++ keyword.

Valid:

```cpp
int age;
int myAge;
int _count;
int student2;
```

Invalid:

```cpp
int 2age;      // starts with a digit
int my-age;    // hyphen
int class;     // keyword
```

### Good naming

Use names that explain the value:

```cpp
int studentAge = 20;     // better than int a = 20;
double accountBalance = 99.50;
bool isGameOver = false;
```

The compiler does not care, but humans do.

### Names are compile-time

At runtime, a variable is just an address or a register. The name exists only
in debug information (and only if you compiled with `-g`).

---

## Part B — Build and Run

Use `book/examples/ch09/multiple.cpp` with different names:

```cpp
#include <iostream>
using namespace std;

int main() {
    int firstNumber = 5, secondNumber = 6, total = 50;
    cout << firstNumber + secondNumber + total << endl;
    return 0;
}
```

Build and run:

```sh
cd book/examples/ch09
clang++ -g -O0 -o identifiers multiple.cpp
./identifiers
```

Output:

```
61
```

The machine code is the same as before; only the debug names changed.

---

## Part C — LLDB Hacking

With `-g`, lldb can show the source names:

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) frame variable
```

```
(int) firstNumber = 5
(int) secondNumber = 6
(int) total = 50
```

Now compile without debug info:

```sh
clang++ -g0 -O0 -o identifiers_nodebug multiple.cpp
```

Run lldb on it:

```
(lldb) frame variable
```

lldb has no names to show. The variables still exist in memory, but the
debugger cannot map them to source names.

### `nm`

```sh
nm identifiers_nodebug
```

You will see `_main` and library symbols, but no variable names. Local variable
names are not symbols.

---

## Part D — Ghidra Static Hacking

Import `identifiers_nodebug` into Ghidra:

- There is no `firstNumber`, `secondNumber`, or `total`.
- The decompiler shows `local_8`, `local_c`, etc.
- The Listing shows stack offsets, not names.

This is exactly what happens with stripped binaries: the names are gone, but
the data and instructions remain.

---

### Code-sign and run

Apple Silicon refuses to run a modified Mach-O until it is re-signed. After
exporting `identifiers-patched` from Ghidra, run:

```sh
cd book/examples/ch09
chmod +x identifiers-patched
codesign --remove-signature identifiers-patched
codesign -s - identifiers-patched
xattr -d com.apple.quarantine identifiers-patched 2>/dev/null
./identifiers-patched
```


## Key takeaways

- Identifiers follow naming rules and are case-sensitive.
- Names are for humans and debuggers.
- At runtime, variables are addresses/registers/stack slots.
- Stripping removes names, not behavior.

---

## Exercises

1. Rename `firstNumber` to `x` and rebuild. Does the assembly change?
2. Compile with `-g` and `-g0` and compare `frame variable` in lldb.
3. Use `nm` to show that local variable names are not symbols.
4. Explain why Ghidra shows `local_8` instead of your variable name.

---

**Next:** [Chapter 11 — C++ Variables: Constants](chapter-11-cpp-variables-constants.md)
