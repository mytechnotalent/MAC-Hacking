# Chapter 82 — C++ Function Parameters: Pass Structures

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_function_structures.asp>
>
> **Learning objectives**
> - Define a `struct` and pass it to a function.
> - Access members inside the callee.
> - See a small structure passed in a register and copied to the stack.
> - Patch the member arithmetic in Ghidra and re-sign.

---

## Part A — The Lesson

A structure groups related values:

```cpp
struct Point {
    int x;
    int y;
};

int manhattan(Point p) {
    return p.x + p.y;
}

Point p = {3, 4};
manhattan(p);
```

By default a structure is passed **by value**, just like an `int`: the
callee receives a copy. Writing `p.x` inside `manhattan` does not modify the
caller's `Point`.

A `Point` with two `int` members is 8 bytes. Apple Silicon can pass such a
small structure in a single integer register (`x0`). Larger structures are
passed indirectly through memory.

---

## Part B — Build and Run

Use `book/examples/ch82/pass_structures.cpp`:

```cpp
struct Point {
    int x;
    int y;
};

int manhattan(Point p) {
    return p.x + p.y;
}

int main() {
    Point p = {3, 4};
    cout << "manhattan(p): " << manhattan(p) << endl;
    return 0;
}
```

Build and run:

```sh
cd book/examples/ch82
clang++ -g -O0 -o pass_structures pass_structures.cpp
./pass_structures
```

Output:

```
manhattan(p): 7
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch82
lldb ./pass_structures
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) breakpoint set --name manhattan
(lldb) run
(lldb) disassemble --name main
```

`main` builds the struct from an 8-byte literal and passes it in `x0`:

```
0x10000056c  adrp x8, 1
0x100000570  add  x8, x8, #0x150
0x100000574  ldr  x8, [x8]          ; {3, 4} as one 8-byte load
0x100000578  stur x8, [x29, #-0x10]
...
0x100000594  ldur x8, [x29, #-0x10]
0x100000598  str  x8, [sp, #0x18]
0x10000059c  ldr  x0, [sp, #0x18]
0x1000005a0  bl   0x100000538      ; call manhattan
```

The callee spills the packed pair and reads both halves:

```
0x100000538  sub  sp, sp, #0x10
0x10000053c  str  x0, [sp, #0x8]   ; copy of Point
0x100000540  ldr  w8, [sp, #0x8]   ; x
0x100000544  ldr  w9, [sp, #0xc]   ; y
0x100000548  add  w0, w8, w9
0x100000550  ret
```

Continue to the function:

```
(lldb) continue
(lldb) frame variable
```

```
(Point) p = {
  x = 3
  y = 4
}
```

Change the copy's `y` member:

```
(lldb) expression p.y = 9
(lldb) breakpoint disable 2
(lldb) continue
```

Output:

```
manhattan(p): 12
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
2. Directory `~/book`, name `ch82`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch82/pass_structures`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `pass_structures`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `manhattan(p): `.
2. Follow the reference to `main`, then follow the call to `manhattan`.

### Step 6: Patch `add` to `mul`

1. Press `G` → `0x100000548`.
2. Right-click `add w0, w8, w9`.
3. **Patch Instruction** → `mul w0, w8, w9`.
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch82/pass_structures-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch82
chmod +x pass_structures-patched
codesign --remove-signature pass_structures-patched
codesign -s - pass_structures-patched
xattr -d com.apple.quarantine pass_structures-patched 2>/dev/null
./pass_structures-patched
```

Verified output:

```
manhattan(p): 12
```

### Command-line check of the same bytes

```sh
python3 - <<'EOF'
import struct
d = bytearray(open("pass_structures", "rb").read())
d[0x548:0x54c] = struct.pack("<I", 0x1B097D00)  # mul w0, w8, w9
open("pass_structures-patched", "wb").write(d)
EOF
```

---

## Key takeaways

- A structure passed by value is copied into the callee.
- A two-`int` structure fits in one 64-bit register.
- Member offsets `0` and `4` appear as `[sp, #0x8]` and `[sp, #0xc]`.
- Patching the member arithmetic changes the computed result, not the copy.

---

## Exercises

1. Change the literal from `{3, 4}` to `{5, 6}`.
2. Patch `mul` back to `sub`. What does `manhattan` print for `{3, 4}`?
3. Add a third `int` member and find how the structure is passed.
4. Why does `expression p.y = 9` not change the caller's `Point`?

---

**Next:** [Chapter 83 — C++ Function Parameters: Real-Life Example](chapter-83-cpp-function-real-life.md)
