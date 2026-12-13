# Chapter 66 — C++ Enums

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_enum.asp>
>
> **Learning objectives**
> - Define an `enum` with named integer constants.
> - Use an enum variable and compare it.
> - See that enums are stored as plain integers.
> - Patch the stored value in Ghidra and re-sign.

---

## Part A — The Lesson

An enumeration gives names to a fixed set of integer values:

```cpp
enum Level {
    LOW = 1,
    MEDIUM = 2,
    HIGH = 3
};
```

`Level` is now a type, and `LOW`, `MEDIUM`, and `HIGH` are its constants.
You can declare a variable and assign one of them:

```cpp
Level myLevel = MEDIUM;
cout << myLevel;          // 2
```

An enum variable is stored as an integer. Unless you say otherwise, the
underlying type is `int`, so the variable occupies 4 bytes. The names exist
only for the programmer; the compiled program contains the numbers.

Because the values are integers, comparisons work normally:

```cpp
if (myLevel == HIGH) {
    cout << "High priority" << endl;
}
```

The compiler lowers this to a compare and a branch. At `-O0` you see:

```
mov   w8, #0x2        ; MEDIUM
str   w8, [sp, #0x8]  ; myLevel
...
subs  w8, w8, #0x3    ; myLevel - HIGH
b.ne  normal
```

Enum values do not have to be consecutive, and you can assign explicit
values. `enum class` adds scoping (`Level::HIGH`) but still stores an
integer. In a binary, an enum is indistinguishable from an `int` unless
debug information or the comparison constant gives it away.

---

## Part B — Build and Run

Use `book/examples/ch66/enums.cpp`:

```cpp
enum Level {
    LOW = 1,
    MEDIUM = 2,
    HIGH = 3
};

int main() {
    Level myLevel = MEDIUM;
    cout << "Level: " << myLevel << endl;
    if (myLevel == HIGH) {
        cout << "High priority" << endl;
    } else {
        cout << "Normal priority" << endl;
    }
    return 0;
}
```

Build and run:

```sh
cd book/examples/ch66
clang++ -g -O0 -o enums enums.cpp
./enums
```

Output:

```
Level: 2
Normal priority
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch66
lldb ./enums
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) next
(lldb) frame variable
(lldb) disassemble --name main
(lldb) expression myLevel = HIGH
(lldb) continue
```

`frame variable` uses the enum name from debug info:

```
(Level) myLevel = MEDIUM
```

The store and the comparison:

```
0x1000004f8 <+16>:  mov    w8, #0x2
0x1000004fc <+20>:  str    w8, [sp, #0x8]
0x100000528 <+64>:  ldr    w8, [sp, #0x8]
0x10000052c <+68>:  subs   w8, w8, #0x3
0x100000530 <+72>:  b.ne   0x10000055c
```

Inside the machine there is no `MEDIUM`, only the immediate `2`. The
comparison subtracts `3` and branches when the result is not zero.

### Change the level at runtime

```
(lldb) expression myLevel = HIGH
(lldb) continue
```

Output:

```
Level: 3
High priority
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
2. Directory `~/book`, name `ch66`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch66/enums`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `enums`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

```sh
nm -n enums | grep _main
```

```
00000001000004e8 T _main
```

In Ghidra, **Window → Defined Strings** → filter `Level: ` and follow the
reference to `main`. The store of `2` and the `subs ... #0x3` comparison
are both visible.

### Step 6: Patch `MEDIUM` to `HIGH`

1. Press `G` → `0x1000004f8`.
2. Right-click `mov w8, #0x2`.
3. **Patch Instruction** → `mov w8, #0x3`.
4. Press Enter.

The bytes change from `48 00 80 52` to `68 00 80 52`. The file offset is
`0x4f8`. The comparison is untouched, so the new value takes the
`High priority` branch.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch66/enums-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch66
chmod +x enums-patched
codesign --remove-signature enums-patched
codesign -s - enums-patched
xattr -d com.apple.quarantine enums-patched 2>/dev/null
./enums-patched
```

Output:

```
Level: 3
High priority
```

---

## Key takeaways

- An enum is a named set of integers, not a new storage format.
- At `-O0` the value is a `mov` immediate and a 4-byte store.
- Enum comparisons become `subs` plus a conditional branch.
- Patching the stored value changes both the printed number and the branch.
- `enum class` changes name lookup, not the generated integer.

---

## Exercises

1. Patch the store to `0x1`. What are the two output lines?
2. Patch the comparison at `0x10000052c` from `#0x3` to `#0x2`. Which
   branch is taken with `myLevel = MEDIUM`?
3. Add `CRITICAL = 4` to the enum. What changes in `main`?
4. How would you tell an enum from a plain `int` in a stripped binary?

---

**Next:** [Chapter 67 — C++ References: Create References](chapter-67-cpp-references-create.md)
