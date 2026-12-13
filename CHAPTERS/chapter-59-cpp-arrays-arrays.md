# Chapter 59 — C++ Arrays: Arrays

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_arrays.asp>
>
> **Learning objectives**
> - Declare an array, initialize it, and access elements by index.
> - See an array as one contiguous block of memory.
> - Watch the compiler copy an initializer list from `__TEXT`.
> - Patch an array element in Ghidra and re-sign.

---

## Part A — The Lesson

An array stores several values of the same type under one name:

```cpp
int scores[5] = {10, 20, 30, 40, 50};
```

`scores` holds five `int` values. Indexing starts at `0`, so the valid
indices are `0` through `4`:

```cpp
cout << scores[0];   // 10
cout << scores[2];   // 30
```

You can change an element the same way you change a variable:

```cpp
scores[0] = 99;      // now the first element is 99
```

An array has no bounds checking in C++. `scores[5]` compiles, but it reads
past the end of the array into whatever happens to be next on the stack.

On Apple Silicon each `int` is 4 bytes, so `scores` occupies 20 contiguous
bytes. `scores[0]` is at the base address, `scores[1]` is 4 bytes later, and
so on. The compiler turns `scores[i]` into a base address plus `i * 4`.

The initializer list is not built from five separate instructions at `-O0`.
The compiler places the five constants in a read-only pool inside
`__TEXT,__const` and copies them to the stack in one vector load plus one
scalar load. That pool is data you can patch.

---

## Part B — Build and Run

Use `book/examples/ch59/arrays.cpp`:

```cpp
int scores[5] = {10, 20, 30, 40, 50};
cout << "scores[0]: " << scores[0] << endl;
cout << "scores[1]: " << scores[1] << endl;
cout << "scores[2]: " << scores[2] << endl;
cout << "scores[3]: " << scores[3] << endl;
cout << "scores[4]: " << scores[4] << endl;
```

Build and run:

```sh
cd book/examples/ch59
clang++ -g -O0 -o arrays arrays.cpp
./arrays
```

Output:

```
scores[0]: 10
scores[1]: 20
scores[2]: 30
scores[3]: 40
scores[4]: 50
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch59
lldb ./arrays
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) next
(lldb) frame variable
(lldb) disassemble --name main
```

`frame variable` prints the whole array:

```
(int[5]) scores = ([0] = 10, [1] = 20, [2] = 30, [3] = 40, [4] = 50)
```

The initializer copy:

```
0x100000558 <+32>:  adrp   x8, 1
0x10000055c <+36>:  add    x8, x8, #0x1dc
0x100000560 <+40>:  ldr    q0, [x8]
0x100000564 <+44>:  str    q0, [sp, #0x20]
0x100000568 <+48>:  ldr    w8, [x8, #0x10]
0x10000056c <+52>:  str    w8, [sp, #0x30]
```

`q0` is a 128-bit NEON register. It carries `scores[0]` through
`scores[3]`; the fifth element is loaded separately with `ldr w8`.
The source pool is at `0x1000011dc`.

### Read the array in memory

```
(lldb) memory read --format d --size 4 --count 5 &scores[0]
0x16fdfe2c0: 10
0x16fdfe2c4: 20
0x16fdfe2c8: 30
0x16fdfe2cc: 40
0x16fdfe2d0: 50
```

The addresses change from run to run because the stack is randomized.
The spacing stays 4 bytes, which is the size of one `int`.

### Change an element at runtime

```
(lldb) expression scores[0] = 77
(lldb) continue
```

Output:

```
scores[0]: 77
scores[1]: 20
scores[2]: 30
scores[3]: 40
scores[4]: 50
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
2. Directory `~/book`, name `ch59`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch59/arrays`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `arrays`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

`nm` gives the same address Ghidra will show:

```sh
nm -n arrays | grep _main
```

```
0000000100000538 T _main
```

In Ghidra, **Window → Defined Strings** → filter `scores[0]: ` and follow
the reference to `main`. The initializer copy appears as an `adrp`/`add`
pair pointing at `0x1000011dc`.

### Step 6: Patch `scores[0]` from 10 to 99

1. Press `G` → `0x1000011dc`.
2. Select the first 4 bytes of the array constant (`0a 00 00 00`).
3. Right-click → **Patch Data…**.
4. Type `int`, Length `4`, Value `99`, **OK**.
5. Press Enter.

The four bytes become `63 00 00 00` (99 in little-endian). The file offset
is `0x11dc`, because `__TEXT` starts at virtual address `0x100000000` with
file offset `0`.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch59/arrays-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch59
chmod +x arrays-patched
codesign --remove-signature arrays-patched
codesign -s - arrays-patched
xattr -d com.apple.quarantine arrays-patched 2>/dev/null
./arrays-patched
```

Output:

```
scores[0]: 99
scores[1]: 20
scores[2]: 30
scores[3]: 40
scores[4]: 50
```

---

## Key takeaways

- An array is one contiguous block; `int` elements are 4 bytes apart.
- Indexing is pointer arithmetic: base + `index * 4`.
- An initializer list is copied from a read-only `__TEXT` pool.
- Patching the pool changes the array without touching instructions.
- Re-sign after changing any byte of the Mach-O file.

---

## Exercises

1. Patch `scores[4]` (at `0x1000011ec`) from 50 to 500.
2. Change the `ldr w8, [x8, #0x10]` offset to `#0x8`. Which element is
   copied into `scores[4]`?
3. At runtime, run `expression scores[5] = 7` and then `frame variable`.
   Where does the value land?
4. Why does the compiler use `q0` instead of four `mov` instructions?

---

**Next:** [Chapter 60 — C++ Arrays: Arrays and Loops](chapter-60-cpp-arrays-loops.md)
