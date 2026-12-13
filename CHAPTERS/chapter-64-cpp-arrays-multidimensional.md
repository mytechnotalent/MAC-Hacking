# Chapter 64 — C++ Arrays: Multidimensional Arrays

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_arrays_multi.asp>
>
> **Learning objectives**
> - Declare and index a two-dimensional array.
> - See row-major layout as one flat block of memory.
> - Compute an element's byte offset.
> - Patch one cell in Ghidra and re-sign.

---

## Part A — The Lesson

A two-dimensional array is written with two bracket pairs:

```cpp
int matrix[2][3] = {
    {1, 2, 3},
    {4, 5, 6}
};
```

Read the declaration as "2 rows of 3 `int` values". Access needs both
indices:

```cpp
cout << matrix[0][0];   // 1
cout << matrix[1][2];   // 6
```

Memory is still one contiguous block. C++ uses row-major order: the first
row is stored first, then the second row immediately after it.

```
offset:  0   4   8   12  16  20
value:   1   2   3   4   5   6
        [0][0] ...      [1][2]
```

The byte offset of `matrix[r][c]` is `(r * columns + c) * 4`. For
`matrix[1][2]` that is `(1 * 3 + 2) * 4 = 20`.

The compiler knows the row length, which is why the declaration needs the
second dimension. With `int matrix[][3]`, the compiler can still compute
`r * 3 + c`. With no column count it cannot.

Here the whole initializer is 24 bytes. Clang copies the first 16 bytes with
`ldr q0` and the last 8 bytes with `ldr x8`, then stores both to the stack.

---

## Part B — Build and Run

Use `book/examples/ch64/multidim.cpp`:

```cpp
int matrix[2][3] = {{1, 2, 3}, {4, 5, 6}};
cout << "matrix[0][0]: " << matrix[0][0] << endl;
cout << "matrix[0][2]: " << matrix[0][2] << endl;
cout << "matrix[1][0]: " << matrix[1][0] << endl;
cout << "matrix[1][2]: " << matrix[1][2] << endl;
```

Build and run:

```sh
cd book/examples/ch64
clang++ -g -O0 -o multidim multidim.cpp
./multidim
```

Output:

```
matrix[0][0]: 1
matrix[0][2]: 3
matrix[1][0]: 4
matrix[1][2]: 6
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch64
lldb ./multidim
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) next
(lldb) frame variable
(lldb) disassemble --name main
```

LLDB prints the nested shape:

```
(int[2][3]) matrix = {
  [0] = ([0] = 1, [1] = 2, [2] = 3)
  [1] = ([0] = 4, [1] = 5, [2] = 6)
}
```

The initializer copy:

```
0x100000558 <+32>:  adrp   x8, 1
0x10000055c <+36>:  add    x8, x8, #0x1bc
0x100000560 <+40>:  ldr    q0, [x8]
0x100000564 <+44>:  str    q0, [sp, #0x20]
0x100000568 <+48>:  ldr    x8, [x8, #0x10]
0x10000056c <+52>:  str    x8, [sp, #0x30]
```

The first load covers `{1,2,3,4}`; the second covers `{5,6}`. The pool is at
`0x1000011bc`.

### Inspect the flat block

```
(lldb) memory read --format d --size 4 --count 6 &matrix[0][0]
0x16fdfe2b0: 1
0x16fdfe2b4: 2
0x16fdfe2b8: 3
0x16fdfe2bc: 4
0x16fdfe2c0: 5
0x16fdfe2c4: 6
```

There is no row boundary in memory, only the offsets the compiler computes.
`matrix[1][2]` is the sixth value, at base + 20.

### Change a cell at runtime

```
(lldb) expression matrix[1][2] = 60
(lldb) continue
```

Output:

```
matrix[0][0]: 1
matrix[0][2]: 3
matrix[1][0]: 4
matrix[1][2]: 60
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
2. Directory `~/book`, name `ch64`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch64/multidim`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `multidim`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

```sh
nm -n multidim | grep _main
```

```
0000000100000538 T _main
```

In Ghidra, **Window → Defined Strings** → filter `matrix[1][2]: ` and
follow the reference to `main`. The initializer pool is at `0x1000011bc`.

### Step 6: Patch `matrix[1][2]` from 6 to 60

1. Press `G` → `0x1000011d0`.
2. `0x1000011bc + 20 = 0x1000011d0` is the sixth `int`.
3. Select those 4 bytes (`06 00 00 00`).
4. Right-click → **Patch Data…**.
5. Type `int`, Length `4`, Value `60`, **OK**.
6. Press Enter.

The bytes become `3c 00 00 00`. The file offset is `0x11d0`.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch64/multidim-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch64
chmod +x multidim-patched
codesign --remove-signature multidim-patched
codesign -s - multidim-patched
xattr -d com.apple.quarantine multidim-patched 2>/dev/null
./multidim-patched
```

Output:

```
matrix[0][0]: 1
matrix[0][2]: 3
matrix[1][0]: 4
matrix[1][2]: 60
```

---

## Key takeaways

- A 2D array is a flat block with a row-major index formula.
- `matrix[r][c]` is at `(r * columns + c) * element_size`.
- The column count is part of the type and must be known at compile time.
- Bounds are still unchecked; a bad index reaches neighbouring memory.
- One cell can be patched in the constant pool without touching code.

---

## Exercises

1. Patch `matrix[0][1]` at `0x1000011c0` from 2 to 20.
2. Compute the offset of `matrix[1][1]` and verify it with `memory read`.
3. Change the row stride in a `[3][3]` array. How does the formula change?
4. Why does the second load use `ldr x8` instead of `ldr q0`?

---

**Next:** [Chapter 65 — C++ Structures](chapter-65-cpp-structures.md)
