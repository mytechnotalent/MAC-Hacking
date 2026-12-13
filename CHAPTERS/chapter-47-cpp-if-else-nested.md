# Chapter 47 — C++ If...Else: Nested if

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_conditions_nested.asp>
>
> **Learning objectives**
> - Place an `if` inside another `if`.
> - Understand that the inner test runs only after the outer test succeeds.
> - See two comparison/branch pairs in one function.
> - Patch the inner comparison in Ghidra and re-sign.

---

## Part A — The Lesson

A nested `if` is an `if` statement inside another `if` block:

```cpp
if (outerCondition) {
    if (innerCondition) {
        // both are true
    } else {
        // outer true, inner false
    }
} else {
    // outer false
}
```

The W3Schools example uses two variables:

```cpp
int x = 20;
int y = 30;

if (x > 10) {
    if (y > 25) {
        cout << "Both conditions are true";
    } else {
        cout << "x > 10 but y <= 25";
    }
} else {
    cout << "x <= 10";
}
```

`x > 10` is true, so the inner test runs. `y > 25` is true, so the first
message prints. The outer `else` is skipped entirely.

Nesting is useful for dependent checks: only test `y` after `x` is known to
be acceptable. Deep nesting becomes hard to read; later chapters use logical
operators to flatten simple combinations.

---

## Part B — Build and Run

Use `book/examples/ch47/nested.cpp`:

```cpp
int x = 20;
int y = 30;
if (x > 10) {
    if (y > 25) {
        cout << "Both conditions are true" << endl;
    } else {
        cout << "x > 10 but y <= 25" << endl;
    }
} else {
    cout << "x <= 10" << endl;
}
```

Build and run:

```sh
cd book/examples/ch47
clang++ -g -O0 -o nested nested.cpp
./nested
```

Output:

```
Both conditions are true
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch47
lldb ./nested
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

Two `next` commands are needed to pass both initializations. `frame variable`:

```
(int) x = 20
(int) y = 30
```

Key instructions:

```
0x100000508  ldr   w8, [sp, #0x8]
0x10000050c  subs  w8, w8, #0xa      ; x - 10
0x100000510  b.le  0x100000574      ; x <= 10 -> outer else
0x100000518  ldr   w8, [sp, #0x4]
0x10000051c  subs  w8, w8, #0x19     ; y - 25
0x100000520  b.le  0x10000054c      ; y <= 25 -> inner else
```

The inner test is only reached when the outer branch falls through.

### Change at runtime

```
(lldb) expression x = 5
(lldb) continue
```

Output:

```
x <= 10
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
2. Directory `~/book`, name `ch47`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch47/nested`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `nested`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `Both conditions`.
2. Follow the reference to `main`.

### Step 6: Patch the inner test

At `0x10000051c` the program computes `y - 25`. Raising the constant to 40
makes `y > 25` behave as `y > 40`; with `y = 30` the inner else runs.

1. Press `G` → `0x10000051c`.
2. Right-click `subs w8, w8, #0x19`.
3. **Patch Instruction** → `subs w8, w8, #0x28`.
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch47/nested-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch47
chmod +x nested-patched
codesign --remove-signature nested-patched
codesign -s - nested-patched
xattr -d com.apple.quarantine nested-patched 2>/dev/null
./nested-patched
```

Output:

```
x > 10 but y <= 25
```

Verify the patched instruction:

```sh
otool -tV nested-patched | grep 10000051c
```

```
000000010000051c	subs	w8, w8, #0x28
```

---

## Key takeaways

- A nested `if` runs only after the outer condition succeeds.
- The compiler emits one comparison/branch pair per level.
- The outer else target skips both the inner test and its bodies.
- Patching the inner constant changes only the inner decision.

---

## Exercises

1. Patch the outer comparison at `0x10000050c` from 10 to 25. What prints?
2. Patch `0x100000520` from `b.le` to `b.gt`. What prints for `y = 30`?
3. Set `y = 20` at runtime. Which message prints?
4. Rewrite the nested test as `x > 10 && y > 25` and compare the assembly.

---

**Next:** [Chapter 48 — C++ If...Else: Logical Operators](chapter-48-cpp-if-else-logical.md)
