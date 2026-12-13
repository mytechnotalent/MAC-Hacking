# Chapter 48 — C++ If...Else: Logical Operators

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_conditions_logical.asp>
>
> **Learning objectives**
> - Combine conditions with `&&`, `||`, and `!`.
> - Understand short-circuit evaluation inside an `if`.
> - See logical conditions become several compares and branches.
> - Patch the second comparison in Ghidra and re-sign.

---

## Part A — The Lesson

Logical operators let one `if` test more than one thing:

```cpp
&&   // AND: both sides must be true
||   // OR: at least one side must be true
!    // NOT: reverses a boolean
```

A working-age check:

```cpp
int age = 25;

if (age > 18 && age < 65) {
    cout << "Working age";
} else {
    cout << "Not working age";
}
```

Both parts are true for 25, so the first message prints.

`&&` and `||` short-circuit:

- In `A && B`, if `A` is false, `B` is not evaluated.
- In `A || B`, if `A` is true, `B` is not evaluated.

That matters when the right side has side effects or would be unsafe for
some values. For example, `ptr != nullptr && ptr->value > 0` never
dereferences a null pointer.

You can also negate a test:

```cpp
if (!isLoggedIn) {
    cout << "Please log in";
}
```

---

## Part B — Build and Run

Use `book/examples/ch48/logical.cpp`:

```cpp
int age = 25;
if (age > 18 && age < 65) {
    cout << "Working age" << endl;
} else {
    cout << "Not working age" << endl;
}
```

Build and run:

```sh
cd book/examples/ch48
clang++ -g -O0 -o logical logical.cpp
./logical
```

Output:

```
Working age
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch48
lldb ./logical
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
(int) age = 25
```

Key instructions:

```
0x1000004f8  mov   w8, #0x19        ; age = 25
0x100000504  subs  w8, w8, #0x12    ; age - 18
0x100000508  b.le  0x100000544      ; age <= 18 -> else (short-circuit)
0x100000510  ldr   w8, [sp, #0x8]
0x100000514  subs  w8, w8, #0x41    ; age - 65
0x100000518  b.ge  0x100000544      ; age >= 65 -> else
```

The first branch skips the second comparison when the left side of `&&` is
false. That is short-circuit evaluation in machine code.

### Change at runtime

```
(lldb) expression age = 70
(lldb) continue
```

Output:

```
Not working age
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
2. Directory `~/book`, name `ch48`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch48/logical`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `logical`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `Working age`.
2. Follow the reference to `main`.

### Step 6: Patch the upper bound

The second test compares `age` with 65 at `0x100000514`. Changing 65 to 20
makes `age < 65` behave as `age < 20`, which is false for 25.

1. Press `G` → `0x100000514`.
2. Right-click `subs w8, w8, #0x41`.
3. **Patch Instruction** → `subs w8, w8, #0x14`.
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch48/logical-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch48
chmod +x logical-patched
codesign --remove-signature logical-patched
codesign -s - logical-patched
xattr -d com.apple.quarantine logical-patched 2>/dev/null
./logical-patched
```

Output:

```
Not working age
```

Verify the patched instruction:

```sh
otool -tV logical-patched | grep 100000514
```

```
0000000100000514	subs	w8, w8, #0x14
```

---

## Key takeaways

- `&&` requires both comparisons to succeed.
- The compiler places a branch after the first test for short-circuiting.
- `||` is similar but branches when the left side is true.
- Patching either bound narrows or widens the accepted range.

---

## Exercises

1. Change the second test to 30. What prints for `age = 25`?
2. Change `&&` to `||` in the source and compare the branches.
3. Set `age = 18` at runtime. Which message prints, and why?
4. Patch the first comparison to 30. Does the second test still run?

---

**Next:** [Chapter 49 — C++ If...Else: Real-Life Examples](chapter-49-cpp-if-else-real-life.md)
