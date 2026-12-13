# Chapter 19 — C++ Data Types: Strings

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_data_types_string.asp>
>
> **Learning objectives**
> - Use `std::string` for text.
> - Understand that `string` is a class, not a primitive.
> - See how a string literal is stored and patched.
> - Patch a string in Ghidra and re-sign.

---

## Part A — The Lesson

A `std::string` holds text:

```cpp
#include <string>
using namespace std;

string greeting = "Hello";
```

Unlike `char`, a string can hold many characters and grow/shrink.

```cpp
string name = "Cora";
cout << name;          // Cora
cout << name.length(); // 4
```

A string literal (`"Hello"`) is an array of characters with a null terminator.
`std::string` copies it into its own storage.

---

## Part B — Build and Run

Use `book/examples/ch14/types.cpp`:

```cpp
string myText = "Hello";
...
cout << "string: " << myText << " (size " << sizeof(string) << ")" << endl;
```

Build and run:

```sh
cd book/examples/ch14
clang++ -g -O0 -o types types.cpp
./types
```

Output includes:

```
string: Hello (size 24)
```

The literal `"Hello"` lives in `__TEXT,__cstring`. The `std::string` object on
the stack copies it.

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

### Step 3: Inspect the string

```
(lldb) frame variable myText
```

```
(std::string) myText = "Hello"
```

### Step 4: Find the literal

```
(lldb) disassemble --name main
```

```
0x100000538  adrp x1, 1 ; 0x100001000
0x10000053c  add  x1, x1, #0x6b4    ; "Hello"
0x100000540  bl   string constructor
```

The literal is at `0x1000016b4`.

### Step 5: Patch the literal in memory

```
(lldb) memory write 0x1000016b4 0x48 0x6f 0x77 0x64 0x79
(lldb) memory read --format s --count 8 0x1000016b4
```

```
0x1000016b4: "Howdy"
```

### Step 6: Continue

```
(lldb) continue
```

Output:

```
string: Howdy (size 24)
```

### Step 7: Quit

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
2. Directory `~/book`, name `ch19`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch14/types`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `types`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find the literal

1. **Window → Defined Strings** → filter `Hello`.
2. Double-click `"Hello"` at `0x1000016b4`.
3. Follow references to `main`.

### Step 6: Patch `"Hello"` to `"Howdy"`

1. Press `G` → `0x1000016b4`.
2. Select the 5 bytes of `Hello`.
3. Right-click → **Patch Data…**.
4. Write the ASCII bytes:

   ```
   48 6f 77 64 79
   ```

   (`H` `o` `w` `d` `y`.)
5. Click **OK**.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch14/types-string-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch14
chmod +x types-string-patched
codesign --remove-signature types-string-patched
codesign -s - types-string-patched
xattr -d com.apple.quarantine types-string-patched 2>/dev/null
./types-string-patched
```

Output:

```
string: Howdy (size 24)
```

---

## Key takeaways

- `std::string` is a class, 24 bytes on macOS arm64.
- String literals are stored in `__cstring`.
- The string object copies the literal.
- Patching the literal before the copy changes the string.
- Keep the null terminator valid.

---

## Exercises

1. Patch `"Hello"` to `"World"` (same length).
2. Patch it to `"Hi"` and explain the leftover bytes.
3. Find the string constructor call in Ghidra.
4. Why is the literal stored separately from the `std::string` object?

---

**Next:** [Chapter 20 — C++ Data Types: The auto Keyword](chapter-20-cpp-data-types-auto.md)
