# Chapter 2 — C++ Syntax: Syntax

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_syntax.asp> (Syntax)
>
> **Learning objectives**
> - Read the structure of a C++ program.
> - Understand `#include`, `using namespace`, `main`, braces, and semicolons.
> - Know that C++ is case-sensitive and mostly whitespace-insensitive.
> - See how a program’s syntax becomes machine instructions.

---

## Part A — The Lesson

A minimal C++ program has this shape:

```cpp
#include <iostream>
using namespace std;

int main() {
    cout << "Age: " << 25 << endl;
    return 0;
}
```

| Part | Meaning |
|---|---|
| `#include <iostream>` | Preprocessor directive: include the input/output library. |
| `using namespace std;` | Let us write `cout` instead of `std::cout`. |
| `int main()` | The entry point. It returns an `int`. |
| `{` … `}` | A block that contains the function body. |
| `cout << ...;` | A statement. |
| `;` | Ends a statement. |
| `return 0;` | Returns success to the operating system. |

### Case sensitivity

C++ is case-sensitive:

```cpp
int age = 25;
int Age = 30;   // a different variable
```

`main` is not `Main`. `cout` is not `Cout`.

### Whitespace

Spaces, tabs, and newlines do not matter except to separate tokens:

```cpp
int age=25; cout<<age;
```

is the same as:

```cpp
int age = 25;
cout << age;
```

### Blocks

Braces group statements and create scope:

```cpp
{
    int x = 5;
}
```

The block itself produces no machine code; it only affects name visibility and
stack allocation.

---

## Part B — Build and Run

Use `book/examples/ch02/syntax.cpp`:

```cpp
#include <iostream>
using namespace std;

int main() {
    int age = 25;
    cout << "Age: " << age << endl;

    {
        int inner = 42;
        cout << "Inner: " << inner << endl;
    }

    return 0;
}
```

Build and run:

```sh
cd book/examples/ch02
clang++ -g -O0 -o syntax syntax.cpp
./syntax
```

Output:

```
Age: 25
Inner: 42
```

---

## Part C — LLDB Hacking

```sh
lldb ./syntax
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) disassemble --name main
```

Key instructions:

```
0x1000004f4  mov    w8, #0x0        ; return value slot
0x1000004f8  str    w8, [sp, #0x10]
0x100000500  mov    w8, #0x19       ; age = 25
0x100000504  stur   w8, [x29, #-0x8]
...
0x10000053c  mov    w8, #0x2a       ; inner = 42
0x100000540  stur   w8, [x29, #-0xc]
```

- The `{ }` block emits no instructions.
- Each statement becomes one or more instructions.
- The semicolon does not appear in the binary; it only separated statements for
  the compiler.

---

## Part D — Ghidra Static Hacking

1. Import `syntax` into Ghidra and analyze.
2. **Window → Defined Strings** → filter `Age: `.
3. Follow the reference to `main`.
4. The decompiler shows the same structure.

### Patch: change the return value

In `main`, the return value is initialized to `0` at `0x1000004f4`:

```asm
mov w8, #0x0
str w8, [sp, #0x10]
```

Patch `mov w8, #0x0` to `mov w8, #0x7`. Export, re-sign, run:

```sh
./syntax-patched
echo $?
```

Output:

```
Age: 25
Inner: 42
7
```

The program still runs, but now exits with status `7`.

---

### Code-sign and run

Apple Silicon refuses to run a modified Mach-O until it is re-signed. After
exporting `syntax-patched` from Ghidra, run:

```sh
cd book/examples/ch02
chmod +x syntax-patched
codesign --remove-signature syntax-patched
codesign -s - syntax-patched
xattr -d com.apple.quarantine syntax-patched 2>/dev/null
./syntax-patched
```


## Key takeaways

- Syntax is for the compiler; the CPU sees instructions.
- `;` ends statements; `{ }` groups them and creates scope.
- Case and whitespace rules matter to the compiler, not at runtime.
- A block does not generate code by itself.

---

## Exercises

1. Remove a semicolon and read the compiler error.
2. Change `main` to `Main` and explain the error.
3. Put several statements on one line; confirm the program still works.
4. In Ghidra, patch the `0` returned by `main` to `42` and check `echo $?`.

---

**Next:** [Chapter 3 — C++ Syntax: Statements](chapter-03-cpp-syntax-statements.md)
