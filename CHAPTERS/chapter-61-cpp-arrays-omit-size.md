# Chapter 61 — C++ Arrays: Omit Array Size

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_arrays_omit.asp>
>
> **Learning objectives**
> - Let the compiler count the initializer list.
> - Confirm the count with `sizeof`.
> - See a four-element array copied by one 128-bit load.
> - Patch an element in Ghidra and re-sign.

---

## Part A — The Lesson

You do not have to write the size when you provide an initializer list:

```cpp
int values[] = {5, 10, 15, 20};
```

The compiler counts the values and makes the array exactly four elements
long. This is equivalent to:

```cpp
int values[4] = {5, 10, 15, 20};
```

The size is fixed at compile time. It is not stored in the array and it is
not checked at run time. `sizeof(values)` gives the total bytes:

```cpp
cout << sizeof(values);              // 16
cout << sizeof(values[0]);           // 4
cout << sizeof(values) / sizeof(values[0]);  // 4
```

Because four `int` values fill exactly 16 bytes, the compiler can copy the
whole array with one 128-bit NEON load (`ldr q0`) and one 128-bit store
(`str q0`). There is no scalar tail to handle. On the stack the elements
sit at offsets `0`, `4`, `8`, and `12` from the base.

Omitting the size is only allowed when an initializer is present. A
declaration such as `int values[];` is an error, because the compiler has
nothing to count.

---

## Part B — Build and Run

Use `book/examples/ch61/omit_size.cpp`:

```cpp
int values[] = {5, 10, 15, 20};
cout << "First: " << values[0] << endl;
cout << "Last: " << values[3] << endl;
```

Build and run:

```sh
cd book/examples/ch61
clang++ -g -O0 -o omit_size omit_size.cpp
./omit_size
```

Output:

```
First: 5
Last: 20
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch61
lldb ./omit_size
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) next
(lldb) frame variable
(lldb) disassemble --name main
```

`frame variable` shows that the compiler chose a length of 4:

```
(int[4]) values = ([0] = 5, [1] = 10, [2] = 15, [3] = 20)
```

The copy is a single vector load and store:

```
0x100000558 <+32>:  adrp   x8, 1
0x10000055c <+36>:  add    x8, x8, #0x180
0x100000560 <+40>:  ldr    q0, [x8]
0x100000564 <+44>:  str    q0, [sp, #0x20]
0x100000580 <+72>:  ldr    w1, [sp, #0x20]
0x1000005a8 <+112>: ldr    w1, [sp, #0x2c]
```

`sp + 0x20` is `values[0]`; `sp + 0x2c` is `values[3]` (12 bytes later).
The source pool is at `0x100001180`.

### Inspect the elements

```
(lldb) memory read --format d --size 4 --count 4 &values[0]
0x16fdfe2c0: 5
0x16fdfe2c4: 10
0x16fdfe2c8: 15
0x16fdfe2cc: 20
```

### Change an element at runtime

```
(lldb) expression values[0] = 50
(lldb) continue
```

Output:

```
First: 50
Last: 20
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
2. Directory `~/book`, name `ch61`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch61/omit_size`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `omit_size`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

```sh
nm -n omit_size | grep _main
```

```
0000000100000538 T _main
```

In Ghidra, **Window → Defined Strings** → filter `First: ` and follow the
reference to `main`. The initializer pool is at `0x100001180`.

### Step 6: Patch `values[0]` from 5 to 50

1. Press `G` → `0x100001180`.
2. Select the first 4 bytes (`05 00 00 00`).
3. Right-click → **Patch Data…**.
4. Type `int`, Length `4`, Value `50`, **OK**.
5. Press Enter.

The bytes become `32 00 00 00`. The file offset is `0x1180`.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch61/omit_size-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch61
chmod +x omit_size-patched
codesign --remove-signature omit_size-patched
codesign -s - omit_size-patched
xattr -d com.apple.quarantine omit_size-patched 2>/dev/null
./omit_size-patched
```

Output:

```
First: 50
Last: 20
```

---

## Key takeaways

- `int a[] = {...}` asks the compiler to count the initializer.
- The length is compile-time information; it is not stored in the array.
- `sizeof` is computed by the compiler, not at run time.
- Four `int` values fit one 128-bit load/store pair.
- The initializer bytes live in `__TEXT` and can be patched.

---

## Exercises

1. Add a fifth value to the initializer. How does the copy sequence change?
2. Patch `values[3]` at `0x10000118c` from 20 to 200.
3. Explain why `int values[];` does not compile.
4. What does `lldb` print for `p sizeof(values)` at the breakpoint?

---

**Next:** [Chapter 62 — C++ Arrays: Get Array Size](chapter-62-cpp-arrays-size.md)
