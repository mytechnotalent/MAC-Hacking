# Chapter 20 — C++ Data Types: The auto Keyword

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_data_types_auto.asp>
>
> **Learning objectives**
> - Let the compiler deduce types with `auto`.
> - Understand what `auto` deduces for integers and string literals.
> - Patch an `auto` integer in Ghidra and re-sign.

---

## Part A — The Lesson

`auto` tells the compiler to deduce the type from the initializer:

```cpp
auto x = 42;          // int
auto y = 3.14;        // double
auto name = "Cora";   // const char*
auto text = string("Cora"); // std::string
```

Important: a string literal is `const char*`, not `std::string`:

```cpp
auto a = "Cora";          // const char*
auto b = string("Cora");  // std::string
```

`auto` is resolved at compile time. It does not exist at runtime.

---

## Part B — Build and Run

Use `book/examples/ch14/types.cpp`:

```cpp
auto autoNum = 42;
auto autoText = "Cora";
...
cout << "auto int: " << autoNum << endl;
cout << "auto text: " << autoText << endl;
```

Build and run:

```sh
cd book/examples/ch14
clang++ -g -O0 -o types types.cpp
./types
```

Output:

```
auto int: 42
auto text: Cora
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

### Step 3: Inspect deduced types

```
(lldb) frame variable autoNum autoText
```

```
(int) autoNum = 42
(const char *) autoText = 0x00000001000016ba "Cora"
```

`autoNum` is an `int`; `autoText` is a pointer.

### Step 4: Change the int

```
(lldb) expression autoNum = 99
(lldb) continue
```

Output:

```
auto int: 99
```

### Step 5: Disassemble

```
(lldb) disassemble --name main
```

```
0x100000544  mov  w8, #0x2a        ; 42
0x100000548  stur w8, [x29, #-0x4c]
0x10000054c  adrp x8, 1 ; 0x100001000
0x100000550  add  x8, x8, #0x6ba   ; "Cora"
0x100000554  stur x8, [x29, #-0x58]
```

`autoNum` is stored as an `int`. `autoText` is a pointer to the literal.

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
2. Directory `~/book`, name `ch20`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch14/types`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `types`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `auto`

1. **Window → Defined Strings** → filter `auto int`.
2. Follow the reference to `main`.

### Step 6: Patch `autoNum`

1. Press `G` → `0x100000544`.
2. Right-click `mov w8, #0x2a`.
3. **Patch Instruction** → `mov w8, #0x63` (99).
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch14/types-auto-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch14
chmod +x types-auto-patched
codesign --remove-signature types-auto-patched
codesign -s - types-auto-patched
xattr -d com.apple.quarantine types-auto-patched 2>/dev/null
./types-auto-patched
```

Output:

```
auto int: 99
auto text: Cora
```

---

## Key takeaways

- `auto` is compile-time type deduction.
- `auto x = 42` becomes `int`.
- A string literal with `auto` becomes `const char*`.
- The resulting machine code is the same as writing the type explicitly.

---

## Exercises

1. Change `auto autoNum = 42;` to `auto autoNum = 42.0;`. What type is it now?
2. Use `auto` for a `bool` and inspect it in lldb.
3. Patch `autoNum` to `100`.
4. Explain why `autoText` is not a `std::string`.

---

**Next:** [Chapter 21 — C++ Data Types: Real-Life Example](chapter-21-cpp-data-types-real-life.md)
