# Chapter 78 — C++ Function Parameters: Multiple Parameters

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_function_multiple.asp>
>
> **Learning objectives**
> - Declare a function with more than one parameter.
> - Match argument order to parameter order.
> - See three integer arguments in `w0`, `w1`, and `w2`.
> - Patch one argument in Ghidra and re-sign.

---

## Part A — The Lesson

A function can take as many parameters as it needs:

```cpp
int boxVolume(int length, int width, int height) {
    return length * width * height;
}

boxVolume(2, 3, 4);   // 24
```

Order matters. `boxVolume(2, 3, 4)` is not the same call as
`boxVolume(4, 3, 2)` in general, even though multiplication happens to be
commutative here.

The Apple Silicon calling convention assigns integer arguments left to right:

| Argument | Register |
|---|---|
| `length` | `w0` |
| `width` | `w1` |
| `height` | `w2` |

Once registers run out, later arguments go on the stack.

---

## Part B — Build and Run

Use `book/examples/ch78/multiple_parameters.cpp`:

```cpp
int boxVolume(int length, int width, int height) {
    return length * width * height;
}

int main() {
    cout << "boxVolume(2, 3, 4): " << boxVolume(2, 3, 4) << endl;
    return 0;
}
```

Build and run:

```sh
cd book/examples/ch78
clang++ -g -O0 -o multiple_parameters multiple_parameters.cpp
./multiple_parameters
```

Output:

```
boxVolume(2, 3, 4): 24
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch78
lldb ./multiple_parameters
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) breakpoint set --name boxVolume
(lldb) run
(lldb) disassemble --name main
```

The call site loads all three registers:

```
0x100000544  mov  w0, #0x2        ; length
0x100000548  mov  w1, #0x3        ; width
0x10000054c  mov  w2, #0x4        ; height
0x100000550  bl   0x1000004e8     ; call boxVolume
```

The callee spills them and multiplies twice:

```
0x1000004e8  sub  sp, sp, #0x10
0x1000004ec  str  w0, [sp, #0xc]
0x1000004f0  str  w1, [sp, #0x8]
0x1000004f4  str  w2, [sp, #0x4]
0x1000004f8  ldr  w8, [sp, #0xc]
0x1000004fc  ldr  w9, [sp, #0x8]
0x100000500  mul  w8, w8, w9
0x100000508  mul  w0, w8, w9        ; w9 reloaded with height
0x100000510  ret
```

Continue to the function:

```
(lldb) continue
(lldb) frame variable
```

```
(int) length = 2
(int) width = 3
(int) height = 4
```

Change the third parameter:

```
(lldb) expression height = 10
(lldb) breakpoint disable 2
(lldb) continue
```

Output:

```
boxVolume(2, 3, 4): 60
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
2. Directory `~/book`, name `ch78`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch78/multiple_parameters`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `multiple_parameters`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `boxVolume(2, 3, 4): `.
2. Follow the reference to `main`.

### Step 6: Patch the height argument

1. Press `G` → `0x10000054c`.
2. Right-click `mov w2, #0x4`.
3. **Patch Instruction** → `mov w2, #0x5`.
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch78/multiple_parameters-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch78
chmod +x multiple_parameters-patched
codesign --remove-signature multiple_parameters-patched
codesign -s - multiple_parameters-patched
xattr -d com.apple.quarantine multiple_parameters-patched 2>/dev/null
./multiple_parameters-patched
```

Verified output:

```
boxVolume(2, 3, 4): 30
```

### Command-line check of the same bytes

```sh
python3 - <<'EOF'
import struct
d = bytearray(open("multiple_parameters", "rb").read())
d[0x54c:0x550] = struct.pack("<I", 0x528000A2)  # mov w2, #0x5
open("multiple_parameters-patched", "wb").write(d)
EOF
```

---

## Key takeaways

- Multiple integer parameters occupy consecutive registers.
- Argument order is part of the call's meaning.
- At `-O0` every parameter gets its own stack slot.
- Patching `w2` changes only the third argument.

---

## Exercises

1. Patch `w1` from `3` to `6`.
2. Patch `w0` from `2` to `10`.
3. Add a fourth parameter and find where it is passed.
4. Why does the compiler reload `w9` before the second multiply?

---

**Next:** [Chapter 79 — C++ Function Parameters: Return Values](chapter-79-cpp-function-return-values.md)
