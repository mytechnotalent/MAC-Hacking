# Chapter 26 — C++ Operators: Logical

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_operators_logical.asp>
>
> **Learning objectives**
> - Use `&&`, `||`, and `!`.
> - Understand short-circuit evaluation.
> - See logical operators become branches and `cset`.
> - Patch a logical condition in Ghidra and re-sign.

---

## Part A — The Lesson

Logical operators combine booleans:

```cpp
bool a = true, b = false;
cout << (a && b);   // false (AND)
cout << (a || b);   // true  (OR)
cout << !a;         // false (NOT)
```

They short-circuit:

- `&&` stops if the left side is false.
- `||` stops if the left side is true.

```cpp
bool cond = (x > 5) && (y < 5);
```

If `x > 5` is false, `y < 5` is not evaluated.

---

## Part B — Build and Run

Use `book/examples/ch22/operators.cpp`:

```cpp
bool cond = (x > 5) && (y < 5);
cout << "cond: " << cond << endl;
```

Build and run:

```sh
cd book/examples/ch22
clang++ -g -O0 -o operators operators.cpp
./operators
```

Output includes:

```
cond: 1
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

Look for the short-circuit:

```
0x100000688  ldur w9, [x29, #-0x8]   ; x
0x10000068c  mov  w8, #0x0
0x100000690  subs w9, w9, #0x5
0x100000694  str  w8, [sp, #0x18]
0x100000698  b.le 0x1000006b4        ; if x <= 5, skip y check
0x1000006a0  ldur w8, [x29, #-0xc]   ; y
0x1000006a4  subs w8, w8, #0x5
0x1000006a8  cset w8, lt             ; y < 5
0x1000006ac  str  w8, [sp, #0x18]
0x1000006b4  ldr  w8, [sp, #0x18]
0x1000006b8  mov  w9, #0x1
0x1000006bc  and  w8, w8, w9
```

Change `x` at runtime:

```
(lldb) expression x = 1
(lldb) continue
```

Now `cond` becomes `0` because the left side is false.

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
2. Directory `~/book`, name `ch26`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch22/operators`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `operators`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `cond: `.
2. Follow the reference to `main`.

### Step 6: Patch the right-hand comparison

1. Press `G` → `0x1000006a8`.
2. Right-click `cset w8, lt`.
3. **Patch Instruction** → `cset w8, gt`.
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch22/operators-logical-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch22
chmod +x operators-logical-patched
codesign --remove-signature operators-logical-patched
codesign -s - operators-logical-patched
xattr -d com.apple.quarantine operators-logical-patched 2>/dev/null
./operators-logical-patched
```

Output:

```
cond: 0
```

Because `y < 5` became `y > 5`, which is false.

---

## Key takeaways

- `&&` and `||` short-circuit with branches.
- `!` is often a `cset` with an inverted condition.
- Logical results are combined with `and`/`orr`.
- Patching one condition changes the logic.

---

## Exercises

1. Patch `b.le` to `b.gt` and see what happens.
2. Change `&&` to `||` in the source and compare the assembly.
3. Patch `cset w8, lt` to `cset w8, eq`.
4. Explain why `&&` may skip the right-hand side.

---

**Next:** [Chapter 27 — C++ Operators: Precedence](chapter-27-cpp-operators-precedence.md)
