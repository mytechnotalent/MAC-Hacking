# Chapter 52 — C++ While Loop: Do/While Loop

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_do_while_loop.asp>
>
> **Learning objectives**
> - Write a `do...while` loop.
> - Understand that the body runs at least once.
> - See the condition at the bottom of the loop.
> - Patch the loop bound in Ghidra and re-sign.

---

## Part A — The Lesson

A `do...while` loop tests its condition after the body:

```cpp
do {
    // body
} while (condition);
```

The body always runs at least once, even if the condition is false from the
start.

The counting example:

```cpp
int i = 0;

do {
    cout << i << " ";
    i++;
} while (i < 5);
```

Output:

```
0 1 2 3 4
```

Compare with `while`: if `i` started at 5, the `while` version would print
nothing, but this `do...while` would still print `5` once.

The trailing semicolon after `while (condition);` is required.

---

## Part B — Build and Run

Use `book/examples/ch52/do_while.cpp`:

```cpp
int i = 0;
do {
    cout << i << " ";
    i++;
} while (i < 5);
cout << endl;
```

Build and run:

```sh
cd book/examples/ch52
clang++ -g -O0 -o do_while do_while.cpp
./do_while
```

Output:

```
0 1 2 3 4
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch52
lldb ./do_while
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) next
(lldb) frame variable
(lldb) disassemble --name main
```

`frame variable`:

```
(int) i = 0
```

Key instructions:

```
0x100000500  ldr   w1, [sp, #0x8]  ; body starts here
0x10000051c  ldr   w8, [sp, #0x8]
0x100000520  add   w8, w8, #0x1    ; i++
0x100000530  subs  w8, w8, #0x5    ; i - 5
0x100000534  b.lt  0x100000500     ; repeat while i < 5
```

The condition sits at the bottom. There is no entry test, which is why the
body is guaranteed to execute once.

### Change at runtime

```
(lldb) expression i = 3
(lldb) continue
```

Output:

```
3 4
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
2. Directory `~/book`, name `ch52`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch52/do_while`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `do_while`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `' '`.
2. Follow the reference to `main`.

### Step 6: Patch the loop bound

The bottom test is at `0x100000530`. Changing 5 to 3 limits the loop to
three iterations, printing 0, 1, and 2.

1. Press `G` → `0x100000530`.
2. Right-click `subs w8, w8, #0x5`.
3. **Patch Instruction** → `subs w8, w8, #0x3`.
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch52/do_while-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch52
chmod +x do_while-patched
codesign --remove-signature do_while-patched
codesign -s - do_while-patched
xattr -d com.apple.quarantine do_while-patched 2>/dev/null
./do_while-patched
```

Output:

```
0 1 2
```

Verify the patched instruction:

```sh
otool -tV do_while-patched | grep 100000530
```

```
0000000100000530	subs	w8, w8, #0x3
```

---

## Key takeaways

- `do...while` tests at the bottom, so the body runs at least once.
- The loop back edge is conditional, unlike the plain `while` shape.
- The update still happens before the condition.
- Patching the bottom bound changes the iteration count.

---

## Exercises

1. Start `i` at 5 and run. What does the loop print?
2. Patch the bound to 0 and run. How many values print?
3. Change `b.lt` at `0x100000534` to `b.le`. What happens?
4. Explain the difference between this loop and the previous chapter's loop
   for a condition that is false at entry.

---

**Next:** [Chapter 53 — C++ While Loop: Real-Life Examples](chapter-53-cpp-while-loop-real-life.md)
