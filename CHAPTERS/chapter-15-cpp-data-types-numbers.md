# Chapter 15 — C++ Data Types: Numbers

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_data_types_numeric.asp>
>
> **Learning objectives**
> - Use integer, float, and double types.
> - See how each numeric type is stored.
> - Patch an integer constant in Ghidra and re-sign.

---

## Part A — The Lesson

Numeric types:

```cpp
int whole = 1000;       // whole numbers
float small = 5.75f;    // single precision
double precise = 19.99; // double precision
```

- `int` stores signed whole numbers (usually 4 bytes).
- `float` stores decimals with about 7 significant digits (4 bytes).
- `double` stores decimals with about 15 significant digits (8 bytes).

You can mix them:

```cpp
int a = 5;
double b = a;      // implicit conversion
cout << a + b;
```

---

## Part B — Build and Run

Use the same program:

```sh
cd book/examples/ch14
clang++ -g -O0 -o types types.cpp
./types
```

Output:

```
int: 1000 (size 4)
float: 5.75 (size 4)
double: 19.99 (size 8)
...
```

---

## Part C — LLDB Hacking

### Step 1: Start lldb

```sh
cd book/examples/ch14
lldb ./types
```

### Step 2: Break at `main`

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
```

### Step 3: Inspect numbers

```
(lldb) frame variable myNum myFloat myDouble
```

```
(int) myNum = 1000
(float) myFloat = 5.75
(double) myDouble = 19.989999999999998
```

### Step 4: Change them at runtime

```
(lldb) expression myNum = 2000
(lldb) expression myFloat = 2.5
(lldb) expression myDouble = 1.0
(lldb) continue
```

Output:

```
int: 2000 (size 4)
float: 2.5 (size 4)
double: 1 (size 8)
...
```

### Step 5: Disassemble to see storage

```
(lldb) disassemble --name main
```

```
0x1000004fc  mov  w8, #0x3e8        ; int 1000
0x100000500  stur w8, [x29, #-0x18]
0x100000504  fmov s0, #5.75000000   ; float
0x100000508  stur s0, [x29, #-0x1c]
0x10000050c  mov  x8, #0xa3d        ; double bits
...
0x10000051c  fmov d0, x8
0x100000520  stur d0, [x29, #-0x28]
```

### Step 6: Quit

```
(lldb) quit
```

---

## Part D — Ghidra Static Hacking

### Step 1: Launch Ghidra

```sh
~/ghidra-launch.sh
```

### Step 2: Create a project

1. **File → New Project → Non-Shared Project → Next**.
2. Directory: `~/book`, name: `ch15`, click **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch14/types`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, click **OK**, **OK**.

### Step 4: Analyze

1. Open `types`, click **Yes** to analyze.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `int: `.
2. Follow the reference to `main`.

### Step 6: Patch the integer to 2000

1. Press `G` → `0x1000004fc`.
2. Right-click `mov w8, #0x3e8`.
3. **Patch Instruction** → `mov w8, #0x7d0`.
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch14/types-numbers-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch14
chmod +x types-numbers-patched
codesign --remove-signature types-numbers-patched
codesign -s - types-numbers-patched
xattr -d com.apple.quarantine types-numbers-patched 2>/dev/null
./types-numbers-patched
```

Output:

```
int: 2000 (size 4)
float: 5.75 (size 4)
double: 19.99 (size 8)
...
```

---

## Key takeaways

- `int`, `float`, and `double` have different sizes and encodings.
- `int` uses a simple immediate; floats/doubles use float registers.
- Runtime changes and static patches both work.
- Re-sign after patching.

---

## Exercises

1. Patch the int to `-1` and explain the bit pattern.
2. Patch the float to `3.5` (if the instruction allows it).
3. Change the double at runtime with lldb.
4. Why does `double` use four `mov`/`movk` instructions?

---

**Next:** [Chapter 16 — C++ Data Types: Decimal Precision](chapter-16-cpp-data-types-decimal-precision.md)
