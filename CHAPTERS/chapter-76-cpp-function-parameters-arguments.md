# Chapter 76 — C++ Function Parameters: Parameters/Arguments

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_function_param.asp>
>
> **Learning objectives**
> - Tell the difference between a parameter and an argument.
> - Pass values into a function and use them in the body.
> - See arguments arrive in `w0` and `w1`.
> - Patch an argument at the call site in Ghidra and re-sign.

---

## Part A — The Lesson

A **parameter** is the variable in the function definition. An **argument**
is the value supplied by the caller:

```cpp
int add(int a, int b) {   // a and b are parameters
    return a + b;
}

add(10, 20);              // 10 and 20 are arguments
```

Parameters are local variables. C++ passes them **by value**: the function
gets a copy. Changing `a` inside `add` does not change the caller's variable.

On Apple Silicon the first integer arguments go in `w0`, `w1`, and so on.
The caller places the values, then executes `bl`.

---

## Part B — Build and Run

Use `book/examples/ch76/parameters_arguments.cpp`:

```cpp
int add(int a, int b) {
    return a + b;
}

int main() {
    int x = 4;
    int y = 6;
    cout << "add(x, y): " << add(x, y) << endl;
    cout << "add(10, 20): " << add(10, 20) << endl;
    return 0;
}
```

Build and run:

```sh
cd book/examples/ch76
clang++ -g -O0 -o parameters_arguments parameters_arguments.cpp
./parameters_arguments
```

Output:

```
add(x, y): 10
add(10, 20): 30
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch76
lldb ./parameters_arguments
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) breakpoint set --name add
(lldb) run
(lldb) disassemble --name main
```

The second call in `main`:

```
0x100000588  mov  w0, #0xa        ; first argument = 10
0x10000058c  mov  w1, #0x14       ; second argument = 20
0x100000590  bl   0x1000004e8     ; call add
```

The callee copies both registers to the stack:

```
0x1000004e8  sub  sp, sp, #0x10
0x1000004ec  str  w0, [sp, #0xc]  ; a
0x1000004f0  str  w1, [sp, #0x8]  ; b
0x1000004f4  ldr  w8, [sp, #0xc]
0x1000004f8  ldr  w9, [sp, #0x8]
0x1000004fc  add  w0, w8, w9
0x100000504  ret
```

Continue to `add` for the first call:

```
(lldb) continue
(lldb) frame variable
```

```
(int) a = 4
(int) b = 6
```

Change one copy:

```
(lldb) expression a = 30
(lldb) breakpoint disable 2
(lldb) continue
```

Output:

```
add(x, y): 36
add(10, 20): 30
```

The second call is unaffected because it passes its own literals. Quit:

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
2. Directory `~/book`, name `ch76`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch76/parameters_arguments`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `parameters_arguments`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `add(10, 20): `.
2. Follow the reference to `main`.

### Step 6: Patch the first argument

1. Press `G` → `0x100000588`.
2. Right-click `mov w0, #0xa`.
3. **Patch Instruction** → `mov w0, #0x28` (40).
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch76/parameters_arguments-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch76
chmod +x parameters_arguments-patched
codesign --remove-signature parameters_arguments-patched
codesign -s - parameters_arguments-patched
xattr -d com.apple.quarantine parameters_arguments-patched 2>/dev/null
./parameters_arguments-patched
```

Verified output:

```
add(x, y): 10
add(10, 20): 60
```

### Command-line check of the same bytes

```sh
python3 - <<'EOF'
import struct
d = bytearray(open("parameters_arguments", "rb").read())
d[0x588:0x58c] = struct.pack("<I", 0x52800500)  # mov w0, #0x28
open("parameters_arguments-patched", "wb").write(d)
EOF
```

---

## Key takeaways

- Parameters are the names; arguments are the values.
- Arguments are passed by value, in `w0`, `w1`, ….
- At `-O0` the callee spills each register to its own stack slot.
- Changing a parameter inside a function does not touch the caller.

---

## Exercises

1. Patch the second argument `0x10000058c` from `0x14` to `0x1e` (30).
2. Change the first call's variables at `0x100000520` and `0x100000528`.
3. Break on `add` and set `b = 0`; what does the first line print?
4. Why does disabling the breakpoint matter for the second call?

---

**Next:** [Chapter 77 — C++ Function Parameters: Default Parameter](chapter-77-cpp-function-default-parameter.md)
