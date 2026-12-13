# Chapter 38 — C++ Strings: Convert Strings

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_strings_convert.asp>
>
> **Learning objectives**
> - Convert strings to numbers with `stoi`/`stod`.
> - Convert numbers to strings with `to_string`.
> - See conversion calls and constants in assembly.
> - Patch both directions in Ghidra.
> - Re-sign and verify.

---

## Part A — The Lesson

Convert text to numbers:

```cpp
string text = "42";
int n = stoi(text);       // 42
double d = stod("3.14");  // 3.14
long l = stol("123456");  // 123456
```

Convert numbers to text:

```cpp
string a = to_string(99);     // "99"
string b = to_string(3.14);   // "3.140000"
```

These are library functions. They parse/format at runtime.

---

## Part B — Build and Run

Use `book/examples/ch29/strings.cpp`:

```cpp
string input = "42";
int number = stoi(input);
cout << "Number + 1: " << number + 1 << endl;

string converted = to_string(99);
cout << converted << endl;
```

Build and run:

```sh
cd book/examples/ch29
clang++ -g -O0 -o strings strings.cpp
./strings
```

Output includes:

```
Number + 1: 43
99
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

Look for:

```
0x100000704  bl  std::stoi
0x10000079c  mov w0, #0x63     ; 99
0x1000007a0  bl  std::to_string
```

`"42"` is at `0x1000026df`.

### Patch `"42"`

Set a breakpoint before `stoi` (`0x1000006f8`):

```
(lldb) breakpoint set --address 0x1000006f8
(lldb) run
(lldb) memory write 0x1000026df 0x39 0x39
(lldb) continue
```

Output:

```
Number + 1: 100
```

### Patch `to_string(99)`

At `0x10000079c`:

```
(lldb) breakpoint set --address 0x10000079c
(lldb) run
(lldb) register write w0 42
(lldb) next
```

The converted string becomes `42`.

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
2. Directory `~/book`, name `ch38`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch29/strings`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `strings`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Patch `"42"` to `"99"`

1. **Window → Defined Strings** → filter `42`.
2. Double-click at `0x1000026df`.
3. Press `G` → `0x1000026df`.
4. Right-click → **Patch Data…** → write `39 39`.
5. Click **OK**.

### Step 6: Patch `to_string(99)`

1. Press `G` → `0x10000079c`.
2. Right-click `mov w0, #0x63`.
3. **Patch Instruction** → `mov w0, #0x2a` (42).
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch29/strings-convert-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch29
chmod +x strings-convert-patched
codesign --remove-signature strings-convert-patched
codesign -s - strings-convert-patched
xattr -d com.apple.quarantine strings-convert-patched 2>/dev/null
./strings-convert-patched
```

Output includes:

```
Number + 1: 100
42
```

---

## Key takeaways

- `stoi`/`stod` parse text into numbers.
- `to_string` formats numbers as text.
- The input text is a literal; the number is a constant.
- Patching either changes the conversion result.
- Always re-sign patched binaries.

---

## Exercises

1. Patch `"42"` to `"7"` and verify `Number + 1`.
2. Patch `to_string(99)` to `to_string(123)`.
3. Use `stod` and `to_string` with a double.
4. Why is `stoi` a function call while `3 + 3` is folded?

---

**Next:** [Chapter 39 — C++ Math](chapter-39-cpp-math.md)
