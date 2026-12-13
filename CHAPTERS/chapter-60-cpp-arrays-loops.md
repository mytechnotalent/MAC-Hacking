# Chapter 60 — C++ Arrays: Arrays and Loops

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_arrays_loop.asp>
>
> **Learning objectives**
> - Walk an array with a `for` loop.
> - See the loop condition as `subs` + `b.ge`.
> - See indexed addressing `[x8, x9, lsl #2]`.
> - Patch an array element in Ghidra and re-sign.

---

## Part A — The Lesson

Instead of writing one line per element, loop over the indices:

```cpp
int nums[5] = {3, 6, 9, 12, 15};

for (int i = 0; i < 5; i++) {
    cout << nums[i] << " ";
}
```

The loop variable `i` starts at `0`, runs while `i < 5`, and increments by
one. On each pass the CPU computes the address of `nums[i]` and loads 4
bytes from it.

A second loop can accumulate a result:

```cpp
int sum = 0;
for (int i = 0; i < 5; i++) {
    sum += nums[i];
}
cout << "Sum: " << sum << endl;
```

`sum` starts at zero. Each pass adds one element, so the final value is
`3 + 6 + 9 + 12 + 15 = 45`.

The compiler does not unroll this at `-O0`. The loop test is a subtract
followed by a conditional branch. The element load uses the scaled
register offset form: `[base, index, lsl #2]`, where the shift by 2
multiplies the index by 4, the size of an `int`.

---

## Part B — Build and Run

Use `book/examples/ch60/arrays_loops.cpp`:

```cpp
int nums[5] = {3, 6, 9, 12, 15};
int sum = 0;
for (int i = 0; i < 5; i++) {
    cout << nums[i] << " ";
    sum += nums[i];
}
cout << endl;
cout << "Sum: " << sum << endl;
```

Build and run:

```sh
cd book/examples/ch60
clang++ -g -O0 -o arrays_loops arrays_loops.cpp
./arrays_loops
```

Output:

```
3 6 9 12 15 
Sum: 45
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch60
lldb ./arrays_loops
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

At this point the array and the accumulator exist, and the loop is about to
start:

```
(int[5]) nums = ([0] = 3, [1] = 6, [2] = 9, [3] = 12, [4] = 15)
(int) sum = 0
(int) i = 0
```

The loop:

```
0x100000558 <+32>:  adrp   x8, 1
0x10000055c <+36>:  add    x8, x8, #0x1d8
0x100000560 <+40>:  ldr    q0, [x8]
0x100000564 <+44>:  stur   q0, [x29, #-0x20]
0x100000568 <+48>:  ldr    w8, [x8, #0x10]
0x10000056c <+52>:  stur   w8, [x29, #-0x10]
0x100000580 <+72>:  subs   w8, w8, #0x5
0x100000584 <+76>:  b.ge   0x1000005e0
0x100000598 <+96>:  ldr    w1, [x8, x9, lsl #2]
0x1000005c4 <+140>: add    w8, w8, w9
```

`subs w8, w8, #0x5` sets the flags for `i < 5`; `b.ge` leaves the loop when
the result is non-negative. `lsl #2` is the ×4 element scaling. The `add`
accumulates one element into `sum`.

### Read and change an element

```
(lldb) memory read --format d --size 4 --count 5 &nums[0]
```

```
0x16fdfe2b0: 3
0x16fdfe2b4: 6
0x16fdfe2b8: 9
0x16fdfe2bc: 12
0x16fdfe2c0: 15
```

Change the first element, then let the program finish:

```
(lldb) expression nums[0] = 30
(lldb) continue
```

Output:

```
30 6 9 12 15 
Sum: 72
```

The loop used the new value, so the sum grew by 27.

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
2. Directory `~/book`, name `ch60`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch60/arrays_loops`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `arrays_loops`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

```sh
nm -n arrays_loops | grep _main
```

```
0000000100000538 T _main
```

In Ghidra, **Window → Defined Strings** → filter `Sum: ` and follow the
reference to `main`. The initializer pool is at `0x1000011d8`.

### Step 6: Patch `nums[0]` from 3 to 30

1. Press `G` → `0x1000011d8`.
2. Select the first 4 bytes (`03 00 00 00`).
3. Right-click → **Patch Data…**.
4. Type `int`, Length `4`, Value `30`, **OK**.
5. Press Enter.

The bytes become `1e 00 00 00`. The file offset is `0x11d8`.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch60/arrays_loops-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch60
chmod +x arrays_loops-patched
codesign --remove-signature arrays_loops-patched
codesign -s - arrays_loops-patched
xattr -d com.apple.quarantine arrays_loops-patched 2>/dev/null
./arrays_loops-patched
```

Output:

```
30 6 9 12 15 
Sum: 72
```

---

## Key takeaways

- A `for` loop is a counter, a comparison, and a branch.
- `subs` + `b.ge` implements `i < 5`.
- `[x8, x9, lsl #2]` is array indexing with a 4-byte scale.
- `sum += nums[i]` becomes a load and an `add`.
- Changing one element changes every later use of it.

---

## Exercises

1. Patch `subs w8, w8, #0x5` at `0x100000580` to `#0x3`. How many elements
   does the loop visit, and what is the sum?
2. Patch `nums[4]` at `0x1000011e8` from 15 to 60. Predict the sum first.
3. At runtime, set `i = 3` before the loop starts. What prints?
4. Why is the scale `lsl #2` rather than `lsl #3`?

---

**Next:** [Chapter 61 — C++ Arrays: Omit Array Size](chapter-61-cpp-arrays-omit-size.md)
