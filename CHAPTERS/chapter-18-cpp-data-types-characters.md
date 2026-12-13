# Chapter 18 — C++ Data Types: Characters

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_data_types_char.asp>
>
> **Learning objectives**
> - Store single characters in `char`.
> - Understand ASCII codes.
> - See a `char` as a one-byte store.
> - Patch a character in Ghidra and re-sign.

---

## Part A — The Lesson

A `char` holds one character:

```cpp
char grade = 'A';
char letter = 'z';
```

Characters use single quotes. Strings use double quotes.

Each `char` is a small integer (its character code, usually ASCII):

| Character | Code (decimal) | Hex |
|---|---|---|
| `'A'` | 65 | `0x41` |
| `'B'` | 66 | `0x42` |
| `'D'` | 68 | `0x44` |
| `'Z'` | 90 | `0x5a` |
| `'a'` | 97 | `0x61` |
| `'0'` | 48 | `0x30` |

You can convert between `char` and `int`:

```cpp
char c = 'A';
int code = c;      // 65
char d = 66;       // 'B'
```

---

## Part B — Build and Run

Use `book/examples/ch14/types.cpp`:

```cpp
char myLetter = 'D';
...
cout << "char: " << myLetter << " (size " << sizeof(char) << ")" << endl;
```

Build and run:

```sh
cd book/examples/ch14
clang++ -g -O0 -o types types.cpp
./types
```

Output includes:

```
char: D (size 1)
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

### Step 3: Inspect the char

```
(lldb) frame variable myLetter
```

```
(char) myLetter = 'D'
```

### Step 4: Change it at runtime

```
(lldb) expression myLetter = 'Z'
(lldb) continue
```

Output:

```
char: Z (size 1)
```

### Step 5: Disassemble

```
(lldb) disassemble --name main
```

```
0x100000524  mov   w8, #0x44        ; 'D'
0x100000528  sturb w8, [x29, #-0x29]
```

A `char` is stored with `sturb` (store byte).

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
2. Directory `~/book`, name `ch18`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch14/types`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `types`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `char`

1. **Window → Defined Strings** → filter `char: `.
2. Follow the reference to `main`.

### Step 6: Patch `'D'` to `'Z'`

1. Press `G` → `0x100000524`.
2. Right-click `mov w8, #0x44`.
3. **Patch Instruction** → `mov w8, #0x5a`.
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch14/types-char-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch14
chmod +x types-char-patched
codesign --remove-signature types-char-patched
codesign -s - types-char-patched
xattr -d com.apple.quarantine types-char-patched 2>/dev/null
./types-char-patched
```

Output:

```
char: Z (size 1)
```

---

## Key takeaways

- `char` is one byte containing a character code.
- `'D'` is `0x44`, `'Z'` is `0x5a`.
- `sturb` stores a single byte.
- Patching the immediate changes the character.

---

## Exercises

1. Patch `'D'` to `'A'` (`0x41`).
2. Patch it to `'0'` (`0x30`) and observe the output.
3. Convert `'Z'` to its decimal code.
4. Why is a `char` stored with `sturb` rather than `stur`?

---

**Next:** [Chapter 19 — C++ Data Types: Strings](chapter-19-cpp-data-types-strings.md)
