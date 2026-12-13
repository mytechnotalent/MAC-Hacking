# Chapter 45 — C++ If...Else: else if

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_conditions_elseif.asp>
>
> **Learning objectives**
> - Build a multi-way decision with `else if`.
> - Understand that the tests run in order and stop at the first match.
> - See each test become its own `subs` and branch.
> - Patch a later test in Ghidra and re-sign.

---

## Part A — The Lesson

`else if` adds another condition after a failed `if`:

```cpp
if (condition1) {
    // first choice
} else if (condition2) {
    // second choice
} else {
    // none matched
}
```

The tests run top to bottom. The first true condition wins; the rest are
skipped. The final `else` is optional and runs only when every test failed.

A grading example:

```cpp
int score = 75;

if (score >= 90) {
    cout << "Grade A";
} else if (score >= 75) {
    cout << "Grade B";
} else {
    cout << "Grade C";
}
```

`75 >= 90` is false, `75 >= 75` is true, so the program prints `Grade B`.
Order matters: if the second test came first, a score of 95 would also match
`>= 75` and never reach the `A` case.

---

## Part B — Build and Run

Use `book/examples/ch45/else_if.cpp`:

```cpp
int score = 75;
if (score >= 90) {
    cout << "Grade A" << endl;
} else if (score >= 75) {
    cout << "Grade B" << endl;
} else {
    cout << "Grade C" << endl;
}
```

Build and run:

```sh
cd book/examples/ch45
clang++ -g -O0 -o else_if else_if.cpp
./else_if
```

Output:

```
Grade B
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch45
lldb ./else_if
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
(int) score = 75
```

Key instructions:

```
0x1000004f8  mov   w8, #0x4b        ; score = 75
0x100000500  ldr   w8, [sp, #0x8]
0x100000504  subs  w8, w8, #0x5a    ; score - 90
0x100000508  b.lt  0x100000534      ; failed: try next test
0x100000534  ldr   w8, [sp, #0x8]
0x100000538  subs  w8, w8, #0x4b    ; score - 75
0x10000053c  b.lt  0x100000568      ; failed: Grade C
```

Each `else if` is another compare-and-branch pair.

### Change at runtime

```
(lldb) expression score = 95
(lldb) continue
```

Output:

```
Grade A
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
2. Directory `~/book`, name `ch45`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch45/else_if`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `else_if`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `Grade B`.
2. Follow the reference to `main`.

### Step 6: Patch the second test

The second comparison is at `0x100000538`. Changing 75 to 80 makes
`score = 75` fail the `B` test, so control reaches `Grade C`.

1. Press `G` → `0x100000538`.
2. Right-click `subs w8, w8, #0x4b`.
3. **Patch Instruction** → `subs w8, w8, #0x50`.
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch45/else_if-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch45
chmod +x else_if-patched
codesign --remove-signature else_if-patched
codesign -s - else_if-patched
xattr -d com.apple.quarantine else_if-patched 2>/dev/null
./else_if-patched
```

Output:

```
Grade C
```

Verify the patched instruction:

```sh
otool -tV else_if-patched | grep 100000538
```

```
0000000100000538	subs	w8, w8, #0x50
```

---

## Key takeaways

- `else if` is a chain of ordered tests.
- Only the first true branch runs.
- Each test is implemented as a comparison and a conditional branch.
- Patching a later boundary can send the value to the final `else`.

---

## Exercises

1. Patch the first test at `0x100000504` from `#0x5a` to `#0x28` (40).
   Which grade prints for 75?
2. Patch `0x100000538` from 75 to 100. What prints?
3. Set `score = 89` at runtime. Which grade prints?
4. Reorder the tests in the source and compare the output for 95.

---

**Next:** [Chapter 46 — C++ If...Else: Short hand if..else](chapter-46-cpp-if-else-short-hand.md)
