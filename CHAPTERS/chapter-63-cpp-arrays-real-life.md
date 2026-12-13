# Chapter 63 — C++ Arrays: Real-Life Example

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_arrays_reallife.asp>
>
> **Learning objectives**
> - Use an array to hold a set of measurements.
> - Sum the elements and compute an average.
> - See integer division as `sdiv`.
> - Patch the divisor in Ghidra and re-sign.

---

## Part A — The Lesson

Arrays are a natural fit for a list of related values, such as the ages of
a group of people:

```cpp
int ages[5] = {12, 15, 18, 21, 30};
```

To compute the average, add the elements and divide by the count:

```cpp
int sum = 0;
for (int i = 0; i < 5; i++) {
    sum += ages[i];
}
cout << "Average age: " << sum / 5 << endl;
```

The sum is `12 + 15 + 18 + 21 + 30 = 96`, and `96 / 5` is `19` because
both operands are integers. C++ truncates toward zero; it does not round.

This is the same pattern used for sensor readings, test scores, prices, or
frames per second. The array supplies the values; a loop reduces them to
one number.

On ARM64, integer division is not a single-cycle operation. The compiler
emits a `mov` with the divisor and a signed divide:

```
mov  w9, #0x5
sdiv w1, w8, w9
```

The divisor is an immediate that is easy to find and patch. Changing it
changes the reported average without touching the array or the loop.

---

## Part B — Build and Run

Use `book/examples/ch63/real_life.cpp`:

```cpp
int ages[5] = {12, 15, 18, 21, 30};
int sum = 0;
for (int i = 0; i < 5; i++) {
    sum += ages[i];
}
cout << "Average age: " << sum / 5 << endl;
```

Build and run:

```sh
cd book/examples/ch63
clang++ -g -O0 -o real_life real_life.cpp
./real_life
```

Output:

```
Average age: 19
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch63
lldb ./real_life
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
(int[5]) ages = ([0] = 12, [1] = 15, [2] = 18, [3] = 21, [4] = 30)
(int) sum = 0
(int) i = 0
```

The reduction and the divide:

```
0x100000558 <+32>:  adrp   x8, 1
0x10000055c <+36>:  add    x8, x8, #0x1a4
0x100000560 <+40>:  ldr    q0, [x8]
0x100000564 <+44>:  str    q0, [sp, #0x10]
0x100000568 <+48>:  ldr    w8, [x8, #0x10]
0x10000056c <+52>:  str    w8, [sp, #0x20]
0x100000580 <+72>:  subs   w8, w8, #0x5
0x100000584 <+76>:  b.ge   0x1000005b8
0x10000059c <+96>:  add    w8, w8, w9
0x1000005d0 <+148>: mov    w9, #0x5
0x1000005d4 <+152>: sdiv   w1, w8, w9
```

`subs` + `b.ge` runs the loop five times. `add` accumulates. The final
`mov`/`sdiv` pair divides the sum by 5.

### Inspect the data

```
(lldb) memory read --format d --size 4 --count 5 &ages[0]
0x16fdfe2b0: 12
0x16fdfe2b4: 15
0x16fdfe2b8: 18
0x16fdfe2bc: 21
0x16fdfe2c0: 30
```

### Change a measurement at runtime

```
(lldb) expression ages[4] = 60
(lldb) continue
```

Output:

```
Average age: 25
```

The new sum is `12 + 15 + 18 + 21 + 60 = 126`, and `126 / 5 = 25`.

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
2. Directory `~/book`, name `ch63`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch63/real_life`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `real_life`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

```sh
nm -n real_life | grep _main
```

```
0000000100000538 T _main
```

In Ghidra, **Window → Defined Strings** → filter `Average age: ` and follow
the reference to `main`. The array pool is at `0x1000011a4`.

### Step 6: Patch the divisor from 5 to 2

1. Press `G` → `0x1000005d0`.
2. Right-click `mov w9, #0x5`.
3. **Patch Instruction** → `mov w9, #0x2`.
4. Press Enter.

The bytes change from `a9 00 80 52` (5) to `49 00 80 52` (2). Always let
Ghidra assemble the instruction rather than typing bytes by hand.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch63/real_life-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch63
chmod +x real_life-patched
codesign --remove-signature real_life-patched
codesign -s - real_life-patched
xattr -d com.apple.quarantine real_life-patched 2>/dev/null
./real_life-patched
```

Output:

```
Average age: 48
```

The sum is still 96, but it is now divided by 2.

---

## Key takeaways

- Arrays hold measurement sets; a loop reduces them to one value.
- Integer division truncates: `96 / 5` is `19`, not `19.2`.
- The divisor is a `mov` immediate feeding `sdiv`.
- Patching the divisor changes the average with one instruction.
- The loop bound and the divisor are separate constants; do not confuse them.

---

## Exercises

1. Patch the divisor to `0x4`. What average prints?
2. Patch `ages[0]` at `0x1000011a4` from 12 to 62. Predict the new average.
3. Change the loop bound at `0x100000580` from `#0x5` to `#0x4`. What sum
   is used, and why is the average not simply the first four ages divided
   by four?
4. Why does the compiler use `sdiv` instead of a shift for division by 5?

---

**Next:** [Chapter 64 — C++ Arrays: Multidimensional Arrays](chapter-64-cpp-arrays-multidimensional.md)
