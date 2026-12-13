# Chapter 29 — C++ Strings: Strings Intro

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_strings.asp> (Strings Intro)
>
> **Learning objectives**
> - Create and print `std::string` values.
> - Understand string literals vs. string objects.
> - Find and patch a string literal in lldb and Ghidra.
> - Re-sign the patched binary.

---

## Part A — The Lesson

A `std::string` stores text:

```cpp
#include <string>
using namespace std;

string greeting = "Hello";
cout << greeting;
```

`std::string` is a class. It manages memory for you and can grow:

```cpp
string name = "Cora";
name += " the Great";
```

A **string literal** (`"Hello"`) is an array of characters ending in `\0`.
`std::string` copies the literal into its own storage.

---

## Part B — Build and Run

Use `book/examples/ch29/strings.cpp`:

```cpp
string greeting = "Hello";
string name = "Cora";
string message = greeting + " " + name + "!";
cout << message << endl;
```

Build and run:

```sh
cd book/examples/ch29
clang++ -g -O0 -o strings strings.cpp
./strings
```

Output starts with:

```
Hello Cora!
```

---

## Part C — LLDB Hacking

### Step 1: Start lldb

```sh
cd book/examples/ch29
lldb ./strings
```

### Step 2: Break at `main`

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
```

### Step 3: Find the literal

```
(lldb) disassemble --name main
```

```
0x100000500  adrp x1, 2 ; 0x100002000
0x100000504  add  x1, x1, #0x6ac   ; "Hello"
0x100000508  bl   string constructor
```

`"Hello"` is at `0x1000026ac`.

### Step 4: Read and patch it

```
(lldb) memory read --format s --count 8 0x1000026ac
(lldb) memory write 0x1000026ac 0x48 0x6f 0x77 0x64 0x79
```

That writes `Howdy` (5 bytes).

```
(lldb) continue
```

Output:

```
Howdy Cora!
```

### Step 5: Quit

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
2. Directory `~/book`, name `ch29`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch29/strings`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `strings`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `"Hello"`

1. **Window → Defined Strings** → filter `Hello`.
2. Double-click `"Hello"` at `0x1000026ac`.
3. Follow references to `main`.

### Step 6: Patch the literal

1. Press `G` → `0x1000026ac`.
2. Select the 5 bytes `Hello`.
3. Right-click → **Patch Data…**.
4. Write:

   ```
   48 6f 77 64 79
   ```

5. Click **OK**.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch29/strings-intro-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch29
chmod +x strings-intro-patched
codesign --remove-signature strings-intro-patched
codesign -s - strings-intro-patched
xattr -d com.apple.quarantine strings-intro-patched 2>/dev/null
./strings-intro-patched
```

Output:

```
Howdy Cora!
```

---

## Key takeaways

- `std::string` is a class; string literals are byte arrays.
- The literal lives in `__cstring`.
- Patching the literal before the string copy changes the text.
- Always re-sign patched binaries.

---

## Exercises

1. Patch `"Hello"` to `"World"`.
2. Patch it to `"Hi"` and explain the leftover bytes.
3. Find the string constructor call in Ghidra.
4. Why is the literal separate from the `std::string` object?

---

**Next:** [Chapter 30 — C++ Strings: Concatenation](chapter-30-cpp-strings-concatenation.md)
