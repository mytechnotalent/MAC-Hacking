# Chapter 86 — C++ Recursion

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_functions_recursion.asp>
>
> **Learning objectives**
> - Write a recursive function with a base case and a recursive case.
> - Trace `factorial` through its stack frames.
> - See the recursive `bl` and the multiply after it returns.
> - Patch the starting argument in Ghidra and re-sign.

---

## Part A — The Lesson

**Recursion** is a function calling itself. Every recursive function needs:

1. a **base case** that stops the recursion;
2. a **recursive case** that moves toward the base case.

```cpp
int factorial(int n) {
    if (n <= 1) {
        return 1;                 // base case
    }
    return n * factorial(n - 1);  // recursive case
}
```

For `factorial(5)`:

```
factorial(5) = 5 * factorial(4)
             = 5 * 4 * factorial(3)
             = 5 * 4 * 3 * factorial(2)
             = 5 * 4 * 3 * 2 * factorial(1)
             = 120
```

Each call gets its own stack frame holding its own `n`. Without a base case,
the calls continue until the stack is exhausted and the process crashes.

---

## Part B — Build and Run

Use `book/examples/ch86/recursion.cpp`:

```cpp
int factorial(int n) {
    if (n <= 1) {
        return 1;
    }
    return n * factorial(n - 1);
}

int main() {
    cout << "factorial(5): " << factorial(5) << endl;
    return 0;
}
```

Build and run:

```sh
cd book/examples/ch86
clang++ -g -O0 -o recursion recursion.cpp
./recursion
```

Output:

```
factorial(5): 120
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch86
lldb ./recursion
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) breakpoint set --name factorial
(lldb) run
(lldb) disassemble --name main
```

`main` passes the starting value:

```
0x100000578  mov  w0, #0x5        ; n = 5
0x10000057c  bl   0x1000004e8     ; call factorial
```

The recursive function:

```
0x1000004e8  sub  sp, sp, #0x20
0x1000004ec  stp  x29, x30, [sp, #0x10]  ; save frame and return address
0x1000004f4  str  w0, [sp, #0x8]         ; n
0x1000004f8  ldr  w8, [sp, #0x8]
0x1000004fc  subs w8, w8, #0x1           ; n - 1
0x100000500  b.gt 0x100000514            ; n > 1 -> recurse
0x100000508  mov  w8, #0x1               ; base case
0x100000510  b    0x100000538
0x100000514  ldr  w8, [sp, #0x8]
0x100000518  str  w8, [sp, #0x4]         ; save n across the call
0x100000520  subs w0, w8, #0x1
0x100000524  bl   0x1000004e8            ; factorial(n - 1)
0x100000528  ldr  w8, [sp, #0x4]
0x10000052c  mul  w8, w8, w0             ; n * result
0x100000538  ldur w0, [x29, #-0x4]
0x100000540  ldp  x29, x30, [sp, #0x10]
0x100000544  ret
```

Continue to the first call:

```
(lldb) continue
(lldb) frame variable
```

```
(int) n = 5
```

Change the starting value:

```
(lldb) expression n = 6
(lldb) breakpoint disable 2
(lldb) continue
```

Output:

```
factorial(5): 720
```

The label is a string literal and still says `5`. Disabling the breakpoint
also prevents it from stopping on every recursive call. Quit:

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
2. Directory `~/book`, name `ch86`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch86/recursion`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `recursion`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `factorial(5): `.
2. Follow the reference to `main`, then follow the call to `factorial`.

### Step 6: Patch the argument

1. Press `G` → `0x100000578`.
2. Right-click `mov w0, #0x5`.
3. **Patch Instruction** → `mov w0, #0x6`.
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch86/recursion-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch86
chmod +x recursion-patched
codesign --remove-signature recursion-patched
codesign -s - recursion-patched
xattr -d com.apple.quarantine recursion-patched 2>/dev/null
./recursion-patched
```

Verified output:

```
factorial(5): 720
```

### Command-line check of the same bytes

```sh
python3 - <<'EOF'
import struct
d = bytearray(open("recursion", "rb").read())
d[0x578:0x57c] = struct.pack("<I", 0x528000C0)  # mov w0, #0x6
open("recursion-patched", "wb").write(d)
EOF
```

---

## Key takeaways

- A recursive call is an ordinary `bl` to the same address.
- The base case is a compare and branch; without it the stack grows forever.
- Each frame saves its own `n` and return address.
- The multiply happens after the recursive call returns.

---

## Exercises

1. Patch the base case constant from `1` to `2`. What does `factorial(5)` print?
2. Patch the starting value to `10`. How large is the result?
3. Break on `factorial` and inspect backtrace frames 0, 1, and 2.
4. Why does `-O0` make the recursion easy to see?

---

**Next:** [Chapter 87 — C++ Lambda](chapter-87-cpp-lambda.md)
