# Chapter 37 — C++ Strings: C-Style Strings

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_strings_cstyle.asp>
>
> **Learning objectives**
> - Understand C-style strings (`const char*`).
> - Compare them with `std::string`.
> - See a pointer to a string literal in assembly.
> - Patch a C-style string in Ghidra and re-sign.

---

## Part A — The Lesson

A C-style string is an array of characters ending in `\0`, often accessed
through a pointer:

```cpp
const char* greeting = "Hello";
cout << greeting;
```

- `const char*` points to the first character.
- The string ends at the first `\0`.
- There is no stored length; functions like `strlen` scan until `\0`.

`std::string` is safer and easier, but C-style strings still appear in APIs.

```cpp
const char* cstr = "C-style";
cout << cstr << endl;
```

---

## Part B — Build and Run

Use `book/examples/ch29/strings.cpp`:

```cpp
const char* cstr = "C-style";
cout << cstr << endl;
```

Build and run:

```sh
cd book/examples/ch29
clang++ -g -O0 -o strings strings.cpp
./strings
```

Output includes:

```
C-style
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
adrp x8, 2 ; 0x100002000
add  x8, x8, #0x6ef   ; "C-style"
stur x8, [x29, #...]
```

`cstr` is just a pointer to `0x1000026ef`.

### Patch the literal

```
(lldb) memory write 0x1000026ef 0x43 0x53 0x74 0x72 0x69 0x6e 0x67
(lldb) continue
```

Output:

```
CString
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
2. Directory `~/book`, name `ch37`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch29/strings`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `strings`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `"C-style"`

1. **Window → Defined Strings** → filter `C-style`.
2. Double-click at `0x1000026ef`.

### Step 6: Patch `"C-style"` to `"CString"`

1. Press `G` → `0x1000026ef`.
2. Select 7 bytes.
3. Right-click → **Patch Data…**.
4. Write:

   ```
   43 53 74 72 69 6e 67
   ```

5. Click **OK**.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch29/strings-cstyle-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch29
chmod +x strings-cstyle-patched
codesign --remove-signature strings-cstyle-patched
codesign -s - strings-cstyle-patched
xattr -d com.apple.quarantine strings-cstyle-patched 2>/dev/null
./strings-cstyle-patched
```

Output includes:

```
CString
```

---

## Key takeaways

- A C-style string is a pointer to a null-terminated byte array.
- `const char*` does not store a length.
- `std::string` manages length and memory for you.
- Patching the literal changes what the pointer points to.

---

## Exercises

1. Patch `"C-style"` to `"CString"`.
2. Add `const char* x = "ABC";` and find the literal.
3. Use `strlen` on a C-style string and find the call.
4. Why is a C-style string just a pointer?

---

**Next:** [Chapter 38 — C++ Strings: Convert Strings](chapter-38-cpp-strings-convert-strings.md)
