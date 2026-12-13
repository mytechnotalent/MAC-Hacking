# Chapter 58 — C++ Break/Continue

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_break.asp>
>
> **Learning objectives**
> - Use `break` to leave a loop early.
> - Use `continue` to skip the rest of one iteration.
> - See both become branches to different targets.
> - Patch the break condition in Ghidra and re-sign.

---

## Part A — The Lesson

`break` exits the nearest loop or switch immediately:

```cpp
for (int i = 0; i < 10; i++) {
    if (i == 4) {
        break;
    }
    cout << i << " ";
}
```

Output:

```
0 1 2 3
```

When `i` reaches 4, the loop ends and execution continues after the loop.

`continue` skips the rest of the current iteration and jumps to the update
step:

```cpp
for (int i = 0; i < 6; i++) {
    if (i == 3) {
        continue;
    }
    cout << i << " ";
}
```

Output:

```
0 1 2 4 5
```

The value 3 is never printed, but the loop keeps going.

The two statements have different destinations:

- `break` jumps past the loop.
- `continue` jumps to the loop's update/condition code.

Inside nested loops, both affect only the innermost loop.

---

## Part B — Build and Run

Use `book/examples/ch58/break_continue.cpp`:

```cpp
for (int i = 0; i < 10; i++) {
    if (i == 4) {
        break;
    }
    cout << i << " ";
}
cout << endl;

for (int i = 0; i < 6; i++) {
    if (i == 3) {
        continue;
    }
    cout << i << " ";
}
cout << endl;
```

Build and run:

```sh
cd book/examples/ch58
clang++ -g -O0 -o break_continue break_continue.cpp
./break_continue
```

Output:

```
0 1 2 3
0 1 2 4 5
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch58
lldb ./break_continue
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

Key instructions for the first loop:

```
0x100000504  subs  w8, w8, #0xa    ; i - 10
0x100000508  b.ge  0x100000554     ; normal loop exit
0x100000514  subs  w8, w8, #0x4    ; i - 4
0x100000518  b.ne  0x100000524     ; not 4 -> print
0x100000520  b     0x100000554     ; break -> loop exit
```

Key instructions for the second loop:

```
0x100000574  subs  w8, w8, #0x6    ; i - 6
0x100000578  b.ge  0x1000005c4     ; normal loop exit
0x100000584  subs  w8, w8, #0x3    ; i - 3
0x100000588  b.ne  0x100000594     ; not 3 -> print
0x100000590  b     0x1000005b4     ; continue -> skip to i++
```

Both the normal exit and `break` target `0x100000554` in the first loop. In
the second loop, `continue` targets the increment at `0x1000005b4`, not the
loop exit.

### Change at runtime

```
(lldb) expression i = 8
(lldb) continue
```

Output:

```
8 9
0 1 2 4 5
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
2. Directory `~/book`, name `ch58`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch58/break_continue`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `break_continue`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `' '`.
2. Follow the reference to `main`.

### Step 6: Patch the break condition

The break test is at `0x100000514`. Changing 4 to 2 makes the loop stop at
`i == 2`, so only 0 and 1 print.

1. Press `G` → `0x100000514`.
2. Right-click `subs w8, w8, #0x4`.
3. **Patch Instruction** → `subs w8, w8, #0x2`.
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch58/break_continue-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch58
chmod +x break_continue-patched
codesign --remove-signature break_continue-patched
codesign -s - break_continue-patched
xattr -d com.apple.quarantine break_continue-patched 2>/dev/null
./break_continue-patched
```

Output:

```
0 1
0 1 2 4 5
```

Verify the patched instruction:

```sh
otool -tV break_continue-patched | grep 100000514
```

```
0000000100000514	subs	w8, w8, #0x2
```

---

## Key takeaways

- `break` branches to the loop exit.
- `continue` branches to the increment, then the condition.
- The normal exit condition still exists separately from `break`.
- Patching the break comparison changes where the loop stops.

---

## Exercises

1. Patch the break constant to 0. What does the first line print?
2. Patch the `continue` test at `0x100000584` from 3 to 5. What prints?
3. Patch the normal loop exit at `0x100000508` from `b.ge` to `b.gt`.
   What changes?
4. Explain why `break` and the normal loop exit share a target.

---

**Next:** [Chapter 59 — C++ Arrays: Arrays](chapter-59-cpp-arrays-arrays.md)
