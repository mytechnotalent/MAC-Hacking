# Chapter 41 — C++ Booleans: Boolean Expressions

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_booleans.asp> (Boolean Expressions)
>
> **Learning objectives**
> - Create booleans from expressions.
> - See comparisons produce `1`/`0`.
> - Patch the stored boolean results in Ghidra.
> - Re-sign and verify.

---

## Part A — The Lesson

A boolean expression is a comparison or logical expression:

```cpp
bool greater = (10 > 9);   // true
bool equal = (10 == 5);    // false
```

The comparison is evaluated and its result stored as `1` or `0`.

You can use expressions directly:

```cpp
if (10 > 9) {
    cout << "yes";
}
```

---

## Part B — Build and Run

Use `book/examples/ch41/bool_expressions.cpp`:

```cpp
bool greater = (10 > 9);
bool equal = (10 == 5);
cout << "10 > 9: " << greater << endl;
cout << "10 == 5: " << equal << endl;
```

Build and run:

```sh
cd book/examples/ch41
clang++ -g -O0 -o bool_expressions bool_expressions.cpp
./bool_expressions
```

Output:

```
10 > 9: 1
10 == 5: 0
```

At `-O0`, the compiler still constant-folds these expressions, so you will see
`mov w8, #1` and `sturb wzr`.

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch41
lldb ./bool_expressions
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) disassemble --name main
```

```
0x100000500  mov   w8, #0x1
0x100000504  sturb w8, [x29, #-0x5]   ; greater = 1
0x100000508  sturb wzr, [x29, #-0x6]  ; equal = 0
```

### Change at runtime

```
(lldb) expression greater = false
(lldb) expression equal = true
(lldb) continue
```

Output:

```
10 > 9: 0
10 == 5: 1
```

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
2. Directory `~/book`, name `ch41`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch41/bool_expressions`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `bool_expressions`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `10 > 9`.
2. Follow the reference to `main`.

### Step 6: Patch both booleans

1. Press `G` → `0x100000500`, patch `mov w8, #0x1` to `mov w8, #0x0`
   (this sets the register to 0).
2. Press `G` → `0x100000504`, patch `sturb w8, [x29, #-0x5]` to
   `sturb wzr, [x29, #-0x5]` (store 0 for `greater`).
3. Press `G` → `0x100000508`, patch `sturb wzr, [x29, #-0x6]` to
   `sturb w8, [x29, #-0x6]` (store 1 for `equal`).

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch41/bool_expressions-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch41
chmod +x bool_expressions-patched
codesign --remove-signature bool_expressions-patched
codesign -s - bool_expressions-patched
xattr -d com.apple.quarantine bool_expressions-patched 2>/dev/null
./bool_expressions-patched
```

Output:

```
10 > 9: 0
10 == 5: 1
```

---

## Key takeaways

- Boolean expressions produce `1` or `0`.
- At `-O0`, constant comparisons may still be folded.
- The result is stored in a byte.
- Patching the store changes the boolean.

---

## Exercises

1. Patch only `greater` to `0`.
2. Patch only `equal` to `1`.
3. Use variables instead of constants so the comparison is not folded.
4. Explain why `10 > 9` is `1` in C++.

---

**Next:** [Chapter 42 — C++ Booleans: Real-Life Example](chapter-42-cpp-booleans-real-life.md)
