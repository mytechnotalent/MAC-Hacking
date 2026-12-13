# Chapter 33 — C++ Strings: Access Strings

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_strings_access.asp>
>
> **Learning objectives**
> - Access characters by index.
> - Change characters by index.
> - See indexing as pointer arithmetic.
> - Patch a string’s first character in Ghidra.
> - Re-sign and verify.

---

## Part A — The Lesson

Access a character by index (0-based):

```cpp
string message = "Hello";
cout << message[0];   // H
cout << message[1];   // e
```

Change a character:

```cpp
message[0] = 'J';
cout << message;      // Jello
```

Indexing uses `operator[]`, which returns a reference to the character.

---

## Part B — Build and Run

Use `book/examples/ch29/strings.cpp`:

```cpp
cout << "First: " << message[0] << endl;
cout << "Last: " << message[message.length() - 1] << endl;
```

Build and run:

```sh
cd book/examples/ch29
clang++ -g -O0 -o strings strings.cpp
./strings
```

Output includes:

```
First: H
Last: !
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
0x100000610  bl  std::string::operator[](unsigned long)
0x10000061c  ldrsb w1, [x8]
```

The `operator[]` call returns a pointer; `ldrsb` loads one character.

### Patch `"Hello"` to `"World"`

Patch before the constructor:

```
(lldb) breakpoint set --address 0x100000508
(lldb) run
(lldb) memory write 0x1000026ac 0x57 0x6f 0x72 0x6c 0x64
(lldb) continue
```

Output:

```
World Cora!
First: W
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
2. Directory `~/book`, name `ch33`, **Finish**.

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

### Step 6: Patch `"Hello"` to `"World"`

1. Press `G` → `0x1000026ac`.
2. Select 5 bytes.
3. Right-click → **Patch Data…**.
4. Write:

   ```
   57 6f 72 6c 64
   ```

5. Click **OK**.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch29/strings-access-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch29
chmod +x strings-access-patched
codesign --remove-signature strings-access-patched
codesign -s - strings-access-patched
xattr -d com.apple.quarantine strings-access-patched 2>/dev/null
./strings-access-patched
```

Output:

```
World Cora!
First: W
Last: !
```

---

## Key takeaways

- Strings are indexable from 0.
- `operator[]` returns a reference to a character.
- Indexing is pointer arithmetic under the hood.
- Patching the literal changes the indexed characters.

---

## Exercises

1. Patch `"Hello"` to `"Jello"`.
2. Change `message[0]` in the source and compare.
3. Find `operator[]` in Ghidra.
4. What happens if you access an index past the end?

---

**Next:** [Chapter 34 — C++ Strings: Special Characters](chapter-34-cpp-strings-special-characters.md)
