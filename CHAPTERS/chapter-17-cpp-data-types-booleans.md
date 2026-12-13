# Chapter 17 — C++ Data Types: Booleans

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_data_types_bool.asp>
>
> **Learning objectives**
> - Use `bool` values `true` and `false`.
> - See how a `bool` is stored.
> - Print with `boolalpha`.
> - Patch a boolean in Ghidra and re-sign.

---

## Part A — The Lesson

A `bool` holds `true` or `false`:

```cpp
bool isCodingFun = true;
bool isFishTasty = false;
```

Internally:

- `true` is `1`
- `false` is `0`

By default, `cout` prints `1` and `0`. Use `boolalpha` for words:

```cpp
cout << boolalpha << isCodingFun << endl;   // true
cout << isFishTasty << endl;                // false
```

Booleans are the result of comparisons:

```cpp
bool isAdult = age >= 18;
```

---

## Part B — Build and Run

Use `book/examples/ch14/types.cpp`, which contains:

```cpp
bool myBoolean = true;
...
cout << "bool: " << myBoolean << " (size " << sizeof(bool) << ")" << endl;
```

Build and run:

```sh
cd book/examples/ch14
clang++ -g -O0 -o types types.cpp
./types
```

Output includes:

```
bool: 1 (size 1)
```

---

## Part C — LLDB Hacking

### Step 1: Start lldb

```sh
cd book/examples/ch14
lldb ./types
```

### Step 2: Break at `main`

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
```

### Step 3: Inspect the bool

```
(lldb) frame variable myBoolean
```

```
(bool) myBoolean = true
```

### Step 4: Change it at runtime

```
(lldb) expression myBoolean = false
(lldb) continue
```

Output:

```
bool: 0 (size 1)
```

### Step 5: Disassemble

```
(lldb) disassemble --name main
```

```
0x10000052c  mov   w8, #0x1
0x100000530  sturb w8, [x29, #-0x2a]
```

A `bool` is a single byte. `true` is `1`, `false` is `0`.

### Step 6: Quit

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
2. Directory `~/book`, name `ch17`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch14/types`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `types`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `bool`

1. **Window → Defined Strings** → filter `bool: `.
2. Follow the reference to `main`.

### Step 6: Patch `true` to `false`

1. Press `G` → `0x10000052c`.
2. Right-click `mov w8, #0x1`.
3. **Patch Instruction** → `mov w8, #0x0`.
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch14/types-bool-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch14
chmod +x types-bool-patched
codesign --remove-signature types-bool-patched
codesign -s - types-bool-patched
xattr -d com.apple.quarantine types-bool-patched 2>/dev/null
./types-bool-patched
```

Output:

```
bool: 0 (size 1)
```

---

## Key takeaways

- `bool` is one byte: `0` or `1`.
- Comparisons produce booleans.
- `boolalpha` changes printing, not storage.
- Patching `1` to `0` flips the boolean.

---

## Exercises

1. Add `cout << boolalpha;` and observe the output.
2. Patch `false` to `true` in a program that starts false.
3. Use lldb to set `myBoolean = true` after it was false.
4. Explain why `sizeof(bool)` is 1 on this platform.

---

**Next:** [Chapter 18 — C++ Data Types: Characters](chapter-18-cpp-data-types-characters.md)
