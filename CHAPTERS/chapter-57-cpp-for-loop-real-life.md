# Chapter 57 — C++ For Loop: Real-Life Examples

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_for_loop_reallife.asp>
>
> **Learning objectives**
> - Use a `for` loop to compute a running total.
> - See the accumulator and counter in separate stack slots.
> - Change the counter at runtime and watch the sum change.
> - Patch the loop limit in Ghidra and re-sign.

---

## Part A — The Lesson

A `for` loop is a natural fit for a known number of additions:

```cpp
int sum = 0;

for (int i = 1; i <= 10; i++) {
    sum += i;
}

cout << "Sum: " << sum;
```

Output:

```
Sum: 55
```

The loop adds 1 through 10. Gauss's formula gives the same answer:
`n * (n + 1) / 2 = 10 * 11 / 2 = 55`.

The pieces are:

- `sum` starts at 0 and survives the loop.
- `i` starts at 1 and is local to the loop.
- The condition is `i <= 10`, so 10 is included.
- `sum += i` updates the total before `i++`.

The same pattern can compute an average by dividing by the count afterward,
or a factorial by multiplying instead of adding.

---

## Part B — Build and Run

Use `book/examples/ch57/for_real_life.cpp`:

```cpp
int sum = 0;
for (int i = 1; i <= 10; i++) {
    sum += i;
}
cout << "Sum: " << sum << endl;
```

Build and run:

```sh
cd book/examples/ch57
clang++ -g -O0 -o for_real_life for_real_life.cpp
./for_real_life
```

Output:

```
Sum: 55
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch57
lldb ./for_real_life
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) next
(lldb) next
(lldb) frame variable
(lldb) disassemble --name main
```

Two `next` commands are needed to pass `sum = 0` and `i = 1`. `frame variable`:

```
(int) sum = 0
(int) i = 1
```

Key instructions:

```
0x1000004f8  str   wzr, [sp, #0x8]  ; sum = 0
0x1000004fc  mov   w8, #0x1         ; i = 1
0x10000050c  subs  w8, w8, #0xa     ; i - 10
0x100000510  b.gt  0x10000053c      ; exit when i > 10
0x100000518  ldr   w9, [sp, #0x4]   ; i
0x10000051c  ldr   w8, [sp, #0x8]   ; sum
0x100000520  add   w8, w8, w9       ; sum + i
0x100000524  str   w8, [sp, #0x8]
0x10000052c  ldr   w8, [sp, #0x4]
0x100000530  add   w8, w8, #0x1     ; i++
0x100000538  b     0x100000508      ; back edge
```

### Change at runtime

```
(lldb) expression i = 9
(lldb) continue
```

Output:

```
Sum: 19
```

Only 9 and 10 are added, because the loop resumes from `i = 9`.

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
2. Directory `~/book`, name `ch57`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch57/for_real_life`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `for_real_life`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `Sum: `.
2. Follow the reference to `main`.

### Step 6: Patch the limit

The loop compares `i` with 10 at `0x10000050c`. Changing 10 to 5 sums
1 through 5, which is 15.

1. Press `G` → `0x10000050c`.
2. Right-click `subs w8, w8, #0xa`.
3. **Patch Instruction** → `subs w8, w8, #0x5`.
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch57/for_real_life-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch57
chmod +x for_real_life-patched
codesign --remove-signature for_real_life-patched
codesign -s - for_real_life-patched
xattr -d com.apple.quarantine for_real_life-patched 2>/dev/null
./for_real_life-patched
```

Output:

```
Sum: 15
```

Verify the patched instruction:

```sh
otool -tV for_real_life-patched | grep 10000050c
```

```
000000010000050c	subs	w8, w8, #0x5
```

---

## Key takeaways

- `sum` is a stack slot that persists across iterations.
- `i` is a second stack slot used for the condition and update.
- The accumulator is read, added, and written back each pass.
- Changing the limit changes the total without touching the formula.

---

## Exercises

1. Patch the limit to 100. What sum prints?
2. Patch the start at `0x1000004fc` to 5. What sum prints?
3. Set `sum = 50` at runtime. What is the final total?
4. Explain why the loop exits on `i > 10` rather than `i >= 10`.

---

**Next:** [Chapter 58 — C++ Break/Continue](chapter-58-cpp-break-continue.md)
