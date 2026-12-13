# Chapter 44 — C++ If...Else: else

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_conditions_else.asp>
>
> **Learning objectives**
> - Add an `else` block that runs when the `if` condition is false.
> - See the compiler invert the condition into a branch to the else block.
> - Change the branch target at runtime with LLDB.
> - Patch the comparison in Ghidra and re-sign.

---

## Part A — The Lesson

`else` specifies what runs when the `if` condition is false:

```cpp
if (condition) {
    // condition is true
} else {
    // condition is false
}
```

Exactly one of the two blocks runs. The W3Schools example uses a clock:

```cpp
int time = 20;

if (time < 18) {
    cout << "Good day.";
} else {
    cout << "Good evening.";
}
```

`20 < 18` is false, so the else block prints `Good evening.`

An `else` never has its own condition. If you need another test, use
`else if` (Chapter 45). You can also write the single statement without
braces, but braces are clearer.

---

## Part B — Build and Run

Use `book/examples/ch44/else.cpp`:

```cpp
int time = 20;
if (time < 18) {
    cout << "Good day." << endl;
} else {
    cout << "Good evening." << endl;
}
```

Build and run:

```sh
cd book/examples/ch44
clang++ -g -O0 -o else else.cpp
./else
```

Output:

```
Good evening.
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch44
lldb ./else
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
(int) time = 20
```

Key instructions:

```
0x1000004f8  mov   w8, #0x14        ; time = 20
0x1000004fc  str   w8, [sp, #0x8]
0x100000500  ldr   w8, [sp, #0x8]
0x100000504  subs  w8, w8, #0x12    ; time - 18
0x100000508  b.ge  0x100000534      ; time >= 18 -> else block
0x10000050c  b     0x100000510      ; otherwise -> if block
```

The compiler inverted `time < 18`: `b.ge` jumps to the else code when the
condition is false.

### Change at runtime

```
(lldb) expression time = 10
(lldb) continue
```

Output:

```
Good day.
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
2. Directory `~/book`, name `ch44`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch44/else`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `else`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `Good evening.`.
2. Follow the reference to `main`.

### Step 6: Patch the comparison

`0x100000504` subtracts 18 from `time`. Subtracting 25 instead makes
`time < 18` equivalent to `time < 25`, which is true for `time = 20`.

1. Press `G` → `0x100000504`.
2. Right-click `subs w8, w8, #0x12`.
3. **Patch Instruction** → `subs w8, w8, #0x19`.
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch44/else-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch44
chmod +x else-patched
codesign --remove-signature else-patched
codesign -s - else-patched
xattr -d com.apple.quarantine else-patched 2>/dev/null
./else-patched
```

Output:

```
Good day.
```

Verify the patched instruction:

```sh
otool -tV else-patched | grep 100000504
```

```
0000000100000504	subs	w8, w8, #0x19
```

---

## Key takeaways

- `else` is the fall-through path when the `if` condition is false.
- The compiler often branches to the else block using the inverted condition.
- One comparison decides which of the two blocks runs.
- Patching the comparison switches the output.

---

## Exercises

1. Patch `0x100000504` to `subs w8, w8, #0x1` and run. Which message prints?
2. Patch `b.ge` at `0x100000508` to `b.lt`. What happens for `time = 20`?
3. Change `time` at runtime to 18 and to 17. Which paths run?
4. Explain why the compiler used `b.ge` for `time < 18`.

---

**Next:** [Chapter 45 — C++ If...Else: else if](chapter-45-cpp-if-else-else-if.md)
