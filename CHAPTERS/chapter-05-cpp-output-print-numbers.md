# Chapter 5 — C++ Output: Print Numbers

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_output.asp> (Print Numbers)
>
> **Learning objectives**
> - Print numbers with `cout`.
> - Understand constant folding.
> - See how integers are passed to `operator<<`.
> - Patch a compiled number.

---

## Part A — The Lesson

You can print numbers directly:

```cpp
cout << 3;
cout << 100;
```

You can also print expressions:

```cpp
cout << 3 + 3;
```

The compiler evaluates constant expressions at compile time. `3 + 3` becomes
the single constant `6` in the binary.

Numbers are printed with a different overload of `operator<<` than strings:

- `operator<<(ostream&, const char*)` for text.
- `operator<<(ostream&, int)` for integers.

---

## Part B — Build and Run

Use `book/examples/ch05/print_numbers.cpp`:

```cpp
#include <iostream>
using namespace std;

int main() {
    cout << 3;
    cout << 3 + 3;
    cout << 100;
    return 0;
}
```

Build and run:

```sh
cd book/examples/ch05
clang++ -g -O0 -o print_numbers print_numbers.cpp
./print_numbers
```

Output:

```
36100
```

There are no separators; each number is printed immediately after the previous
one.

---

## Part C — LLDB Hacking

```sh
lldb ./print_numbers
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) disassemble --name main
```

Key instructions:

```
0x10000046c  mov  w1, #0x3      ; print 3
0x100000470  bl   operator<<(int)
0x100000478  mov  w1, #0x6      ; 3 + 3 folded to 6
0x10000047c  bl   operator<<(int)
0x100000484  mov  w1, #0x64     ; print 100
0x100000488  bl   operator<<(int)
```

There is no `add` instruction for `3 + 3`. The compiler folded it.

### Change a number at runtime

At the `mov w1, #0x6` instruction:

```
(lldb) register write w1 9
(lldb) next
```

The next output shows `9`.

---

## Part D — Ghidra Static Hacking

1. Import `print_numbers`, analyze.
2. Find `main`.
3. The decompiler shows:

   ```c
   std::operator<<(std::cout, 3);
   std::operator<<(std::cout, 6);
   std::operator<<(std::cout, 100);
   ```

### Patch a number

Patch `mov w1, #0x6` at `0x100000478` to `mov w1, #0x9`.

Export as **Original File** → `print_numbers-patched`, re-sign, run:

```sh
./print_numbers-patched
```

Output:

```
39100
```

The `6` became `9`; nothing else changed.

---

### Code-sign and run

Apple Silicon refuses to run a modified Mach-O until it is re-signed. After
exporting `print_numbers-patched` from Ghidra, run:

```sh
cd book/examples/ch05
chmod +x print_numbers-patched
codesign --remove-signature print_numbers-patched
codesign -s - print_numbers-patched
xattr -d com.apple.quarantine print_numbers-patched 2>/dev/null
./print_numbers-patched
```


## Key takeaways

- Numbers are passed in integer registers (`w1`) to `operator<<`.
- Constant expressions are folded at compile time.
- There is no runtime addition for `3 + 3`.
- Patch the `mov` immediate to change a printed number.

---

## Exercises

1. Change `3 + 3` to `3 * 3` and find the folded constant.
2. Patch `100` to `200` and predict the output.
3. Add `cout << 5 - 2;` and find the folded `3`.
4. Explain why `3 + 3` does not appear as an `add` instruction.

---

**Next:** [Chapter 6 — C++ Output: New Lines](chapter-06-cpp-output-new-lines.md)
