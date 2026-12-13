# Chapter 31 — C++ Strings: Numbers and Strings

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_strings_numbers.asp>
>
> **Learning objectives**
> - Convert strings to numbers with `stoi`/`stod`.
> - Convert numbers to strings with `to_string`.
> - See conversion calls in assembly.
> - Patch a number string and a number constant in Ghidra.
> - Re-sign and verify.

---

## Part A — The Lesson

A number and a string are different types. You cannot add them directly:

```cpp
string x = "10";
int y = 20;
// string z = x + y;   // error
```

Convert explicitly:

```cpp
string text = "42";
int n = stoi(text);      // string -> int
double d = stod("3.14"); // string -> double

string s = to_string(99); // int -> string
```

`stoi` and `to_string` are library functions, not machine instructions.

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
0x10000079c  mov w0, #0x63      ; 99
0x1000007a0  bl  std::to_string
```

`"42"` is at `0x1000026df`.

### Patch the string before `stoi`

Set a breakpoint at `0x1000006f8` (before the `stoi` call), then:

```
(lldb) memory write 0x1000026df 0x39 0x39
(lldb) continue
```

Output:

```
Number + 1: 100
```

### Patch the `to_string` constant

At `0x10000079c`, `mov w0, #0x63` loads 99. Change it at runtime:

```
(lldb) breakpoint set --address 0x10000079c
(lldb) run
(lldb) register write w0 42
(lldb) next
```

The printed converted string becomes `42`.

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
2. Directory `~/book`, name `ch31`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch29/strings`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `strings`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Patch `"42"` to `"99"`

1. **Window → Defined Strings** → filter `42`.
2. Double-click the string at `0x1000026df`.
3. Press `G` → `0x1000026df`.
4. Select 2 bytes, right-click → **Patch Data…**.
5. Write `39 39` (`99`).
6. Click **OK**.

### Step 6: Also patch `to_string(99)` to `42`

1. Press `G` → `0x10000079c`.
2. Right-click `mov w0, #0x63`.
3. **Patch Instruction** → `mov w0, #0x2a` (42).
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch29/strings-numbers-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch29
chmod +x strings-numbers-patched
codesign --remove-signature strings-numbers-patched
codesign -s - strings-numbers-patched
xattr -d com.apple.quarantine strings-numbers-patched 2>/dev/null
./strings-numbers-patched
```

Output includes:

```
Number + 1: 100
42
```

---

## Key takeaways

- `stoi` converts a string to an int.
- `to_string` converts an int to a string.
- The number string is a literal in `__cstring`.
- The number constant is a `mov` immediate.
- Patch either side to change the conversion result.

---

## Exercises

1. Patch `"42"` to `"10"` and verify `Number + 1`.
2. Patch `to_string(99)` to `to_string(7)`.
3. Use `stod` and `to_string` for a double.
4. Why can’t you add a `string` and an `int` directly?

---

**Next:** [Chapter 32 — C++ Strings: String Length](chapter-32-cpp-strings-string-length.md)
