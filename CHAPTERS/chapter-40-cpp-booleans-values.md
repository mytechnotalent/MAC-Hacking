# Chapter 40 — C++ Booleans: Boolean Values

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_booleans.asp> (Boolean Values)
>
> **Learning objectives**
> - Use `true` and `false`.
> - See booleans stored as `1` and `0`.
> - Patch a boolean in Ghidra and re-sign.

---

## Part A — The Lesson

A `bool` has two values:

```cpp
bool isFun = true;
bool isTasty = false;
```

Internally `true` is `1`, `false` is `0`.

Printing a bool shows `1` or `0` unless you use `boolalpha`:

```cpp
cout << boolalpha << isFun;   // true
```

---

## Part B — Build and Run

Use `book/examples/ch40/bool_values.cpp`:

```cpp
bool isFun = true;
bool isTasty = false;
cout << "isFun: " << isFun << endl;
cout << "isTasty: " << isTasty << endl;
```

Build and run:

```sh
cd book/examples/ch40
clang++ -g -O0 -o bool_values bool_values.cpp
./bool_values
```

Output:

```
isFun: 1
isTasty: 0
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch40
lldb ./bool_values
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) frame variable isFun isTasty
```

```
(bool) isFun = true
(bool) isTasty = false
```

### Disassemble

```
(lldb) disassemble --name main
```

```
0x100000500  mov   w8, #0x1
0x100000504  sturb w8, [x29, #-0x5]   ; isFun
0x100000508  sturb wzr, [x29, #-0x6]  ; isTasty
```

### Change at runtime

```
(lldb) expression isFun = false
(lldb) expression isTasty = true
(lldb) continue
```

Output:

```
isFun: 0
isTasty: 1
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
2. Directory `~/book`, name `ch40`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch40/bool_values`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `bool_values`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `isFun: `.
2. Follow the reference to `main`.

### Step 6: Patch `true` to `false`

1. Press `G` → `0x100000500`.
2. Right-click `mov w8, #0x1`.
3. **Patch Instruction** → `mov w8, #0x0`.
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch40/bool_values-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch40
chmod +x bool_values-patched
codesign --remove-signature bool_values-patched
codesign -s - bool_values-patched
xattr -d com.apple.quarantine bool_values-patched 2>/dev/null
./bool_values-patched
```

Output:

```
isFun: 0
isTasty: 0
```

---

## Key takeaways

- `true` is `1`, `false` is `0`.
- A `bool` is one byte.
- `boolalpha` changes printing, not storage.
- Patching the `mov` immediate flips the value.

---

## Exercises

1. Patch `isFun` to `false`.
2. Patch `isTasty` to `true` (use `mov w8,#1` + `sturb w8`).
3. Add `boolalpha` and rebuild.
4. Why is `sizeof(bool)` 1?

---

**Next:** [Chapter 41 — C++ Booleans: Boolean Expressions](chapter-41-cpp-booleans-expressions.md)
