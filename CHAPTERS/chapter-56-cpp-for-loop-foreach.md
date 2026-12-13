# Chapter 56 — C++ For Loop: The foreach Loop

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_for_loop_foreach.asp>
>
> **Learning objectives**
> - Use the range-based `for` loop (often called foreach).
> - Iterate over every element of an array without an index.
> - See the compiler compute begin and end pointers.
> - Patch the end pointer calculation in Ghidra and re-sign.

---

## Part A — The Lesson

The range-based `for` loop visits every element of a container:

```cpp
for (type name : container) {
    // use name
}
```

The W3Schools example:

```cpp
int myNumbers[5] = {10, 20, 30, 40, 50};

for (int i : myNumbers) {
    cout << i << " ";
}
```

Output:

```
10 20 30 40 50
```

Each pass copies the next element into the loop variable. To modify the
array, use a reference:

```cpp
for (int &i : myNumbers) {
    i *= 2;
}
```

The loop knows where to stop from the array itself, so there is no index and
no explicit bound. This is the preferred form when every element is needed.
It works with arrays and standard containers such as `std::vector`.

The name "foreach" comes from other languages; C++ calls it the range-based
`for` loop.

---

## Part B — Build and Run

Use `book/examples/ch56/foreach.cpp`:

```cpp
int numbers[5] = {10, 20, 30, 40, 50};
for (int n : numbers) {
    cout << n << " ";
}
cout << endl;
```

Build and run:

```sh
cd book/examples/ch56
clang++ -g -O0 -o foreach foreach.cpp
./foreach
```

Output:

```
10 20 30 40 50
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch56
lldb ./foreach
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) next
(lldb) frame variable
(lldb) disassemble --name main
```

`frame variable`:

```
(int[5]) numbers = ([0] = 10, [1] = 20, [2] = 30, [3] = 40, [4] = 50)
```

Key instructions:

```
0x100000560  ldr   q0, [x9]          ; copy first 4 ints
0x10000056c  ldr   w9, [x9, #0x10]   ; copy 5th int
0x100000584  add   x8, x8, #0x14     ; end = begin + 20 bytes
0x100000590  ldr   x8, [sp, #0x18]   ; current pointer
0x100000594  ldr   x9, [sp, #0x10]   ; end pointer
0x100000598  subs  x8, x8, x9        ; current - end
0x10000059c  b.eq  0x1000005e0       ; exit when equal
0x1000005d0  ldr   x8, [sp, #0x18]
0x1000005d4  add   x8, x8, #0x4      ; next int
0x1000005d8  str   x8, [sp, #0x18]
0x1000005dc  b     0x100000590       ; back edge
```

`0x14` is 20 bytes, the size of five `int` values. The loop compares the
current pointer with that end pointer.

### Change at runtime

```
(lldb) expression numbers[0] = 99
(lldb) continue
```

Output:

```
99 20 30 40 50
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
2. Directory `~/book`, name `ch56`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch56/foreach`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `foreach`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `' '`.
2. Follow the reference to `main`.

### Step 6: Patch the end pointer

At `0x100000584` the loop computes `begin + 0x14` (five elements). Changing
the offset to `0x8` makes the end pointer `begin + 8`, so only two elements
are visited.

1. Press `G` → `0x100000584`.
2. Right-click `add x8, x8, #0x14`.
3. **Patch Instruction** → `add x8, x8, #0x8`.
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch56/foreach-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch56
chmod +x foreach-patched
codesign --remove-signature foreach-patched
codesign -s - foreach-patched
xattr -d com.apple.quarantine foreach-patched 2>/dev/null
./foreach-patched
```

Output:

```
10 20
```

Verify the patched instruction:

```sh
otool -tV foreach-patched | grep 100000584
```

```
0000000100000584	add	x8, x8, #0x8
```

---

## Key takeaways

- Range-based `for` removes the index and the explicit bound.
- The compiler creates begin and end pointers.
- The end pointer is `begin + elementCount * sizeof(element)`.
- Shortening the end pointer truncates the iteration.

---

## Exercises

1. Patch the end offset to `0x4`. How many values print?
2. Patch the step at `0x1000005d4` from 4 to 8. What happens?
3. Change the array in the source to six elements and find the new offset.
4. Why does the loop compare pointers instead of an index?

---

**Next:** [Chapter 57 — C++ For Loop: Real-Life Examples](chapter-57-cpp-for-loop-real-life.md)
