# Chapter 53 — C++ While Loop: Real-Life Examples

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_while_loop_reallife.asp>
>
> **Learning objectives**
> - Use a `while` loop to accumulate a running total.
> - Separate initialization, loop body, and update.
> - See an accumulator in a stack slot.
> - Patch the loop limit in Ghidra and re-sign.

---

## Part A — The Lesson

A common real use of `while` is accumulation: add values until a limit is
reached.

```cpp
int n = 5;
int sum = 0;
int i = 1;

while (i <= n) {
    sum += i;
    i++;
}

cout << "Sum 1 to " << n << ": " << sum;
```

The loop adds `1 + 2 + 3 + 4 + 5`, so the output is:

```
Sum 1 to 5: 15
```

Three variables have distinct jobs:

- `n` is the limit and does not change.
- `sum` is the accumulator.
- `i` is the counter.

`sum += i` is shorthand for `sum = sum + i`. The order inside the body
matters: add first, then increment. Swapping them would skip the first value
or add one extra value depending on the starting point.

The same pattern computes totals, averages, factorials, and running scores.

---

## Part B — Build and Run

Use `book/examples/ch53/while_real_life.cpp`:

```cpp
int n = 5;
int sum = 0;
int i = 1;
while (i <= n) {
    sum += i;
    i++;
}
cout << "Sum 1 to " << n << ": " << sum << endl;
```

Build and run:

```sh
cd book/examples/ch53
clang++ -g -O0 -o while_real_life while_real_life.cpp
./while_real_life
```

Output:

```
Sum 1 to 5: 15
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch53
lldb ./while_real_life
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) next
(lldb) next
(lldb) next
(lldb) frame variable
(lldb) disassemble --name main
```

Three `next` commands pass all initializations. `frame variable`:

```
(int) n = 5
(int) sum = 0
(int) i = 1
```

Key instructions:

```
0x1000004f8  mov   w8, #0x5        ; n = 5
0x100000504  mov   w8, #0x1        ; i = 1
0x100000518  subs  w8, w8, w9      ; i - n
0x10000051c  b.gt  0x100000544     ; exit when i > n
0x10000052c  add   w8, w8, w9      ; sum + i
0x100000530  str   w8, [sp, #0x4]  ; store sum
0x100000538  add   w8, w8, #0x1    ; i++
0x100000540  b     0x100000510     ; back edge
```

### Change at runtime

```
(lldb) expression n = 3
(lldb) continue
```

Output:

```
Sum 1 to 3: 6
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
2. Directory `~/book`, name `ch53`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch53/while_real_life`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `while_real_life`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `Sum 1 to`.
2. Follow the reference to `main`.

### Step 6: Patch the limit

The limit is loaded at `0x1000004f8`. Changing 5 to 10 makes the loop add
1 through 10, which is 55.

1. Press `G` → `0x1000004f8`.
2. Right-click `mov w8, #0x5`.
3. **Patch Instruction** → `mov w8, #0xa`.
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch53/while_real_life-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch53
chmod +x while_real_life-patched
codesign --remove-signature while_real_life-patched
codesign -s - while_real_life-patched
xattr -d com.apple.quarantine while_real_life-patched 2>/dev/null
./while_real_life-patched
```

Output:

```
Sum 1 to 10: 55
```

Verify the patched instruction:

```sh
otool -tV while_real_life-patched | grep 1000004f8
```

```
00000001000004f8	mov	w8, #0xa
```

---

## Key takeaways

- An accumulator lives in a stack slot and is updated each iteration.
- The limit `n` is loaded into a register for the comparison.
- The loop exits when `i > n`, not when `i == n`.
- Raising the limit changes both the printed limit and the sum.

---

## Exercises

1. Patch the limit to 100. What sum prints?
2. Set `i = 5` at runtime with `n = 5`. What is the sum?
3. Change the source to start at 0 and run. What changes?
4. Explain why the comparison is `b.gt` rather than `b.ge`.

---

**Next:** [Chapter 54 — C++ For Loop: For Loop](chapter-54-cpp-for-loop-for.md)
