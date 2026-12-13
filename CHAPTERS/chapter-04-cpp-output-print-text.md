# Chapter 4 — C++ Output: Print Text

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_output.asp> (Print Text)
>
> **Learning objectives**
> - Print text with `cout` and `<<`.
> - Understand string literals.
> - Find text in the binary and in memory.
> - Patch printed text in lldb and Ghidra.

---

## Part A — The Lesson

`cout` is the standard output stream. `<<` sends text to it:

```cpp
#include <iostream>
using namespace std;

int main() {
    cout << "Hello World!";
    return 0;
}
```

- `"Hello World!"` is a **string literal**.
- The compiler stores it as bytes in `__TEXT,__cstring`.
- `cout <<` calls a library function that writes those bytes to the terminal.

You can print multiple pieces:

```cpp
cout << "Hello " << "World!";
```

---

## Part B — Build and Run

Use `book/examples/ch04/print_text.cpp`:

```cpp
#include <iostream>
using namespace std;

int main() {
    cout << "Hello World!";
    return 0;
}
```

Build and run:

```sh
cd book/examples/ch04
clang++ -g -O0 -o print_text print_text.cpp
./print_text
```

Output:

```
Hello World!
```

Find the string:

```sh
strings -t x print_text | grep "Hello"
```

```
1000 Hello World!
```

For `__TEXT`, the virtual address is `0x100001000`.

---

## Part C — LLDB Hacking

```sh
lldb ./print_text
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) memory read --format s --count 32 0x100001000
```

```
0x100001000: "Hello World!"
```

Disassemble:

```
(lldb) disassemble --name main
```

```
0x100000508  adrp x1, 1 ; 0x100001000
0x10000050c  add  x1, x1, #0x0
0x100000510  bl   operator<<(cout, char const*)
```

`x1` holds the address of the string.

### Patch at runtime

Replace `"World!"` with `"Cora!\0"`:

```
(lldb) memory write 0x100001006 0x43 0x6f 0x72 0x61 0x21 0x00
(lldb) continue
```

Output:

```
Hello Cora!
```

---

## Part D — Ghidra Static Hacking

1. Import `print_text`, analyze.
2. **Window → Defined Strings** → filter `Hello World`.
3. Double-click the string, follow references to `main`.
4. The decompiler shows `std::operator<<(std::cout, "Hello World!")`.

### Patch the string

1. Press `G` → `0x100001006`.
2. Select the 6 bytes `World!`.
3. Right-click → **Patch Data…**.
4. Write:

   ```
   43 6f 72 61 21 00
   ```

5. Export as **Original File** → `print_text-patched`.
6. Re-sign and run:

   ```sh
   chmod +x print_text-patched
   codesign --remove-signature print_text-patched
   codesign -s - print_text-patched
   ./print_text-patched
   ```

Output:

```
Hello Cora!
```

---

## Key takeaways

- String literals are bytes in `__cstring`.
- `cout <<` receives a pointer to those bytes.
- Replacing bytes changes the output without changing code.
- Keep the null terminator valid when patching.

---

## Exercises

1. Patch `"Hello World!"` to `"Hello Cora!"` by hand and explain the null
   terminator.
2. Change the string to something shorter, such as `"Hi"`. What happens to the
   leftover bytes?
3. Find the `adrp`/`add` pair that loads the string address.
4. Why is the string stored in `__cstring` and not in `__DATA`?

---

**Next:** [Chapter 5 — C++ Output: Print Numbers](chapter-05-cpp-output-print-numbers.md)
