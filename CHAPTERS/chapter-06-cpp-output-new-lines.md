# Chapter 6 — C++ Output: New Lines

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_output.asp> (New Lines)
>
> **Learning objectives**
> - Use `endl` and `\n` to print new lines.
> - Know the difference between them.
> - Find newline bytes in the binary.
> - Patch a newline in lldb and Ghidra.

---

## Part A — The Lesson

### `endl`

```cpp
cout << "Line one" << endl;
```

`endl` inserts a newline and **flushes** the output stream.

### `\n`

```cpp
cout << "Line two\n";
```

`\n` is just a newline character stored inside the string. It does not flush.

### Chaining

```cpp
cout << "A" << endl;
cout << "B\n";
cout << "C" << endl;
```

Output:

```
A
B
C
```

### Which one?

- Use `\n` when you just want a new line (faster).
- Use `endl` when you need to flush immediately (for example, before reading
  input or before a crash).

At the binary level:

- `endl` is a function pointer passed to `operator<<`.
- `\n` is a byte `0x0a` inside a string in `__cstring`.

---

## Part B — Build and Run

Use `book/examples/ch06/newlines.cpp`:

```cpp
#include <iostream>
using namespace std;

int main() {
    cout << "Line one" << endl;
    cout << "Line two\n";
    cout << "Line three" << endl;
    return 0;
}
```

Build and run:

```sh
cd book/examples/ch06
clang++ -g -O0 -o newlines newlines.cpp
./newlines
```

Output:

```
Line one
Line two
Line three
```

Find the strings:

```sh
strings -t x newlines | grep "Line"
```

```
10d4 Line one
10dd Line two
10e7 Line three
```

`"Line two\n"` contains a hidden `0x0a` byte at the end, which `strings` does
not display.

---

## Part C — LLDB Hacking

```sh
lldb ./newlines
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) disassemble --name main
```

Key instructions:

```
0x100000510  add  x1, x1, #0xd4      ; "Line one"
0x100000514  bl   operator<<(char*)
0x100000518  adrp x1, 0
0x10000051c  add  x1, x1, #0x5d4     ; std::endl function pointer
0x100000524  bl   operator<<(endl)
...
0x100000530  add  x1, x1, #0xdd      ; "Line two\n"
0x100000534  bl   operator<<(char*)
```

Notice:

- `endl` is handled by passing a **function pointer** to `operator<<`.
- `"Line two\n"` is a normal string; the newline is a byte inside it.

### Inspect the newline byte

```
(lldb) memory read --format x --count 12 0x1000010dd
```

Look at the last byte: `0x0a`.

### Patch the newline

Replace `0x0a` with `0x21` (`!`):

```
(lldb) memory write 0x1000010e5 0x21
(lldb) continue
```

Output:

```
Line one
Line two!Line three
```

The newline disappeared, so `Line three` continues on the same line.

---

## Part D — Ghidra Static Hacking

1. Import `newlines`, analyze.
2. **Window → Defined Strings** → filter `Line two`.
3. The string is `"Line two\n"`.
4. Follow references to `main`.

### Patch the newline byte

1. Press `G` → `0x1000010e5`.
2. The byte is `0a`.
3. Right-click → **Patch Data…** and change it to `21` (`!`).
4. Export as **Original File** → `newlines-patched`.
5. Re-sign and run:

   ```sh
   ./newlines-patched
   ```

Output:

```
Line one
Line two!Line three
```

---

### Code-sign and run

Apple Silicon refuses to run a modified Mach-O until it is re-signed. After
exporting `newlines-patched` from Ghidra, run:

```sh
cd book/examples/ch06
chmod +x newlines-patched
codesign --remove-signature newlines-patched
codesign -s - newlines-patched
xattr -d com.apple.quarantine newlines-patched 2>/dev/null
./newlines-patched
```


## Key takeaways

- `endl` is a manipulator/function, not a byte in the string.
- `\n` is a real `0x0a` byte inside the string.
- Patching the newline byte changes line breaks.
- Flushing behavior differs, but both produce a newline.

---

## Exercises

1. Replace `endl` with `"\n"` in the source and compare the assembly.
2. Patch the `0x0a` in `"Line two\n"` to `0x20` (space). What is printed?
3. Explain why `strings` does not show the `\n` in `"Line two\n"`.
4. Find the `std::endl` function pointer in Ghidra and follow it.

---

**Next:** [Chapter 7 — C++ Comments](chapter-07-cpp-comments.md)
