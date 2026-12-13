# Chapter 32 — C++ Strings: String Length

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_strings_length.asp>
>
> **Learning objectives**
> - Get a string’s length with `.length()` or `.size()`.
> - See length as a function call.
> - Change a string’s length by patching its literal.
> - Re-sign and verify.

---

## Part A — The Lesson

Use `.length()` or `.size()`:

```cpp
string message = "Hello Cora!";
cout << message.length();   // 11
cout << message.size();     // 11
```

Both return the number of characters, not counting the null terminator.

You can use the length to access the last character:

```cpp
cout << message[message.length() - 1];
```

---

## Part B — Build and Run

Use `book/examples/ch29/strings.cpp`:

```cpp
cout << "Length: " << message.length() << endl;
```

Build and run:

```sh
cd book/examples/ch29
clang++ -g -O0 -o strings strings.cpp
./strings
```

Output:

```
Length: 11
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
0x1000005c0  bl  std::string::length()
0x1000005c4  mov x1, x0
0x1000005cc  bl  operator<<(ostream&, unsigned long)
```

The length is computed at runtime from the string object.

### Patch `"Hello"` to `"Hi"`

Set a breakpoint before the first string constructor:

```
(lldb) breakpoint set --address 0x100000508
(lldb) run
(lldb) memory write 0x1000026ac 0x48 0x69 0x00 0x6c 0x6f
(lldb) continue
```

We wrote `H i \0 l o`; the C string ends at `\0`, so `"Hello"` becomes `"Hi"`.

Output:

```
Hi Cora!
Length: 8
First: H
Last: !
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
2. Directory `~/book`, name `ch32`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch29/strings`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `strings`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `"Hello"`

1. **Window → Defined Strings** → filter `Hello`.
2. Double-click the string at `0x1000026ac`.

### Step 6: Patch `"Hello"` to `"Hi"`

1. Press `G` → `0x1000026ac`.
2. Select 5 bytes.
3. Right-click → **Patch Data…**.
4. Write:

   ```
   48 69 00 6c 6f
   ```

5. Click **OK**.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch29/strings-length-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch29
chmod +x strings-length-patched
codesign --remove-signature strings-length-patched
codesign -s - strings-length-patched
xattr -d com.apple.quarantine strings-length-patched 2>/dev/null
./strings-length-patched
```

Output:

```
Hi Cora!
Length: 8
First: H
Last: !
```

---

## Key takeaways

- `.length()` returns the number of characters.
- The length is computed from the string’s stored size.
- Patching the literal to a shorter string changes the length.
- A null terminator ends a C string.

---

## Exercises

1. Patch `"Hello"` to `"Hi"` and explain the length change.
2. Patch it to a longer string and see the length increase.
3. Find the `length()` call in Ghidra.
4. Why is the length not `12` for `"Hello Cora!"`?

---

**Next:** [Chapter 33 — C++ Strings: Access Strings](chapter-33-cpp-strings-access.md)
