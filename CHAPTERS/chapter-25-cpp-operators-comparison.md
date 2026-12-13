# Chapter 25 — C++ Operators: Comparison

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_operators_comparison.asp>
>
> **Learning objectives**
> - Use `==`, `!=`, `>`, `<`, `>=`, `<=`.
> - See comparisons become `subs` + `cset`.
> - Patch a comparison condition in Ghidra and re-sign.

---

## Part A — The Lesson

Comparison operators produce a `bool`:

```cpp
int x = 10, y = 3;
cout << (x > y);    // 1
cout << (x < y);    // 0
cout << (x == y);   // 0
cout << (x != y);   // 1
```

They are often used in `if` statements:

```cpp
if (x > y) {
    cout << "x is larger";
}
```

---

## Part B — Build and Run

Use `book/examples/ch22/operators.cpp`:

```cpp
cout << "x > y: " << (x > y) << endl;
cout << "x == y: " << (x == y) << endl;
```

Build and run:

```sh
cd book/examples/ch22
clang++ -g -O0 -o operators operators.cpp
./operators
```

Output includes:

```
x > y: 1
x == y: 0
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch22
lldb ./operators
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) disassemble --name main
```

Look for:

```
0x100000640  ldur w8, [x29, #-0x8]   ; x
0x100000644  ldur w9, [x29, #-0xc]   ; y
0x100000648  subs w8, w8, w9         ; x - y, set flags
0x10000064c  cset w1, gt             ; w1 = (x > y)
```

For equality:

```
0x100000674  subs w8, w8, w9
0x100000678  cset w1, eq             ; w1 = (x == y)
```

Change `x` at runtime:

```
(lldb) expression x = 1
(lldb) continue
```

Now `x > y` becomes `0`.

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
2. Directory `~/book`, name `ch25`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch22/operators`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `operators`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `x > y`.
2. Follow the reference to `main`.

### Step 6: Patch `gt` to `lt`

1. Press `G` → `0x10000064c`.
2. Right-click `cset w1, gt`.
3. **Patch Instruction** → `cset w1, lt`.
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch22/operators-compare-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch22
chmod +x operators-compare-patched
codesign --remove-signature operators-compare-patched
codesign -s - operators-compare-patched
xattr -d com.apple.quarantine operators-compare-patched 2>/dev/null
./operators-compare-patched
```

Output:

```
x > y: 0
x == y: 0
```

The comparison changed from `>` to `<`.

---

## Key takeaways

- Comparisons are `subs` (set flags) + `cset` (materialize bool).
- `cset` can use any condition: `gt`, `lt`, `eq`, `ne`, etc.
- Patching the condition changes the comparison.
- Re-sign after patching.

---

## Exercises

1. Patch `cset w1, gt` to `cset w1, eq`. What is printed?
2. Patch `cset w1, eq` to `cset w1, ne`.
3. Find `>=` and `<=` in a program with those comparisons.
4. Why does `cset` need a preceding flag-setting instruction?

---

**Next:** [Chapter 26 — C++ Operators: Logical](chapter-26-cpp-operators-logical.md)
