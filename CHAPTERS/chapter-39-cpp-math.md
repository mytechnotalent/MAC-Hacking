# Chapter 39 — C++ Math

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_math.asp>
>
> **Learning objectives**
> - Use `<cmath>` functions: `sqrt`, `pow`, `round`, `ceil`, `floor`.
> - Use `abs`, `max`, `min`.
> - See math functions as calls or instructions.
> - Patch a math argument in Ghidra and re-sign.

---

## Part A — The Lesson

Include `<cmath>`:

```cpp
#include <cmath>
```

Common functions:

```cpp
sqrt(16.0);     // 4
pow(2, 3);      // 8
round(3.6);     // 4
ceil(3.2);      // 4
floor(3.8);     // 3
abs(-5);        // 5
max(10, 20);    // 20
min(10, 20);    // 10
```

`sqrt` maps to `fsqrt` when the compiler can inline it. `round`, `ceil`, and
`floor` use rounding instructions. `pow` is usually a library call.

---

## Part B — Build and Run

Use `book/examples/ch39/math.cpp`:

```cpp
double x = 16.0;
cout << "sqrt: " << sqrt(x) << endl;
cout << "pow: " << pow(2, 3) << endl;
cout << "round: " << round(3.6) << endl;
cout << "ceil: " << ceil(3.2) << endl;
cout << "floor: " << floor(3.8) << endl;
cout << "abs: " << abs(-5) << endl;
cout << "max: " << max(10, 20) << endl;
cout << "min: " << min(10, 20) << endl;
```

Build and run:

```sh
cd book/examples/ch39
clang++ -g -O0 -o math math.cpp
./math
```

Output:

```
sqrt: 4
pow: 8
round: 4
ceil: 4
floor: 3
abs: 5
max: 20
min: 10
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch39
lldb ./math
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) disassemble --name main
```

Look for:

```
0x100000500  fmov d0, #16.00000000
0x100000524  fsqrt d0, d0
0x100000558  bl   std::pow
0x10000058c  frinta d0, d0      ; round
0x1000005bc  frintp d0, d0      ; ceil
0x1000005e8  frintm d0, d0      ; floor
0x100000654  mov  w8, #0x14     ; max argument 20
```

### Change a value at runtime

```
(lldb) expression x = 25.0
(lldb) continue
```

`sqrt` prints `5`.

Quit:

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
2. Directory `~/book`, name `ch39`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch39/math`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `math`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `max: `.
2. Follow the reference to `main`.

### Step 6: Patch `max(10, 20)` to `max(10, 99)`

1. Press `G` → `0x100000654`.
2. Right-click `mov w8, #0x14` (20).
3. **Patch Instruction** → `mov w8, #0x63` (99).
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch39/math-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch39
chmod +x math-patched
codesign --remove-signature math-patched
codesign -s - math-patched
xattr -d com.apple.quarantine math-patched 2>/dev/null
./math-patched
```

Output:

```
max: 99
```

---

## Key takeaways

- `sqrt` becomes `fsqrt`.
- `round`/`ceil`/`floor` use `frinta`/`frintp`/`frintm`.
- `pow` is a library call.
- `max`/`min` are library calls with arguments in registers.
- Patching an argument changes the result.

---

## Exercises

1. Patch `x = 16.0` to `25.0`.
2. Patch `min(10, 20)` to `min(10, 5)`.
3. Find the `pow` call in Ghidra.
4. Why does `sqrt` not call a function?

---

**Next:** [Chapter 40 — C++ Booleans: Boolean Values](chapter-40-cpp-booleans-values.md)
