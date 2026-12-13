# Chapter 87 — C++ Lambda

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_functions_lambda.asp>
>
> **Learning objectives**
> - Write a lambda with a capture list and parameters.
> - Understand that a lambda creates a closure object.
> - See the capture stored on the stack and read by `operator()`.
> - Patch the captured value in Ghidra and re-sign.

---

## Part A — The Lesson

A **lambda** is an anonymous function written where it is used:

```cpp
int base = 10;
auto addBase = [base](int x) {
    return x + base;
};

cout << addBase(5) << endl;   // 15
```

Parts of the syntax:

| Part | Meaning |
|---|---|
| `[base]` | capture `base` by value |
| `(int x)` | parameter list |
| `{ return x + base; }` | body |

The compiler turns the lambda into a small class called a **closure**. The
captured variable becomes a data member, and the body becomes
`operator()`. Because `addBase` captures `base` by value, the closure holds
its own copy.

`[&]` captures by reference instead, and `[=]` captures everything used by
value. A capture-by-value closure does not see later changes to the original
variable.

---

## Part B — Build and Run

Use `book/examples/ch87/lambda.cpp`:

```cpp
int main() {
    int base = 10;
    auto addBase = [base](int x) {
        return x + base;
    };
    cout << "addBase(5): " << addBase(5) << endl;
    return 0;
}
```

Build and run:

```sh
cd book/examples/ch87
clang++ -g -O0 -o lambda lambda.cpp
./lambda
```

Output:

```
addBase(5): 15
```

List the generated function:

```sh
nm -n lambda | grep '__ZZ'
nm -n lambda | grep ' T _main'
```

```
00000001000005b0 t __ZZ4mainENK3$_0clEi
00000001000004e8 T _main
```

The first symbol is `main::$_0::operator()(int) const`.

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch87
lldb ./lambda
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) disassemble --name main
```

Key instructions:

```
0x100000500  mov  w8, #0xa         ; base = 10
0x100000504  stur w8, [x29, #-0x8]
0x100000508  ldur w8, [x29, #-0x8]
0x10000050c  sub  x9, x29, #0xc    ; closure storage
0x100000510  str  x9, [sp]
0x100000514  stur w8, [x29, #-0xc] ; copy base into closure
...
0x100000538  mov  w1, #0x5         ; argument x
0x10000053c  bl   0x1000005b0      ; operator()(int)
```

The generated operator:

```
0x1000005b0  sub  sp, sp, #0x10
0x1000005b4  str  x0, [sp, #0x8]   ; this = closure
0x1000005b8  str  w1, [sp, #0x4]   ; x
0x1000005bc  ldr  x9, [sp, #0x8]
0x1000005c0  ldr  w8, [sp, #0x4]
0x1000005c4  ldr  w9, [x9]         ; captured base
0x1000005c8  add  w0, w8, w9
0x1000005d0  ret
```

Set a breakpoint after the closure is built:

```
(lldb) breakpoint set --file lambda.cpp --line 9
(lldb) continue
(lldb) frame variable
```

```
(int) base = 10
((unnamed class)) addBase = (base = 10)
```

Change the closure's own copy:

```
(lldb) expression addBase.base = 100
(lldb) continue
```

Output:

```
addBase(5): 105
```

The original `base` is irrelevant now; `operator()` reads the member.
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
2. Directory `~/book`, name `ch87`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch87/lambda`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `lambda`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `addBase(5): `.
2. Follow the reference to `main`.

Ghidra also shows the closure method as
`main::$_0::operator()(int) const` at `0x1000005b0`.

### Step 6: Patch the captured value

1. Press `G` → `0x100000500`.
2. Right-click `mov w8, #0xa`.
3. **Patch Instruction** → `mov w8, #0x64` (100).
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch87/lambda-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch87
chmod +x lambda-patched
codesign --remove-signature lambda-patched
codesign -s - lambda-patched
xattr -d com.apple.quarantine lambda-patched 2>/dev/null
./lambda-patched
```

Verified output:

```
addBase(5): 105
```

### Command-line check of the same bytes

```sh
python3 - <<'EOF'
import struct
d = bytearray(open("lambda", "rb").read())
d[0x500:0x504] = struct.pack("<I", 0x52800C88)  # mov w8, #0x64
open("lambda-patched", "wb").write(d)
EOF
```

---

## Key takeaways

- A lambda is syntax for a compiler-generated closure class.
- Captures become data members; the body becomes `operator()`.
- Capture by value copies at the point the lambda is created.
- The closure object is passed as an implicit first argument in `x0`.

---

## Exercises

1. Patch the `add` in `operator()` at `0x1000005c8` to `sub`.
2. Change the lambda call argument from `5` to `50`.
3. Rewrite the capture as `[&base]` and compare the assembly.
4. Why does changing `base` after the lambda is created have no effect on a
   `[base]` capture?

---

**Next:** [Chapter 88 — C++ OOP](chapter-88-cpp-oop.md)
