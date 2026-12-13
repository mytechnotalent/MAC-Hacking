# Chapter 50 — C++ Switch

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_switch.asp>
>
> **Learning objectives**
> - Write a `switch` with `case`, `break`, and `default`.
> - Understand fall-through and why `break` matters.
> - See a small switch compile to a compare-and-branch chain.
> - Patch the switch value in Ghidra and re-sign.

---

## Part A — The Lesson

A `switch` selects one of several blocks based on an integer or character
value:

```cpp
switch (expression) {
    case value1:
        // code
        break;
    case value2:
        // code
        break;
    default:
        // code when nothing matches
}
```

The weekday example:

```cpp
int day = 4;

switch (day) {
    case 1:
        cout << "Monday";
        break;
    case 2:
        cout << "Tuesday";
        break;
    case 3:
        cout << "Wednesday";
        break;
    case 4:
        cout << "Thursday";
        break;
    case 5:
        cout << "Friday";
        break;
    default:
        cout << "Weekend";
}
```

`day` is 4, so the `case 4` block prints `Thursday`.

`break` exits the switch. Without it, execution falls through into the next
case. Fall-through is occasionally useful, but accidental fall-through is a
common bug. `default` is optional; it runs when no case matches.

A switch works with integral types (`int`, `char`, `enum`). It does not
compare strings or ranges directly. At `-O0` with only a few cases, the
compiler emits a chain of compares rather than a jump table.

---

## Part B — Build and Run

Use `book/examples/ch50/switch.cpp`:

```cpp
int day = 4;
switch (day) {
    case 1: cout << "Monday" << endl; break;
    case 2: cout << "Tuesday" << endl; break;
    case 3: cout << "Wednesday" << endl; break;
    case 4: cout << "Thursday" << endl; break;
    case 5: cout << "Friday" << endl; break;
    default: cout << "Weekend" << endl;
}
```

Build and run:

```sh
cd book/examples/ch50
clang++ -g -O0 -o switch switch.cpp
./switch
```

Output:

```
Thursday
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch50
lldb ./switch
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
(int) day = 4
```

Key instructions:

```
0x1000004f8  mov   w8, #0x4        ; day = 4
0x100000508  subs  w8, w8, #0x1    ; case 1?
0x10000050c  b.eq  0x100000554     ; Monday
0x100000518  subs  w8, w8, #0x2    ; case 2?
0x10000051c  b.eq  0x100000578     ; Tuesday
0x100000538  subs  w8, w8, #0x4    ; case 4?
0x10000053c  b.eq  0x1000005c0     ; Thursday
0x100000550  b     0x100000608     ; default
```

Each case is a subtraction and `b.eq`. The comparisons are sequential, not a
table lookup, in this unoptimized build.

### Change at runtime

```
(lldb) expression day = 1
(lldb) continue
```

Output:

```
Monday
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
2. Directory `~/book`, name `ch50`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch50/switch`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `switch`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `Thursday`.
2. Follow the reference to `main`.

### Step 6: Patch the switch value

The initial `day` value is loaded at `0x1000004f8`. Changing 4 to 6 matches
no case, so the default block runs.

1. Press `G` → `0x1000004f8`.
2. Right-click `mov w8, #0x4`.
3. **Patch Instruction** → `mov w8, #0x6`.
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch50/switch-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch50
chmod +x switch-patched
codesign --remove-signature switch-patched
codesign -s - switch-patched
xattr -d com.apple.quarantine switch-patched 2>/dev/null
./switch-patched
```

Output:

```
Weekend
```

Verify the patched instruction:

```sh
otool -tV switch-patched | grep 1000004f8
```

```
00000001000004f8	mov	w8, #0x6
```

---

## Key takeaways

- `switch` chooses one block using equality tests.
- `break` prevents fall-through into the next case.
- `default` handles all unmatched values.
- A small unoptimized switch is a subtraction/branch chain.

---

## Exercises

1. Patch `day` to 5. What prints?
2. Remove every `break` from the source and run with `day = 1`.
3. Add `case 6` for Saturday and patch `day` to 6.
4. Why is a switch unsuitable for `score >= 90` style ranges?

---

**Next:** [Chapter 51 — C++ While Loop: While Loop](chapter-51-cpp-while-loop-while.md)
