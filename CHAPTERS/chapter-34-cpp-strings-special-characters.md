# Chapter 34 — C++ Strings: Special Characters

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_strings_special.asp>
>
> **Learning objectives**
> - Use escape sequences: `\n`, `\t`, `\\`, `\"`.
> - See escape sequences become real bytes.
> - Patch a newline byte in Ghidra.
> - Re-sign and verify.

---

## Part A — The Lesson

Some characters cannot be typed directly inside a string. Use an escape
sequence:

| Escape | Meaning | Byte |
|---|---|---|
| `\n` | newline | `0x0a` |
| `\t` | tab | `0x09` |
| `\\` | backslash | `0x5c` |
| `\"` | double quote | `0x22` |
| `\'` | single quote | `0x27` |
| `\0` | null terminator | `0x00` |

Example:

```cpp
string special = "Line1\nLine2";
cout << special;
```

Output:

```
Line1
Line2
```

The `\n` is stored as a real `0x0a` byte in the string.

---

## Part B — Build and Run

Use `book/examples/ch29/strings.cpp`:

```cpp
string special = "Line1\nLine2";
cout << special << endl;
```

Build and run:

```sh
cd book/examples/ch29
clang++ -g -O0 -o strings strings.cpp
./strings
```

Output includes:

```
Line1
Line2
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch29
lldb ./strings
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) disassemble --name main
```

The string is at `0x1000026d3`:

```
"Line1\nLine2"
```

The newline is at `0x1000026d3 + 5 = 0x1000026d8`.

### Inspect and patch the newline

```
(lldb) memory read --format x --count 12 0x1000026d3
(lldb) memory write 0x1000026d8 0x21
(lldb) continue
```

Output:

```
Line1!Line2
```

### Quit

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
2. Directory `~/book`, name `ch34`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch29/strings`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `strings`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `"Line1"`

1. **Window → Defined Strings** → filter `Line1`.
2. Double-click `"Line1\nLine2"` at `0x1000026d3`.
3. The string includes the `\n` byte.

### Step 6: Patch the newline

1. Press `G` → `0x1000026d8` (the byte after `Line1`).
2. The byte is `0a`.
3. Right-click → **Patch Data…** → change it to `21` (`!`).
4. Click **OK**.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch29/strings-special-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch29
chmod +x strings-special-patched
codesign --remove-signature strings-special-patched
codesign -s - strings-special-patched
xattr -d com.apple.quarantine strings-special-patched 2>/dev/null
./strings-special-patched
```

Output:

```
Line1!Line2
```

---

## Key takeaways

- Escape sequences are stored as real bytes.
- `\n` is `0x0a`, `\t` is `0x09`, `\"` is `0x22`.
- Patching the byte changes the printed result.
- The compiler does not keep the escape text; it keeps the byte.

---

## Exercises

1. Patch `\n` to `\t` (`0x09`).
2. Add `"\\"` to a string and find the `0x5c` byte.
3. Patch a quote `0x22` to another character.
4. Why does `strings` not display the `\n` inside the string?

---

**Next:** [Chapter 35 — C++ Strings: User Input Strings](chapter-35-cpp-strings-user-input.md)
