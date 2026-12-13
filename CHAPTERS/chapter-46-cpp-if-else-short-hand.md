# Chapter 46 — C++ If...Else: Short hand if..else

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_conditions_shorthand.asp>
>
> **Learning objectives**
> - Write the ternary operator `condition ? trueValue : falseValue`.
> - Use it to choose between two values in one expression.
> - See it compile to `subs` plus `csel`.
> - Patch the comparison in Ghidra and re-sign.

---

## Part A — The Lesson

The short-hand form of `if...else` is the ternary operator:

```cpp
variable = (condition) ? valueIfTrue : valueIfFalse;
```

It is an expression, so it produces a value. The W3Schools example:

```cpp
int time = 20;
string result = (time < 18) ? "Good day." : "Good evening.";
cout << result;
```

`20 < 18` is false, so `result` becomes `"Good evening."`.

The same logic with a full statement is:

```cpp
string result;
if (time < 18) {
    result = "Good day.";
} else {
    result = "Good evening.";
}
```

Use the ternary form for short, simple choices. For longer blocks, a normal
`if...else` is easier to read.

---

## Part B — Build and Run

Use `book/examples/ch46/short_hand.cpp`:

```cpp
int time = 20;
string result = (time < 18) ? "Good day." : "Good evening.";
cout << "Time: " << time << endl;
cout << result << endl;
```

Build and run:

```sh
cd book/examples/ch46
clang++ -g -O0 -o short_hand short_hand.cpp
./short_hand
```

Output:

```
Time: 20
Good evening.
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch46
lldb ./short_hand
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
(std::string) result = ""
```

`result` is still empty because the breakpoint is before the ternary is
evaluated.

Key instructions:

```
0x1000004f8  mov   w8, #0x14        ; time = 20
0x100000500  ldur  w10, [x29, #-0x8]
0x100000508  add   x9, x9, #0x2d6    ; "Good evening."
0x100000510  add   x8, x8, #0x2cc    ; "Good day."
0x100000514  subs  w10, w10, #0x12   ; time - 18
0x100000518  csel  x1, x8, x9, lt    ; pick pointer by condition
```

`csel` is a conditional select: it copies one of two registers based on the
flags, with no branch.

### Change at runtime

```
(lldb) expression time = 10
(lldb) continue
```

Output:

```
Time: 10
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
2. Directory `~/book`, name `ch46`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch46/short_hand`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `short_hand`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `Good day.`.
2. Follow the reference to `main`.

### Step 6: Patch the comparison

Changing the constant at `0x100000514` from 18 to 25 makes `time < 18`
behave as `time < 25`, so `time = 20` selects the day string.

1. Press `G` → `0x100000514`.
2. Right-click `subs w10, w10, #0x12`.
3. **Patch Instruction** → `subs w10, w10, #0x19`.
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch46/short_hand-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch46
chmod +x short_hand-patched
codesign --remove-signature short_hand-patched
codesign -s - short_hand-patched
xattr -d com.apple.quarantine short_hand-patched 2>/dev/null
./short_hand-patched
```

Output:

```
Time: 20
Good day.
```

Verify the patched instruction:

```sh
otool -tV short_hand-patched | grep 100000514
```

```
0000000100000514	subs	w10, w10, #0x19
```

---

## Key takeaways

- The ternary operator is an expression, not a statement.
- Both result values are addressed, then `csel` picks one using the flags.
- No branch is required for a simple choice.
- Patching the comparison constant flips the selected string.

---

## Exercises

1. Patch `0x100000514` to `subs w10, w10, #0x0`. Which string is selected?
2. Rewrite the example as an `if...else` and compare the disassembly.
3. Set `time = 18` at runtime. Which string prints?
4. Why does the compiler build both string addresses before `csel`?

---

**Next:** [Chapter 47 — C++ If...Else: Nested if](chapter-47-cpp-if-else-nested.md)
