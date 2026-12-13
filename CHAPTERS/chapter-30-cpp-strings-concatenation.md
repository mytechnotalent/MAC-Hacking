# Chapter 30 — C++ Strings: Concatenation

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_strings_concat.asp>
>
> **Learning objectives**
> - Join strings with `+` and `+=`.
> - See concatenation as function calls.
> - Patch one of the joined literals in Ghidra.
> - Re-sign and verify.

---

## Part A — The Lesson

Concatenate strings with `+`:

```cpp
string first = "Hello";
string second = "Cora";
string message = first + " " + second + "!";
```

Or with `+=`:

```cpp
string message = "Hello";
message += " Cora";
message += "!";
```

`+` creates a new string; `+=` appends in place.

---

## Part B — Build and Run

Use `book/examples/ch29/strings.cpp`:

```sh
cd book/examples/ch29
clang++ -g -O0 -o strings strings.cpp
./strings
```

Output:

```
Hello Cora!
Length: 11
...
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
0x100000514  add x1, x1, #0x6b2   ; "Cora"
0x100000530  bl  operator+        ; greeting + " "
0x100000544  bl  operator+        ; + name
0x10000055c  bl  operator+        ; + "!"
```

The compiler turns `+` into calls to `operator+`.

### Patch `"Cora"` at runtime

```
(lldb) memory write 0x1000026b2 0x41 0x6e 0x6e 0x61
(lldb) continue
```

Output:

```
Anna Cora!   (if patched after copy, not visible)
```

To see the change, patch **before** the constructor runs. Set a breakpoint at
`0x100000508` (before `"Hello"` is copied) and write `0x1000026b2` there.

```
(lldb) breakpoint set --address 0x100000508
(lldb) run
(lldb) memory write 0x1000026b2 0x41 0x6e 0x6e 0x61
(lldb) continue
```

Output:

```
Hello Anna!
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
2. Directory `~/book`, name `ch30`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch29/strings`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `strings`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `"Cora"`

1. **Window → Defined Strings** → filter `Cora`.
2. Double-click `"Cora"` at `0x1000026b2`.

### Step 6: Patch `"Cora"` to `"Anna"`

1. Press `G` → `0x1000026b2`.
2. Select 4 bytes `Cora`.
3. Right-click → **Patch Data…**.
4. Write:

   ```
   41 6e 6e 61
   ```

5. Click **OK**.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch29/strings-concat-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch29
chmod +x strings-concat-patched
codesign --remove-signature strings-concat-patched
codesign -s - strings-concat-patched
xattr -d com.apple.quarantine strings-concat-patched 2>/dev/null
./strings-concat-patched
```

Output:

```
Hello Anna!
```

---

## Key takeaways

- `+` compiles to `operator+` calls.
- `+=` appends in place.
- Concatenation operates on string literals and string objects.
- Patch a literal before it is copied to change the result.

---

## Exercises

1. Patch `"Hello"` instead of `"Cora"`.
2. Change the `" "` literal to `"_"`.
3. Change `"!"` to `"?"`.
4. Explain why patching after the constructor may not change the output.

---

**Next:** [Chapter 31 — C++ Strings: Numbers and Strings](chapter-31-cpp-strings-numbers-and-strings.md)
