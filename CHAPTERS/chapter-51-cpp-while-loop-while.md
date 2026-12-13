# Chapter 51 — C++ While Loop: While Loop

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_while_loop.asp>
>
> **Learning objectives**
> - Write a `while` loop with initialization, condition, and update.
> - Understand that the condition is checked before every iteration.
> - See the loop as a compare, an exit branch, and a back edge.
> - Patch the loop bound in Ghidra and re-sign.

---

## Part A — The Lesson

A `while` loop repeats a block as long as its condition is true:

```cpp
while (condition) {
    // body
}
```

The condition is tested before the first iteration. If it is false at the
start, the body never runs.

A counting loop needs three pieces:

```cpp
int i = 0;          // initialize
while (i < 5) {     // test
    cout << i << " ";
    i++;            // update
}
```

Output:

```
0 1 2 3 4
```

Forgetting the update creates an infinite loop. The loop variable must
eventually make the condition false.

`while` is a good fit when the number of iterations is not known in advance,
such as reading input until a sentinel value arrives.

---

## Part B — Build and Run

Use `book/examples/ch51/while.cpp`:

```cpp
int i = 0;
while (i < 5) {
    cout << i << " ";
    i++;
}
cout << endl;
```

Build and run:

```sh
cd book/examples/ch51
clang++ -g -O0 -o while while.cpp
./while
```

Output:

```
0 1 2 3 4
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch51
lldb ./while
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
0x100000500  ldr   w8, [sp, #0x8]
0x100000504  subs  w8, w8, #0x5    ; i - 5
0x100000508  b.ge  0x10000053c     ; exit when i >= 5
0x100000510  ldr   w1, [sp, #0x8]  ; print i
0x10000052c  ldr   w8, [sp, #0x8]
0x100000530  add   w8, w8, #0x1    ; i++
0x100000534  str   w8, [sp, #0x8]
0x100000538  b     0x100000500     ; back edge
```

The back edge at `0x100000538` makes this a loop.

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
2. Directory `~/book`, name `ch51`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch51/while`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `while`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `' '`.
2. Follow the reference to `main`.

### Step 6: Patch the loop bound

At `0x100000504` the loop computes `i - 5`. Changing 5 to 3 makes the loop
stop after printing 0, 1, and 2.

1. Press `G` → `0x100000504`.
2. Right-click `subs w8, w8, #0x5`.
3. **Patch Instruction** → `subs w8, w8, #0x3`.
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch51/while-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch51
chmod +x while-patched
codesign --remove-signature while-patched
codesign -s - while-patched
xattr -d com.apple.quarantine while-patched 2>/dev/null
./while-patched
```

Output:

```
0 1 2
```

Verify the patched instruction:

```sh
otool -tV while-patched | grep 100000504
```

```
0000000100000504	subs	w8, w8, #0x3
```

---

## Key takeaways

- `while` tests before each iteration.
- The machine form is a condition check, an exit branch, and a back edge.
- `i++` is an `add` followed by a store.
- Lowering the bound reduces the number of iterations.

---

## Exercises

1. Patch the bound to 0. What prints?
2. Patch the `b.ge` exit branch to `b.gt`. What changes for `i = 0`?
3. Set `i = 5` at runtime. Does the body run?
4. Remove `i++` from the source and explain the resulting behavior.

---

**Next:** [Chapter 52 — C++ While Loop: Do/While Loop](chapter-52-cpp-while-loop-do-while.md)
