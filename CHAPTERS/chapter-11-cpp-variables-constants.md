# Chapter 11 — C++ Variables: Constants

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_variables_constants.asp>
>
> **Learning objectives**
> - Declare read-only values with `const`.
> - Understand that `const` is compile-time.
> - See constant folding in assembly.
> - Patch a folded constant at its use site.

---

## Part A — The Lesson

`const` makes a value read-only:

```cpp
const int minutesPerHour = 60;
```

Trying to change it is a compile error:

```cpp
minutesPerHour = 100;   // error
```

Common uses:

```cpp
const double PI = 3.14159;
const int MAX_HEALTH = 100;
const string GAME_NAME = "Stephen's Top Down";
```

### Why `const`?

- Prevents accidental changes.
- Documents intent.
- Lets the compiler optimize by folding the value into the code.

`const` is **not** enforced at runtime. The binary may contain the value in
multiple places, or only where it is used.

---

## Part B — Build and Run

Use `book/examples/ch08/variables.cpp`. The constant is:

```cpp
const int minutesPerHour = 60;
...
cout << "Minutes per hour: " << minutesPerHour << endl;
```

Build and run:

```sh
cd book/examples/ch08
clang++ -g -O0 -o variables variables.cpp
./variables
```

Output includes:

```
Minutes per hour: 60
```

---

## Part C — LLDB Hacking

```sh
lldb ./variables
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) disassemble --name main
```

You will see two things:

1. The initializer stores `60` on the stack:

   ```
   mov  w8, #0x3c        ; 60
   stur w8, [x29, #-0x38]
   ```

2. The print site **also** loads the constant directly:

   ```
   mov  w1, #0x3c        ; 60
   bl   operator<<(int)
   ```

The compiler **folded** the constant into the print site. It does not read the
stack slot again.

This is why patching only the initializer may not change the output.

### Try it

```
(lldb) expression minutesPerHour = 100
```

lldb may refuse, or write a temporary, because the compiler treats the value as
constant.

---

## Part D — Ghidra Static Hacking

1. Import `variables`, analyze.
2. Find `main`.
3. You will see both `#0x3c` values (initializer and print site).
4. Patch the **print site** `mov w1, #0x3c` to `mov w1, #0x78` (120).
5. Export, re-sign, run:

```sh
./variables-patched
```

Output:

```
Minutes per hour: 120
```

If you patch only the initializer, the output may remain `60`, because the
print site uses its own folded copy.

---

### Code-sign and run

Apple Silicon refuses to run a modified Mach-O until it is re-signed. After
exporting `variables-patched2` from Ghidra, run:

```sh
cd book/examples/ch08
chmod +x variables-patched2
codesign --remove-signature variables-patched2
codesign -s - variables-patched2
xattr -d com.apple.quarantine variables-patched2 2>/dev/null
./variables-patched2
```


## Key takeaways

- `const` is a compile-time promise.
- The compiler may fold a constant into every use.
- A `const` can appear in several instructions in the binary.
- To change the printed value, patch the use site, not just the initializer.

---

## Exercises

1. Declare `const int MAX = 100;` and print it twice. How many `mov`/immediate
   instructions contain `100`?
2. Patch the initializer only. Does the output change? Why?
3. Patch the print site only. Does the output change?
4. Why can’t `const` be changed at runtime?

---

**Next:** [Chapter 12 — C++ Variables: Real-Life Examples](chapter-12-cpp-variables-real-life.md)
