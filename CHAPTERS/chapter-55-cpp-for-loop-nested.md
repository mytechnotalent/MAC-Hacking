# Chapter 55 — C++ For Loop: Nested Loops

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_for_loop_nested.asp>
>
> **Learning objectives**
> - Put one `for` loop inside another.
> - Understand that the inner loop completes for each outer iteration.
> - Identify the two separate counters and back edges in assembly.
> - Patch the outer bound in Ghidra and re-sign.

---

## Part A — The Lesson

A nested loop has one loop inside another:

```cpp
for (int i = 1; i <= 2; i++) {
    for (int j = 1; j <= 2; j++) {
        cout << i << "," << j << " ";
    }
}
```

For each value of `i`, the inner loop runs through all values of `j`:

```
1,1 1,2 2,1 2,2
```

The total number of body executions is the product of the iteration counts:
2 × 2 = 4.

Nested loops are used for tables, grids, coordinates, and combinations. The
inner loop must finish before the outer loop advances.

If the inner loop uses the same variable name as the outer loop, the inner
declaration shadows the outer one. That is legal but confusing; use `i` and
`j` instead.

---

## Part B — Build and Run

Use `book/examples/ch55/nested.cpp`:

```cpp
for (int i = 1; i <= 2; i++) {
    for (int j = 1; j <= 2; j++) {
        cout << i << "," << j << " ";
    }
}
cout << endl;
```

Build and run:

```sh
cd book/examples/ch55
clang++ -g -O0 -o nested nested.cpp
./nested
```

Output:

```
1,1 1,2 2,1 2,2
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch55
lldb ./nested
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
(int) i = 1
(int) j = 1
```

Key instructions:

```
0x1000004f8  mov   w8, #0x1        ; i = 1
0x100000504  ldr   w8, [sp, #0x8]
0x100000508  subs  w8, w8, #0x2    ; i - 2
0x10000050c  b.gt  0x100000588     ; outer exit when i > 2
0x100000514  mov   w8, #0x1        ; j = 1
0x100000520  ldr   w8, [sp, #0x4]
0x100000524  subs  w8, w8, #0x2    ; j - 2
0x100000528  b.gt  0x100000574     ; inner exit when j > 2
0x100000564  ldr   w8, [sp, #0x4]
0x100000568  add   w8, w8, #0x1    ; j++
0x100000570  b     0x100000520     ; inner back edge
0x100000578  ldr   w8, [sp, #0x8]
0x10000057c  add   w8, w8, #0x1    ; i++
0x100000584  b     0x100000504     ; outer back edge
```

The two counters live in different stack slots, and each loop has its own
back edge.

### Change at runtime

```
(lldb) expression i = 2
(lldb) continue
```

Output:

```
2,1 2,2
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
2. Directory `~/book`, name `ch55`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch55/nested`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `nested`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `','`.
2. Follow the reference to `main`.

### Step 6: Patch the outer bound

The outer comparison is at `0x100000508`. Changing 2 to 3 makes the outer
loop run for `i = 1, 2, 3`, while the inner loop still runs twice.

1. Press `G` → `0x100000508`.
2. Right-click `subs w8, w8, #0x2`.
3. **Patch Instruction** → `subs w8, w8, #0x3`.
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch55/nested-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch55
chmod +x nested-patched
codesign --remove-signature nested-patched
codesign -s - nested-patched
xattr -d com.apple.quarantine nested-patched 2>/dev/null
./nested-patched
```

Output:

```
1,1 1,2 2,1 2,2 3,1 3,2
```

Verify the patched instruction:

```sh
otool -tV nested-patched | grep 100000508
```

```
0000000100000508	subs	w8, w8, #0x3
```

---

## Key takeaways

- The inner loop runs completely for each outer iteration.
- Each loop has its own counter and back edge.
- Patching the outer bound multiplies the output by the inner count.
- Both counters are visible in `frame variable`.

---

## Exercises

1. Patch the inner bound at `0x100000524` to 3. What prints?
2. Set `j = 2` at runtime. Which pairs print?
3. Change the outer loop to `i <= 3` in the source and compare.
4. Explain the total number of lines for `i <= 3` and `j <= 4`.

---

**Next:** [Chapter 56 — C++ For Loop: The foreach Loop](chapter-56-cpp-for-loop-foreach.md)
