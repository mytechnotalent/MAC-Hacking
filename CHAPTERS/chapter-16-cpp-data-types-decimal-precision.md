# Chapter 16 — C++ Data Types: Decimal Precision

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_data_types_numeric.asp> (Decimal Precision)
>
> **Learning objectives**
> - Understand `float` vs. `double` precision.
> - See why `19.99` is stored as `19.989999...`.
> - Patch a float constant in Ghidra.
> - Re-sign and run the patched binary.

---

## Part A — The Lesson

`float` and `double` both store decimals, but with different precision:

```cpp
float f = 19.99f;    // about 7 significant digits
double d = 19.99;    // about 15 significant digits
```

Binary floating point cannot represent every decimal exactly. `19.99` becomes
something like `19.989999999999998` in a `double`, and `19.9899997` in a
`float`.

Example:

```cpp
float f = 3.14159265358979f;
double d = 3.14159265358979;
cout << f << endl;
cout << d << endl;
```

The `float` prints fewer correct digits.

Use `setprecision` from `<iomanip>` to control output:

```cpp
cout << fixed << setprecision(2) << d << endl;
```

---

## Part B — Build and Run

Use `book/examples/ch14/types.cpp`, which contains:

```cpp
float myFloat = 5.75f;
double myDouble = 19.99;
```

Build and run:

```sh
cd book/examples/ch14
clang++ -g -O0 -o types types.cpp
./types
```

Output:

```
float: 5.75 (size 4)
double: 19.99 (size 8)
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

### Step 3: Inspect precision

```
(lldb) frame variable myFloat myDouble
```

```
(float) myFloat = 5.75
(double) myDouble = 19.989999999999998
```

Notice the double is not exactly `19.99`.

### Step 4: Change values

```
(lldb) expression myFloat = 2.5
(lldb) expression myDouble = 1.0
(lldb) continue
```

Output:

```
float: 2.5 (size 4)
double: 1 (size 8)
```

### Step 5: Look at the instructions

```
(lldb) disassemble --name main
```

```
0x100000504  fmov s0, #5.75000000
0x100000508  stur s0, [x29, #-0x1c]
0x10000050c  mov  x8, #0xa3d
...
0x10000051c  fmov d0, x8
0x100000520  stur d0, [x29, #-0x28]
```

`float` uses a single `fmov` immediate. `double` uses four `mov`/`movk`
instructions to build the 64-bit pattern.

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

### Step 2: New project

1. **File → New Project → Non-Shared Project → Next**.
2. Directory `~/book`, name `ch16`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch14/types`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, click **OK**, **OK**.

### Step 4: Analyze

1. Open `types`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `float`

1. **Window → Defined Strings** → filter `float: `.
2. Follow the reference to `main`.

### Step 6: Patch the float constant

1. Press `G` → `0x100000504`.
2. Right-click `fmov s0, #5.75000000`.
3. **Patch Instruction** → `fmov s0, #2.5`.
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch14/types-float-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch14
chmod +x types-float-patched
codesign --remove-signature types-float-patched
codesign -s - types-float-patched
xattr -d com.apple.quarantine types-float-patched 2>/dev/null
./types-float-patched
```

Output:

```
float: 2.5 (size 4)
double: 19.99 (size 8)
...
```

---

## Key takeaways

- `float` has less precision than `double`.
- Many decimals cannot be represented exactly in binary.
- A `float` immediate can be a single `fmov`.
- A `double` constant is often built from four `mov`/`movk` instructions.
- Patched binaries must be re-signed.

---

## Exercises

1. Compile with `float` and `double` both set to `3.14159265358979` and compare
   the printed digits.
2. Patch the float to `3.5` and re-sign.
3. Explain why `19.99` prints as `19.99` even though it is stored as
   `19.989999...`.
4. Use `setprecision(20)` and print the double.

---

**Next:** [Chapter 17 — C++ Data Types: Booleans](chapter-17-cpp-data-types-booleans.md)
