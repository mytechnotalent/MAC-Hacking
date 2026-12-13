# Chapter 54 — C++ For Loop: For Loop

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_for_loop.asp>
>
> **Learning objectives**
> - Write a `for` loop with initialization, condition, and increment.
> - See the three parts in one line of source.
> - Map the loop to a condition, a body, an update, and a back edge.
> - Patch the loop bound in Ghidra and re-sign.

---

## Part A — The Lesson

A `for` loop packs the loop control into one statement:

```cpp
for (initialization; condition; increment) {
    // body
}
```

The counting example:

```cpp
for (int i = 0; i < 5; i++) {
    cout << i << " ";
}
```

Output:

```
0 1 2 3 4
```

Execution order:

1. Run the initialization once (`int i = 0`).
2. Test the condition (`i < 5`).
3. If true, run the body.
4. Run the increment (`i++`).
5. Go back to step 2.

The equivalent `while` form is:

```cpp
int i = 0;
while (i < 5) {
    cout << i << " ";
    i++;
}
```

Use `for` when the number of iterations is known or the counter is local to
the loop. Use `while` when the loop depends on a condition that is not a
simple counter.

The loop variable declared in the `for` header is scoped to the loop in
modern C++.

---

## Part B — Build and Run

Use `book/examples/ch54/for.cpp`:

```cpp
for (int i = 0; i < 5; i++) {
    cout << i << " ";
}
cout << endl;
```

Build and run:

```sh
cd book/examples/ch54
clang++ -g -O0 -o for for.cpp
./for
```

Output:

```
0 1 2 3 4
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch54
lldb ./for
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
0x1000004f8  str   wzr, [sp, #0x8]  ; i = 0
0x100000500  ldr   w8, [sp, #0x8]
0x100000504  subs  w8, w8, #0x5     ; i - 5
0x100000508  b.ge  0x100000540      ; exit when i >= 5
0x100000510  ldr   w1, [sp, #0x8]   ; print i
0x100000530  ldr   w8, [sp, #0x8]
0x100000534  add   w8, w8, #0x1     ; i++
0x100000538  str   w8, [sp, #0x8]
0x10000053c  b     0x100000500      ; back edge
```

The initialization runs once; the condition and update run every iteration.

### Change at runtime

```
(lldb) expression i = 2
(lldb) continue
```

Output:

```
2 3 4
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
2. Directory `~/book`, name `ch54`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch54/for`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `for`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `' '`.
2. Follow the reference to `main`.

### Step 6: Patch the condition

At `0x100000504` the loop computes `i - 5`. Changing 5 to 3 makes it stop at
`i = 3`.

1. Press `G` → `0x100000504`.
2. Right-click `subs w8, w8, #0x5`.
3. **Patch Instruction** → `subs w8, w8, #0x3`.
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch54/for-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch54
chmod +x for-patched
codesign --remove-signature for-patched
codesign -s - for-patched
xattr -d com.apple.quarantine for-patched 2>/dev/null
./for-patched
```

Output:

```
0 1 2
```

Verify the patched instruction:

```sh
otool -tV for-patched | grep 100000504
```

```
0000000100000504	subs	w8, w8, #0x3
```

---

## Key takeaways

- A `for` header contains initialization, condition, and increment.
- Initialization runs once; condition and update run each pass.
- The increment sits on the back edge of the assembly loop.
- The bound is a comparison immediate that is easy to patch.

---

## Exercises

1. Patch the condition to 0. What prints?
2. Patch the increment at `0x100000534` from 1 to 2. What prints?
3. Set `i = 4` at runtime. What prints?
4. Rewrite the loop as a `while` and compare the two disassemblies.

---

**Next:** [Chapter 55 — C++ For Loop: Nested Loops](chapter-55-cpp-for-loop-nested.md)
