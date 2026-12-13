# Chapter 105 — C++ Operator Overload

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_operator_overloading.asp>
>
> **Learning objectives**
> - Overload an operator for a user-defined class.
> - See `a + b` become a method call.
> - Recognise the `pl` mangling for `operator+`.
> - Patch the arithmetic inside the operator and re-sign.

---

## Part A — The Lesson

C++ lets a class define what an operator means for its objects:

```cpp
class Complex {
public:
    int re;
    int im;

    Complex(int r, int i) : re(r), im(i) {}

    Complex operator+(const Complex& o) {
        return Complex(re + o.re, im + o.im);
    }

    void show() {
        cout << re << "+" << im << "i" << endl;
    }
};

int main() {
    Complex a(2, 3);
    Complex b(4, 5);
    Complex c = a + b;    // a.operator+(b)
    c.show();
}
```

`a + b` is rewritten by the compiler as `a.operator+(b)`. The operator
is an ordinary method with a hidden `this`, so it receives:

- `x0` = `&a` (this)
- `x1` = `&b` (the `const Complex&` argument)

The mangled name uses `pl` for `operator+`:

```
__ZN7ComplexplERKS_
```

Decoded: `Complex`, `pl`, `RKS_` = reference to const `Complex`.

The body adds `re` and `im` separately and constructs a temporary:

```
0x1000005a8  ldr   w9, [x8]       ; this->re
0x1000005b0  ldr   w10, [x10]     ; o.re
0x1000005b4  add   w1, w9, w10    ; real part
0x1000005c4  add   w2, w8, w9     ; imaginary part
0x1000005cc  bl    0x100000554    ; Complex::Complex(int, int)
```

Patching `add` to `sub` changes the real part only: the two instructions
differ by one bit in the opcode.

---

## Part B — Build and Run

Use `book/examples/ch105/operator_overload.cpp`:

```cpp
Complex a(2, 3);
Complex b(4, 5);
Complex c = a + b;
c.show();
```

Build and run:

```sh
cd book/examples/ch105
clang++ -g -O0 -o operator_overload operator_overload.cpp
./operator_overload
```

Output:

```
6+8i
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch105
lldb ./operator_overload
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
```

The first stop is `main` entry. Continue to the line breakpoint:

```
(lldb) breakpoint set --file operator_overload.cpp --line 24
Breakpoint 2: where = operator_overload`main + 88 at operator_overload.cpp:24:7, address = 0x0000000100000540
(lldb) continue
(lldb) frame variable c
```

```
(Complex) c = (re = 6, im = 8)
```

### Disassemble

```
(lldb) disassemble --name main
```

```
0x100000508  mov   w1, #0x2
0x10000050c  mov   w2, #0x3
0x100000510  bl    0x100000554    ; Complex::Complex(int, int)
0x10000051c  mov   w1, #0x4
0x100000520  mov   w2, #0x5
0x100000524  bl    0x100000554    ; Complex::Complex(int, int)
0x100000530  bl    0x1000010b8    ; Complex::operator+(Complex const&)
0x100000540  bl    0x1000010c4    ; Complex::show()
```

The operator body:

```
0x1000005a4  ldr   x8, [sp, #0x10]  ; this
0x1000005a8  ldr   w9, [x8]         ; this->re
0x1000005ac  ldr   x10, [sp, #0x8]  ; &o
0x1000005b0  ldr   w10, [x10]       ; o.re
0x1000005b4  add   w1, w9, w10
0x1000005b8  ldr   w8, [x8, #0x4]   ; this->im
0x1000005c0  ldr   w9, [x9, #0x4]   ; o.im
0x1000005c4  add   w2, w8, w9
0x1000005cc  bl    0x100000554    ; Complex::Complex(int, int)
```

### Change the result at runtime

```
(lldb) expression c.re = 100
(lldb) continue
```

Output:

```
100+8i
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
2. Directory `~/book`, name `ch105`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch105/operator_overload`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `operator_overload`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `operator+`

1. **Window → Symbol Table** → filter `operator`.
2. Double-click `__ZN7ComplexplERKS_` (`0x100000590`).
3. `main` calls it at `0x100000530`.

### Step 6: Turn the real-part addition into a subtraction

1. Press `G` → `0x1000005b4`.
2. Right-click `add w1, w9, w10`.
3. **Patch Instruction** → `sub w1, w9, w10`.
4. Press Enter.

The Python equivalent clears the op bit:

```python
data[0x5b4:0x5b8] = bytes.fromhex("21010a4b")   # sub w1, w9, w10
```

The imaginary part still uses `add`, so the result becomes
`2 - 4 = -2` for the real part and `3 + 5 = 8` for the imaginary part.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch105/operator_overload-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch105
chmod +x operator_overload-patched
codesign --remove-signature operator_overload-patched
codesign -s - operator_overload-patched
xattr -d com.apple.quarantine operator_overload-patched 2>/dev/null
./operator_overload-patched
```

Output:

```
-2+8i
```

---

## Key takeaways

- `a + b` is `a.operator+(b)` at the source and ABI level.
- Operator methods use the normal hidden-`this` convention.
- Mangled names encode operators (`pl` for `+`).
- `add` and `sub` differ by a single opcode bit, so the patch is tiny.

---

## Exercises

1. Patch the imaginary `add` instead and predict the output.
2. Add `operator-` and find its mangled name.
3. Make `operator+` a free function and compare the calling convention.
4. Why does `operator+` return by value here?

---

This closes the C++ reverse-engineering sequence. You have now taken a
program from source, through the compiler, the debugger, the disassembler,
and a patched, re-signed binary - one lesson at a time.
