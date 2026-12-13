# Chapter 75 — C++ Functions

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_functions.asp>
>
> **Learning objectives**
> - Declare and call a function with a return type, a name, and a body.
> - Use `void` functions and functions that return a value.
> - See a call become `bl`, arguments in `w0`, and the result in `w0`.
> - Patch `mul` to `add` in Ghidra and re-sign.

---

## Part A — The Lesson

A function is a named block of code that you can call:

```cpp
returnType name(parameters) {
    // body
}
```

A function that returns nothing uses `void`:

```cpp
void greet() {
    cout << "Hello from a function" << endl;
}
```

A function that returns a value names the type and uses `return`:

```cpp
int square(int n) {
    return n * n;
}
```

Call both from `main`:

```cpp
greet();
cout << "square(7): " << square(7) << endl;
```

`main` is itself a function. Every call pushes a return address and jumps;
the callee returns with `ret`.

---

## Part B — Build and Run

Use `book/examples/ch75/functions.cpp`:

```cpp
void greet() {
    cout << "Hello from a function" << endl;
}

int square(int n) {
    return n * n;
}

int main() {
    greet();
    cout << "square(7): " << square(7) << endl;
    return 0;
}
```

Build and run:

```sh
cd book/examples/ch75
clang++ -g -O0 -o functions functions.cpp
./functions
```

Output:

```
Hello from a function
square(7): 49
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch75
lldb ./functions
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) breakpoint set --name square
(lldb) run
(lldb) frame variable
(lldb) disassemble --name main
```

Key instructions in `main`:

```
0x100000630  mov  w0, #0x7          ; argument 7
0x100000634  bl   0x1000005e0       ; call square
```

`square` itself:

```
0x1000005e0  sub  sp, sp, #0x10
0x1000005e4  str  w0, [sp, #0xc]    ; save n
0x1000005e8  ldr  w8, [sp, #0xc]
0x1000005ec  ldr  w9, [sp, #0xc]
0x1000005f0  mul  w0, w8, w9        ; return n * n
0x1000005f8  ret
```

Continue to the second breakpoint:

```
(lldb) continue
(lldb) frame variable
```

```
(int) n = 7
```

Change the parameter while the function is running:

```
(lldb) expression n = 9
(lldb) continue
```

Output:

```
Hello from a function
square(7): 81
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
2. Directory `~/book`, name `ch75`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch75/functions`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `functions`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `square(7): `.
2. Follow the reference to `main`.

### Step 6: Patch `mul` to `add`

1. Press `G` → `0x1000005f0`.
2. Right-click `mul w0, w8, w9`.
3. **Patch Instruction** → `add w0, w8, w9`.
4. Press Enter.

The function now returns `n + n` instead of `n * n`.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch75/functions-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch75
chmod +x functions-patched
codesign --remove-signature functions-patched
codesign -s - functions-patched
xattr -d com.apple.quarantine functions-patched 2>/dev/null
./functions-patched
```

Verified output:

```
Hello from a function
square(7): 14
```

### Command-line check of the same bytes

The instruction at virtual address `0x1000005f0` is at file offset `0x5f0`:

```sh
python3 - <<'EOF'
import struct
d = bytearray(open("functions", "rb").read())
d[0x5f0:0x5f4] = struct.pack("<I", 0x0B090100)  # add w0, w8, w9
open("functions-patched", "wb").write(d)
EOF
```

---

## Key takeaways

- A function call is `bl`; the return is `ret`.
- Integer arguments arrive in `w0`, `w1`, … and the result leaves in `w0`.
- At `-O0` parameters are copied to the stack before use.
- Patching the arithmetic inside a function changes every call to it.

---

## Exercises

1. Patch `add w0, w8, w9` to `sub w0, w8, w9`. What does `square(7)` print?
2. Change the argument at `0x100000630` from `7` to `9`.
3. Break on `greet` and find its `ret`.
4. Why does `square` not need `main` to know how it computes the result?

---

**Next:** [Chapter 76 — C++ Function Parameters: Parameters/Arguments](chapter-76-cpp-function-parameters-arguments.md)
