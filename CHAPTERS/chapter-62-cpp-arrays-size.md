# Chapter 62 — C++ Arrays: Get Array Size

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_arrays_size.asp>
>
> **Learning objectives**
> - Compute an element count with `sizeof`.
> - Prove that `sizeof` is a compile-time operation.
> - Patch the folded count constant in Ghidra.
> - See why a wrong count is dangerous.

---

## Part A — The Lesson

C++ arrays do not carry a length field. The usual way to recover the element
count is to divide the total size by the size of one element:

```cpp
int data[] = {1, 2, 3, 4, 5, 6};
int count = sizeof(data) / sizeof(data[0]);
cout << count;   // 6
```

`sizeof(data)` is 24 bytes (six `int` values × 4 bytes).
`sizeof(data[0])` is 4 bytes. The division gives `6`.

Both `sizeof` operands are known at compile time, so the compiler performs
the division while building the program. At `-O0` the result still appears
as a single immediate move:

```
mov w8, #0x6
```

There is no division instruction here and no reference to the array. This
is an important reverse-engineering signal: a "computed" size may already
be a constant in the binary.

The count is only as good as the expression. If the array decays to a
pointer (for example when passed to a function), `sizeof` returns the
pointer size, usually 8, and the division becomes meaningless. Later
chapters use `std::array` and `std::vector`, which do store their size.

---

## Part B — Build and Run

Use `book/examples/ch62/array_size.cpp`:

```cpp
int data[] = {1, 2, 3, 4, 5, 6};
int count = sizeof(data) / sizeof(data[0]);
cout << "Count: " << count << endl;
```

Build and run:

```sh
cd book/examples/ch62
clang++ -g -O0 -o array_size array_size.cpp
./array_size
```

Output:

```
Count: 6
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch62
lldb ./array_size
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
(int[6]) data = ([0] = 1, [1] = 2, [2] = 3, [3] = 4, [4] = 5, [5] = 6)
(int) count = 6
```

The count is an immediate:

```
0x100000558 <+32>:  adrp   x8, 1
0x10000055c <+36>:  add    x8, x8, #0x15c
0x100000560 <+40>:  ldr    q0, [x8]
0x100000564 <+44>:  str    q0, [sp, #0x10]
0x100000568 <+48>:  ldr    x8, [x8, #0x10]
0x10000056c <+52>:  str    x8, [sp, #0x20]
0x100000570 <+56>:  mov    w8, #0x6
0x100000574 <+60>:  str    w8, [sp, #0x8]
```

Notice that lines 5 and 6 of the source produced `mov w8, #0x6` and a store.
No `sizeof`, multiply, or divide survives compilation.

### Inspect the array

```
(lldb) memory read --format d --size 4 --count 6 &data[0]
0x16fdfe2b0: 1
0x16fdfe2b4: 2
0x16fdfe2b8: 3
0x16fdfe2bc: 4
0x16fdfe2c0: 5
0x16fdfe2c4: 6
```

### Change the count at runtime

```
(lldb) expression count = 12
(lldb) continue
```

Output:

```
Count: 12
```

The program happily prints 12 even though the array still has six elements.
Nothing checks the value.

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
2. Directory `~/book`, name `ch62`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch62/array_size`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `array_size`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

```sh
nm -n array_size | grep _main
```

```
0000000100000538 T _main
```

In Ghidra, **Window → Defined Strings** → filter `Count: ` and follow the
reference to `main`. The `mov w8, #0x6` is the folded element count.

### Step 6: Patch the count from 6 to 12

1. Press `G` → `0x100000570`.
2. Right-click `mov w8, #0x6`.
3. **Patch Instruction** → `mov w8, #0xc`.
4. Press Enter.

The bytes change from `c8 00 80 52` to `88 01 80 52`. The file offset is
`0x570`.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch62/array_size-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch62
chmod +x array_size-patched
codesign --remove-signature array_size-patched
codesign -s - array_size-patched
xattr -d com.apple.quarantine array_size-patched 2>/dev/null
./array_size-patched
```

Output:

```
Count: 12
```

---

## Key takeaways

- `sizeof(array) / sizeof(array[0])` is the standard element count.
- Both operands are compile-time constants, so the result is an immediate.
- A count of 6 is not stored with the array; it is encoded in code.
- Patching the immediate changes what the program reports.
- A wrong count can make later loops read out of bounds.

---

## Exercises

1. Patch the count to `0x3`. What prints, and is the array still intact?
2. Change `sizeof(data[0])` to `sizeof(short)` in the source. What count
   do you expect, and why?
3. Find `mov w8, #0x6` in `otool -tV array_size`. What is the encoding?
4. Explain why a function receiving `int data[]` cannot use this trick.

---

**Next:** [Chapter 63 — C++ Arrays: Real-Life Example](chapter-63-cpp-arrays-real-life.md)
