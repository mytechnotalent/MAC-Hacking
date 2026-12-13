# Chapter 43 — C++ If...Else: if

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_conditions.asp>
>
> **Learning objectives**
> - Write an `if` statement and run a block only when a condition is true.
> - Use a comparison or a boolean variable as the condition.
> - See `if` become `subs` plus a conditional branch.
> - Patch the comparison immediate in Ghidra and re-sign.

---

## Part A — The Lesson

An `if` statement runs a block when its condition is true:

```cpp
if (condition) {
    // runs only when condition is true
}
```

`if` must be lowercase. The condition can be a comparison:

```cpp
int x = 20;
int y = 18;

if (x > y) {
    cout << "x is greater than y";
}
```

Because `20 > 18` is true, the message prints. The comparison operators are
`<`, `<=`, `>`, `>=`, `==`, and `!=`.

The condition can also be stored in a `bool` first:

```cpp
bool isGreater = (x > y);

if (isGreater) {
    cout << "x is greater than y";
}
```

If the condition is false, the block is skipped and execution continues after
the closing brace. The braces are optional for a single statement, but using
them avoids mistakes.

---

## Part B — Build and Run

Use `book/examples/ch43/if.cpp`:

```cpp
int x = 20;
if (x > 18) {
    cout << "x is greater than 18" << endl;
}
cout << "Done" << endl;
```

Build and run:

```sh
cd book/examples/ch43
clang++ -g -O0 -o if if.cpp
./if
```

Output:

```
x is greater than 18
Done
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch43
lldb ./if
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) next
(lldb) frame variable
(lldb) disassemble --name main
```

`frame variable` shows the initialized local:

```
(int) x = 20
```

Key instructions:

```
0x1000004f8  mov   w8, #0x14        ; x = 20
0x1000004fc  str   w8, [sp, #0x8]
0x100000500  ldr   w8, [sp, #0x8]
0x100000504  subs  w8, w8, #0x12    ; x - 18
0x100000508  b.le  0x100000534      ; skip block if x <= 18
0x10000050c  b     0x100000510      ; enter the if body
```

### Change at runtime

```
(lldb) expression x = 10
(lldb) continue
```

Output:

```
Done
```

The block is skipped because `10 > 18` is false.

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
2. Directory `~/book`, name `ch43`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch43/if`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `if`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `x is greater`.
2. Follow the reference to `main`.

### Step 6: Patch the comparison

At `0x100000504` the program computes `x - 18`. Raising the constant to 25
makes the condition false for `x = 20`.

1. Press `G` → `0x100000504`.
2. Right-click `subs w8, w8, #0x12`.
3. **Patch Instruction** → `subs w8, w8, #0x19`.
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch43/if-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch43
chmod +x if-patched
codesign --remove-signature if-patched
codesign -s - if-patched
xattr -d com.apple.quarantine if-patched 2>/dev/null
./if-patched
```

Output:

```
Done
```

Verify the patched instruction:

```sh
otool -tV if-patched | grep 100000504
```

```
0000000100000504	subs	w8, w8, #0x19
```

---

## Key takeaways

- `if` evaluates a condition and branches over the block when it is false.
- The comparison becomes `subs`; the branch is `b.le` in this build.
- `next` is needed before changing a local, because the breakpoint stops
  before the assignment.
- Patching the comparison constant changes which block runs.

---

## Exercises

1. Patch `0x100000504` to `subs w8, w8, #0x14` (20). What prints for `x = 20`?
2. Patch the branch at `0x100000508` from `b.le` to `b.gt`. What prints?
3. Change the source to use `bool isGreater` and compare the assembly.
4. Explain why `x = 20` is loaded into `w8` and then stored to the stack.

---

**Next:** [Chapter 44 — C++ If...Else: else](chapter-44-cpp-if-else-else.md)
