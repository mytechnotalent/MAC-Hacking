# Chapter 69 — C++ Pointers: Create Pointers

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_pointers.asp>
>
> **Learning objectives**
> - Declare a pointer and store an address in it.
> - Read the pointed-to value with `*`.
> - See that a pointer is just an 8-byte address.
> - Patch the pointed-to value in Ghidra and re-sign.

---

## Part A — The Lesson

A pointer is a variable that stores an address. The type before `*` says
what kind of object lives at that address:

```cpp
int x = 10;
int *ptr = &x;
```

`&x` gets the address of `x`; `ptr` stores it. To read the value at the
address, dereference the pointer:

```cpp
cout << ptr;    // the address, e.g. 0x16fdfe2a8
cout << *ptr;   // 10
```

The `*` has two different jobs:

- In a declaration, `int *ptr` means "pointer to int".
- In an expression, `*ptr` means "the object at this address".

A pointer's own value is an address, and its size is 8 bytes on arm64.
The object it points at can be any size. This is why the type matters:
4 bytes are loaded for `*ptr` when `ptr` is `int*`, and 8 bytes when it is
`long*`.

At `-O0` the compiler keeps `ptr` in a stack slot and materializes the
address once:

```
sub   x8, x29, #0x8
mov   w9, #0xa
stur  w9, [x29, #-0x8]    ; x = 10
stur  x8, [x29, #-0x10]   ; ptr = &x
...
ldur  x8, [x29, #-0x10]   ; load ptr
ldr   w1, [x8]            ; load *ptr
```

There is no special pointer arithmetic here, just a load of the address and
then a load through it.

Uninitialized pointers are dangerous: they contain whatever was in the slot.
A pointer set to `nullptr` is safe to compare but must not be dereferenced.

---

## Part B — Build and Run

Use `book/examples/ch69/pointers_create.cpp`:

```cpp
int x = 10;
int *ptr = &x;
cout << "x: " << x << endl;
cout << "*ptr: " << *ptr << endl;
```

Build and run:

```sh
cd book/examples/ch69
clang++ -g -O0 -o pointers_create pointers_create.cpp
./pointers_create
```

Output:

```
x: 10
*ptr: 10
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch69
lldb ./pointers_create
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) next
(lldb) next
(lldb) frame variable
(lldb) disassemble --name main
```

```
(int) x = 10
(int *) ptr = 0x000000016fdfe2a8
```

`frame variable` prints the pointer as an address. To see the pointee:

```
(lldb) expression *ptr
(int) $0 = 10
(lldb) memory read --format d --size 4 --count 1 ptr
0x16fdfe2a8: 10
```

The pointer setup and the dereference:

```
0x100000500 <+24>:  sub    x8, x29, #0x8
0x100000504 <+28>:  mov    w9, #0xa
0x100000508 <+32>:  stur   w9, [x29, #-0x8]
0x10000050c <+36>:  stur   x8, [x29, #-0x10]
0x100000550 <+104>: ldur   x8, [x29, #-0x10]
0x100000554 <+108>: ldr    w1, [x8]
```

`0xa` is 10. The 8-byte store `stur x8` saves the address; `ldr w1, [x8]`
loads the 4-byte `int` at that address.

### Change the value at runtime

```
(lldb) expression *ptr = 50
(lldb) continue
```

Output:

```
x: 50
*ptr: 50
```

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
2. Directory `~/book`, name `ch69`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch69/pointers_create`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `pointers_create`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

```sh
nm -n pointers_create | grep _main
```

```
00000001000004e8 T _main
```

In Ghidra, **Window → Defined Strings** → filter `*ptr: ` and follow the
reference to `main`. The decompiler shows `x` and an `int *` local.

### Step 6: Patch `x` from 10 to 50

1. Press `G` → `0x100000504`.
2. Right-click `mov w9, #0xa`.
3. **Patch Instruction** → `mov w9, #0x32`.
4. Press Enter.

The bytes change from `49 01 80 52` to `49 06 80 52`. The file offset is
`0x504`. Because `ptr` points at `x`, both print statements change.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch69/pointers_create-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch69
chmod +x pointers_create-patched
codesign --remove-signature pointers_create-patched
codesign -s - pointers_create-patched
xattr -d com.apple.quarantine pointers_create-patched 2>/dev/null
./pointers_create-patched
```

Output:

```
x: 50
*ptr: 50
```

---

## Key takeaways

- A pointer stores an address; its size is 8 bytes on arm64.
- `&x` creates the address, `*ptr` reads through it.
- The pointer's type controls the width of the load (`ldr w1` vs `ldr x1`).
- A pointer change affects every alias of the same address.
- Patching the pointee is usually easier than patching the dereference.

---

## Exercises

1. Patch `x` to `0x63` (99). What do both lines print?
2. Change `int *ptr` to `long *ptr` in the source. Why does it not compile
   without a cast?
3. Set `ptr = nullptr` at runtime. What happens on `*ptr`?
4. How many bytes does `frame variable ptr` show for the pointer itself?

---

**Next:** [Chapter 70 — C++ Pointers: Dereferencing](chapter-70-cpp-pointers-dereferencing.md)
