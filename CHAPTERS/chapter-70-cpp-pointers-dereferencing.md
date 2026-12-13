# Chapter 70 — C++ Pointers: Dereferencing

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_pointers_dereference.asp>
>
> **Learning objectives**
> - Write through a pointer with `*ptr = value`.
> - Treat `*ptr` as an lvalue for the pointed-to object.
> - Change memory with LLDB's `memory write`.
> - Patch the stored immediate in Ghidra and re-sign.

---

## Part A — The Lesson

Dereferencing is not only for reading. `*ptr` names the object at the
pointer's address, so it can appear on the left of an assignment:

```cpp
int x = 10;
int *ptr = &x;
*ptr = 25;
cout << x;      // 25
```

`*ptr = 25` means "store 25 at the address held in `ptr`". The variable `x`
is not mentioned in that statement, but it changes, because `ptr` holds
`&x`.

This is how functions modify caller-owned data, how buffers are filled, and
how linked structures are updated. The pointer is the connection between
the code and the storage.

At `-O0` the sequence is three instructions:

```
ldur  x9, [x29, #-0x10]   ; x9 = ptr
mov   w8, #0x19           ; 25
str   w8, [x9]            ; *ptr = 25
```

The load reads the address, the move prepares the value, and the store
writes through the address. There is no bounds check and no type check at
run time. If `ptr` is wrong, the store corrupts whatever is there.

Reading `*ptr` uses the same address load followed by `ldr` instead of
`str`. The width of the access comes from the pointer's type: `int*` uses
`w` registers and 4-byte accesses.

---

## Part B — Build and Run

Use `book/examples/ch70/dereferencing.cpp`:

```cpp
int x = 10;
int *ptr = &x;
*ptr = 25;
cout << "x: " << x << endl;
cout << "*ptr: " << *ptr << endl;
```

Build and run:

```sh
cd book/examples/ch70
clang++ -g -O0 -o dereferencing dereferencing.cpp
./dereferencing
```

Output:

```
x: 25
*ptr: 25
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch70
lldb ./dereferencing
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) next
(lldb) next
(lldb) next
(lldb) frame variable
(lldb) disassemble --name main
```

```
(int) x = 25
(int *) ptr = 0x000000016fdfe2b8
```

The store through the pointer:

```
0x100000500 <+24>:  sub    x8, x29, #0x8
0x100000504 <+28>:  mov    w9, #0xa
0x100000508 <+32>:  stur   w9, [x29, #-0x8]
0x10000050c <+36>:  stur   x8, [x29, #-0x10]
0x100000510 <+40>:  ldur   x9, [x29, #-0x10]
0x100000514 <+44>:  mov    w8, #0x19
0x100000518 <+48>:  str    w8, [x9]
```

`0x19` is 25. The destination register is `x9`, which holds the address.

### Read and write the pointee

```
(lldb) memory read --format d --size 4 --count 1 ptr
0x16fdfe2b8: 25
(lldb) memory write --format d --size 4 ptr 75
(lldb) memory read --format d --size 4 --count 1 ptr
0x16fdfe2b8: 75
(lldb) continue
```

Output:

```
x: 75
*ptr: 75
```

`memory write` bypasses C++ entirely: it asks the debugger to store 75 at
the address in `ptr`. The program cannot tell the difference.

Quit:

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
2. Directory `~/book`, name `ch70`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch70/dereferencing`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `dereferencing`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

```sh
nm -n dereferencing | grep _main
```

```
00000001000004e8 T _main
```

In Ghidra, **Window → Defined Strings** → filter `*ptr: ` and follow the
reference to `main`. The decompiler shows a store through a pointer.

### Step 6: Patch 25 to 75

1. Press `G` → `0x100000514`.
2. Right-click `mov w8, #0x19`.
3. **Patch Instruction** → `mov w8, #0x4b`.
4. Press Enter.

The bytes change from `28 03 80 52` to `68 09 80 52`. The file offset is
`0x514`. The dereference itself is unchanged.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch70/dereferencing-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch70
chmod +x dereferencing-patched
codesign --remove-signature dereferencing-patched
codesign -s - dereferencing-patched
xattr -d com.apple.quarantine dereferencing-patched 2>/dev/null
./dereferencing-patched
```

Output:

```
x: 75
*ptr: 75
```

---

## Key takeaways

- `*ptr` is an lvalue: it can be read or written.
- A write through a pointer is `ldr` the address, then `str` through it.
- `memory write` in LLDB edits the same bytes the program uses.
- The pointer type sets the access width, not the pointee's actual size.
- Bounds and type safety exist only in the source language.

---

## Exercises

1. Patch the store to `0x63` (99). What do both lines print?
2. Replace `*ptr = 25` with `*(ptr + 1) = 25`. What gets overwritten?
3. Use `memory write` to set the pointee to `0` before the print.
4. Why is the destination `x9` rather than `x8`?

---

**Next:** [Chapter 71 — C++ Pointers: Modify Pointers](chapter-71-cpp-pointers-modify.md)
