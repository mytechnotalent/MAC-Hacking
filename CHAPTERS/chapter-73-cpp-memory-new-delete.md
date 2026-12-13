# Chapter 73 — C++ Memory Management: new and delete

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_memory_management_new.asp>
>
> **Learning objectives**
> - Allocate an array with `new[]` and release it with `delete[]`.
> - See `operator new[]` / `operator delete[]`.
> - Index a heap array through a pointer.
> - Patch one heap element in Ghidra and re-sign.

---

## Part A — The Lesson

`new` creates one object; `new[]` creates an array of objects:

```cpp
int *arr = new int[3];
arr[0] = 10;
arr[1] = 20;
arr[2] = 30;
```

The pointer `arr` holds the address of the first element. Indexing works
exactly as it does for a stack array: `arr[i]` is `*(arr + i)`, and each
`int` is 4 bytes apart.

Release an array with the array form of delete:

```cpp
delete[] arr;
```

Mixing the forms is undefined behavior:

```cpp
delete arr;      // wrong for new int[3]
delete[] p;      // wrong for new int
```

The compiler does not track this for you. At `-O0` the allocator calls are
visible:

```
mov   x0, #0xc
bl    operator new[](unsigned long)   ; 12 bytes
...
mov   w8, #0xa
str   w8, [x9]
mov   w8, #0x14
str   w8, [x9, #0x4]
mov   w8, #0x1e
str   w8, [x9, #0x8]
...
bl    operator delete[](void*)
```

`0xc` is 12 bytes for three `int` values. The element stores use offsets
`0`, `4`, and `8` from the base pointer in `x9`. The `delete[]` call is a
different symbol from scalar `delete`.

A heap array can outlive the function that created it. That is useful, but
it also means the pointer must be kept somewhere if the data is still
needed. When the last pointer is lost without `delete[]`, the block leaks.

---

## Part B — Build and Run

Use `book/examples/ch73/new_delete.cpp`:

```cpp
int *arr = new int[3];
arr[0] = 10;
arr[1] = 20;
arr[2] = 30;
int sum = arr[0] + arr[1] + arr[2];
cout << "sum: " << sum << endl;
delete[] arr;
```

Build and run:

```sh
cd book/examples/ch73
clang++ -g -O0 -o new_delete new_delete.cpp
./new_delete
```

Output:

```
sum: 60
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch73
lldb ./new_delete
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) next
(lldb) next
(lldb) next
(lldb) next
(lldb) next
(lldb) frame variable
(lldb) disassemble --name main
```

```
(int *) arr = 0x0000000100604a60
(int) sum = 60
```

The allocation, the element stores, and the release:

```
0x1000004f8 <+16>:  mov    x0, #0xc
0x1000004fc <+20>:  bl     0x100000fe8 ; operator new[](unsigned long)
0x100000500 <+24>:  str    x0, [sp, #0x10]
0x100000508 <+32>:  mov    w8, #0xa
0x10000050c <+36>:  str    w8, [x9]
0x100000514 <+44>:  mov    w8, #0x14
0x100000518 <+48>:  str    w8, [x9, #0x4]
0x100000520 <+56>:  mov    w8, #0x1e
0x100000524 <+60>:  str    w8, [x9, #0x8]
0x100000588 <+160>: bl     0x100001000 ; operator delete[](void*)
```

`0xa`, `0x14`, and `0x1e` are 10, 20, and 30. The offsets show the array
layout directly.

### Inspect the heap array

```
(lldb) memory read --format d --size 4 --count 3 arr
0x100604a60: 10
0x100604a64: 20
0x100604a68: 30
```

### Change an element at runtime

```
(lldb) expression arr[2] = 90
(lldb) continue
```

Output:

```
sum: 120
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
2. Directory `~/book`, name `ch73`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch73/new_delete`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `new_delete`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

```sh
nm -n new_delete | grep _main
```

```
00000001000004e8 T _main
```

In Ghidra, **Window → Defined Strings** → filter `sum: ` and follow the
reference to `main`. The decompiler shows `operator new[]`, three stores,
and `operator delete[]`.

### Step 6: Patch `arr[2]` from 30 to 90

1. Press `G` → `0x100000520`.
2. Right-click `mov w8, #0x1e`.
3. **Patch Instruction** → `mov w8, #0x5a`.
4. Press Enter.

The bytes change from `c8 03 80 52` to `48 0b 80 52`. The file offset is
`0x520`. The store offset `#0x8` is unchanged, so the third element becomes
90.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch73/new_delete-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch73
chmod +x new_delete-patched
codesign --remove-signature new_delete-patched
codesign -s - new_delete-patched
xattr -d com.apple.quarantine new_delete-patched 2>/dev/null
./new_delete-patched
```

Output:

```
sum: 120
```

---

## Key takeaways

- `new T[n]` allocates `n * sizeof(T)` bytes and returns element 0's address.
- Element access is base + `i * sizeof(T)`, exactly like a stack array.
- `delete[]` is a different runtime call from scalar `delete`.
- The allocator size (`0xc`) and the element offsets are visible constants.
- Patching one element changes every later read of that cell.

---

## Exercises

1. Patch `arr[0]` at `0x100000508` from 10 to 100. What sum prints?
2. Change `new int[3]` to `new int[4]`. Which instruction changes, and to
   what?
3. Why is `delete arr` wrong here even though it compiles?
4. Use `memory read` to confirm the three values are 4 bytes apart.

---

**Next:** [Chapter 74 — C++ Memory Management: Smart Pointers](chapter-74-cpp-memory-smart-pointers.md)
