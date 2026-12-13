# Chapter 7 — C++ Comments (and Why They Leave No Trace)

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_comments.asp>
>
> **Learning objectives**
> - Write single-line and multi-line comments.
> - Know what comments are for.
> - Prove they do not exist in the compiled binary.
> - Compare binaries compiled with and without comments.
> - Use lldb and Ghidra to confirm that only code remains.

---

## Part A — The C++ Lesson

### 1. Single-line comments

A single-line comment starts with `//` and runs to the end of the line:

```cpp
// This is a comment
cout << "Hello";
```

The compiler ignores everything after `//`.

You can put a comment at the end of a line:

```cpp
int x = 5; // set x to five
```

### 2. Multi-line comments

A multi-line comment starts with `/*` and ends with `*/`:

```cpp
/*
   This is a multi-line comment.
   It can span many lines.
*/
cout << "Hello";
```

### 3. Why comments exist

Comments are for **humans**:

- explain *why* code does something
- document tricky logic
- temporarily disable code
- leave notes for teammates (and your future self)

They are not for the CPU. The compiler discards them before generating machine
code.

### 4. Comments vs. strings

Be careful:

```cpp
cout << "// not a comment";
```

The `//` inside a string literal is just text; it is printed, not ignored.

```cpp
cout << "/* also not a comment */";
```

Same idea.

---

## Part B — Build and Run

Create `book/examples/ch04/comments.cpp`:

```cpp
#include <iostream>
using namespace std;

int main() {
    // This is a single-line comment
    cout << "Comments are invisible" << endl;

    /* This is a
       multi-line comment */
    int x = 5; // inline comment
    cout << x << endl;

    return 0;
}
```

Build and run:

```sh
cd book/examples/ch04
clang++ -g -O0 -o comments comments.cpp
./comments
```

Output:

```
Comments are invisible
5
```

---

## Part C — Prove comments are gone

### 1. Search the binary for the comment text

```sh
strings comments | grep -i "single-line"
strings comments | grep -i "multi-line"
strings comments | grep -i "inline comment"
```

Expected: **no output**. The comment text does not exist in the executable.

### 2. Compare with and without comments

Create a second source file with the same code but no comments:

```cpp
#include <iostream>
using namespace std;

int main() {
    cout << "Comments are invisible" << endl;
    int x = 5;
    cout << x << endl;
    return 0;
}
```

Build both with debug info disabled so only code is compared:

```sh
clang++ -g0 -O0 -o comments_nodebug comments.cpp
clang++ -g0 -O0 -o no_comments no_comments.cpp
```

Compare the disassembly:

```sh
diff <(otool -tv comments_nodebug) <(otool -tv no_comments)
```

The only difference is the file name in the header line. The instructions are
**identical**.

This proves that comments have zero effect on the generated code.

---

## Part D — LLDB Hacking

Start lldb:

```sh
lldb ./comments
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) disassemble --name main
```

You will see instructions for:

- `cout << "Comments are invisible"`
- `int x = 5`
- `cout << x`
- `return 0`

You will **not** see any instruction corresponding to a comment. There is no
“comment instruction.”

The only string in the binary is `"Comments are invisible"`:

```
(lldb) memory read --format s --count 32 0x1000010f0
```

(The exact address depends on the build; use `disassemble` to find the
`adrp`/`add` pair that loads the string.)

Try to find the comment text in memory:

```
(lldb) memory find "single-line" 0x100000000 0x100010000
```

lldb reports no match. The text was never emitted.

---

## Part E — Ghidra Static Hacking

1. Import `comments` into Ghidra and analyze.
2. **Window → Defined Strings**.
3. Filter for `single-line`, `multi-line`, or `inline`.
4. No results.
5. Filter for `Comments are invisible`. You find it at `0x1000010f0` (or
   similar) and its reference from `main`.
6. The decompiler shows the same logic, with no sign of the comments.

### Patch exercise

Even though comments are gone, the output string is present. Patch
`"Comments are invisible"` to another string of the same length or shorter:

- `"Comments are invisible"` is 22 characters.
- `"Comments are vulnerable"` is 22 characters? Count: `Comments` 8 + space 1
  = 9 + `are` 3 = 12 + space 1 = 13 + `vulnerable` 10 = 23. Too long.
- Use `"Comments are useless!!"` (22 chars): `Comments` 8 + space 1 = 9 +
  `are` 3 = 12 + space 1 = 13 + `useless!!` 9 = 22.

Patch it in Ghidra or with Python, re-sign, and run. The comment text still
does not exist anywhere; you changed the *output string*, which is real data.

---

### Code-sign and run

Apple Silicon refuses to run a modified Mach-O until it is re-signed. After
exporting `comments-patched` from Ghidra, run:

```sh
cd book/examples/ch07
chmod +x comments-patched
codesign --remove-signature comments-patched
codesign -s - comments-patched
xattr -d com.apple.quarantine comments-patched 2>/dev/null
./comments-patched
```


## Part F — What comments teach us about reverse engineering

- Source code and binary code are not the same thing.
- Comments, whitespace, and formatting are compile-time only.
- The binary contains only what the program needs at runtime: instructions,
  strings that are printed or used, constants, and metadata.
- When reversing, do not look for comments. Look for strings, constants,
  function calls, and data flow.

---

## Exercises

1. Put a comment containing the word `SECRET` in your source. Search the binary
   with `strings`. Is it there? Why not?
2. Put `SECRET` inside a string literal instead. Is it there now?
3. Compile the same code with and without comments at `-O2` and compare the
   disassembly.
4. Explain why comments cannot leak into the binary unless they are inside a
   string literal or macro that expands to code.

---

**Next:** Chapter 8 — C++ Variables: Declare Variables
