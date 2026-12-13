# Chapter 71 — C++ Pointers: Modify Pointers

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_pointers_modify.asp>
>
> **Learning objectives**
> - Reassign a pointer to a different object.
> - See that only the address slot changes, not the data.
> - Follow the same pointer variable through two targets.
> - Patch the second target in Ghidra and re-sign.

---

## Part A — The Lesson

A pointer is a variable, so you can change which address it holds:

```cpp
int x = 5;
int y = 9;
int *ptr = &x;

cout << *ptr;   // 5

ptr = &y;       // now ptr points at y
cout << *ptr;   // 9
```

`ptr = &y` does not copy `y`. It overwrites the 8-byte address in `ptr`
with the address of `y`. The old target (`x`) is untouched and still holds
5; it is simply no longer reachable through this pointer.

This is the basis of walking a list, switching a current buffer, or
returning a pointer from a search. A pointer variable can be reseated any
number of times, but each assignment must store a valid address before the
next dereference.

At `-O0` both objects live in the frame and both addresses are computed
from `x29`:

```
mov   w9, #0x5
stur  w9, [x29, #-0x8]    ; x = 5
mov   w9, #0x9
stur  w9, [x29, #-0xc]    ; y = 9
stur  x8, [x29, #-0x18]   ; ptr = &x
...
stur  x8, [x29, #-0x18]   ; ptr = &y
```

Only the last store differs between the two assignments. The dereference
code is reused because it always reads whatever address is in the slot.

Do not confuse modifying the pointer with modifying the pointee:

```cpp
ptr = &y;    // change the pointer
*ptr = 50;   // change the object it points at
```

---

## Part B — Build and Run

Use `book/examples/ch71/pointers_modify.cpp`:

```cpp
int x = 5;
int y = 9;
int *ptr = &x;
cout << "*ptr: " << *ptr << endl;
ptr = &y;
cout << "*ptr: " << *ptr << endl;
```

Build and run:

```sh
cd book/examples/ch71
clang++ -g -O0 -o pointers_modify pointers_modify.cpp
./pointers_modify
```

Output:

```
*ptr: 5
*ptr: 9
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch71
lldb ./pointers_modify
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
(int) x = 5
(int) y = 9
(int *) ptr = 0x000000016fdfe2a8
```

The two address computations and the two pointer stores:

```
0x100000500 <+24>:  sub    x8, x29, #0x8
0x100000504 <+28>:  mov    w9, #0x5
0x100000508 <+32>:  stur   w9, [x29, #-0x8]
0x10000050c <+36>:  sub    x9, x29, #0xc
0x100000510 <+40>:  str    x9, [sp]
0x100000514 <+44>:  mov    w9, #0x9
0x100000518 <+48>:  stur   w9, [x29, #-0xc]
0x10000051c <+52>:  stur   x8, [x29, #-0x18]
0x100000564 <+124>: stur   x8, [x29, #-0x18]
```

`x29 - 8` is `x`; `x29 - 0xc` is `y`. The last `stur` replaces the pointer
value with `&y`. Every later `ldr` through the pointer sees `y`.

### Watch the pointer move

```
(lldb) expression ptr
(int *) $0 = 0x000000016fdfe2b8
(lldb) next
(lldb) expression ptr
(int *) $0 = 0x000000016fdfe2b4
(lldb) expression *ptr
(int) $1 = 9
```

The pointer value decreases by 4 because `y` sits just below `x` in this
frame.

### Change the second target at runtime

```
(lldb) expression y = 90
(lldb) continue
```

Output:

```
*ptr: 5
*ptr: 90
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
2. Directory `~/book`, name `ch71`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch71/pointers_modify`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `pointers_modify`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

```sh
nm -n pointers_modify | grep _main
```

```
00000001000004e8 T _main
```

In Ghidra, **Window → Defined Strings** → filter `*ptr: ` and follow the
reference to `main`. Two stores into the same stack slot are visible.

### Step 6: Patch `y` from 9 to 90

1. Press `G` → `0x100000514`.
2. Right-click `mov w9, #0x9`.
3. **Patch Instruction** → `mov w9, #0x5a`.
4. Press Enter.

The bytes change from `29 01 80 52` to `49 0b 80 52`. The file offset is
`0x514`. The first print still shows 5; the second shows 90.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch71/pointers_modify-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch71
chmod +x pointers_modify-patched
codesign --remove-signature pointers_modify-patched
codesign -s - pointers_modify-patched
xattr -d com.apple.quarantine pointers_modify-patched 2>/dev/null
./pointers_modify-patched
```

Output:

```
*ptr: 5
*ptr: 90
```

---

## Key takeaways

- A pointer variable can be reseated to a new address.
- `ptr = &y` changes 8 bytes in the pointer slot, not the pointee.
- Old targets remain in memory but are no longer reachable through `ptr`.
- Dereference code is target-agnostic: it uses whatever address is loaded.
- Patching the second object changes only the second output line.

---

## Exercises

1. After `ptr = &y`, what does `*ptr` print if you patch `x` instead?
2. Add `*ptr = 50` after the reassignment. Which variable changes?
3. Set `ptr` back to `&x` at runtime with `expression ptr = &x`.
4. Why does the pointer value differ by 4 between the two targets here, and
   why does it go down rather than up?

---

**Next:** [Chapter 72 — C++ Memory Management: Memory Management](chapter-72-cpp-memory-management.md)
