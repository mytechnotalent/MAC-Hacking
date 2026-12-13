# Chapter 28 — C++ Type Conversion

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_type_conversion.asp>
>
> **Learning objectives**
> - Understand implicit and explicit conversions.
> - Convert between `int`, `double`, `float`, and `char`.
> - Know what truncation does.
> - See conversion instructions in ARM64 (`scvtf`, `fcvtzs`, `fcvt`, `sshll`).
> - Patch a converted value in Ghidra.

---

## Part A — The C++ Lesson

### 1. Implicit conversion

C++ converts types automatically when it is safe or when the language says so:

```cpp
int i = 10;
double d = i;      // int -> double (implicit)
```

The compiler inserts the conversion for you.

### 2. Explicit conversion

You can ask for a conversion with a cast:

```cpp
double pi = 3.99;
int x = (int)pi;              // C-style cast
int y = static_cast<int>(pi); // C++ style (preferred)
```

Both truncate toward zero: `3.99` becomes `3`.

### 3. Truncation vs. rounding

A cast from `double` to `int` **truncates**, it does not round:

```cpp
int a = (int)3.99;   // 3
int b = (int)-3.99;  // -3
```

Use `round()` from `<cmath>` if you want rounding.

### 4. `char` and `int`

A `char` is a small integer (its character code):

```cpp
char c = 'A';
int ascii = c;          // 65
char letter = 66;       // 'B'
```

Converting `int` to `char` keeps the low byte. Converting `char` to `int`
sign-extends or zero-extends depending on the type (`char` may be signed).

### 5. `float` and `double`

```cpp
float f = 3.5f;
double d = f;    // float -> double (exact for this value)
float g = d;     // double -> float (may lose precision)
```

`float` has about 7 significant digits; `double` has about 15.

### 6. `static_cast`

Prefer `static_cast` in C++:

```cpp
int x = static_cast<int>(3.99);
char c = static_cast<char>(66);
double d = static_cast<double>(10);
```

It is clearer and easier to search for than a C-style cast.

### 7. Strings to numbers

`std::stoi` and `std::stod` convert text to numbers:

```cpp
string s = "42";
int n = stoi(s);
```

This is a library call, not a machine instruction.

---

## Part B — Build and Run

Create `book/examples/ch09/conversion.cpp`:

```cpp
#include <iostream>
using namespace std;

int main() {
    int i = 10;
    double d = i;
    cout << "d = " << d << endl;

    double pi = 3.99;
    int truncated = pi;
    cout << "truncated = " << truncated << endl;

    int explicitInt = static_cast<int>(pi);
    cout << "explicitInt = " << explicitInt << endl;

    char c = 'A';
    int ascii = c;
    cout << "ascii = " << ascii << endl;

    int code = 66;
    char letter = static_cast<char>(code);
    cout << "letter = " << letter << endl;

    float f = 3.5f;
    double promoted = f;
    cout << "promoted = " << promoted << endl;
    return 0;
}
```

Build and run:

```sh
cd book/examples/ch09
clang++ -g -O0 -o conversion conversion.cpp
./conversion
```

Output:

```
d = 10
truncated = 3
explicitInt = 3
ascii = 65
letter = B
promoted = 3.5
```

---

## Part C — LLDB Hacking

```sh
lldb ./conversion
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) disassemble --name main
```

### 1. `int` → `double`

```
ldur s1, [x29, #-0x8]   ; load int i
mov.16b v0, v1
sshll.2d v0, v0, #0x0   ; sign-extend to 64-bit
scvtf d0, d0            ; signed int -> double
stur d0, [x29, #-0x10]
```

`scvtf` is the key instruction: **signed convert to floating point**.

### 2. `double` → `int`

```
ldur d0, [x29, #-0x18]
fcvtzs w8, d0           ; double -> signed int, truncate toward zero
stur w8, [x29, #-0x1c]
```

`fcvtzs` = **floating convert to signed integer, truncate**.

### 3. `char` → `int`

```
mov   w8, #0x41         ; 'A'
sturb w8, [x29, #-0x21]
ldursb w8, [x29, #-0x21] ; load signed byte
stur  w8, [x29, #-0x28]
```

The byte `0x41` is loaded and sign-extended into a 32-bit int. No special
conversion instruction is needed.

### 4. `int` → `char`

```
mov   w8, #0x42         ; 66
stur  w8, [x29, #-0x2c]
ldur  w8, [x29, #-0x2c]
sturb w8, [x29, #-0x2d] ; store low byte only
```

The low byte is kept; the upper bits are discarded.

### 5. `float` → `double`

```
ldr  s0, [sp, #0x2c]
fcvt d0, s0             ; single -> double
str  d0, [sp, #0x20]
```

`fcvt` converts between floating-point sizes.

### 6. Change a value at runtime

```
(lldb) expression i = 70
(lldb) continue
```

`d` becomes `70`. The conversion is recomputed from the new value.

---

## Part D — Ghidra Static Hacking

### 1. Import and find `main`

1. Import `conversion` into Ghidra and analyze.
2. Find `"truncated = "` or `"ascii = "` in Defined Strings.
3. Follow the reference to `main`.
4. The decompiler shows casts like `(int)pi` and `(double)i`.

### 2. Identify the conversion instructions

In the Listing:

- `scvtf d0, d0` — int → double
- `fcvtzs w8, d0` — double → int (truncate)
- `fcvt d0, s0` — float → double
- `ldursb w8, [...]` — char → int
- `sturb w8, [...]` — int → char (low byte)

### 3. Patch a converted value

Change the character `'A'` to `'B'`:

1. Press `G` → the address of `mov w8, #0x41` (in this build `0x1000005c0`).
2. Right-click → **Patch Instruction**.
3. Change to `mov w8, #0x42`.
4. Export as **Original File** → `conversion-patched`.
5. Re-sign and run:

   ```sh
   chmod +x conversion-patched
   codesign --remove-signature conversion-patched
   codesign -s - conversion-patched
   ./conversion-patched
   ```

Output:

```
ascii = 66
letter = B
```

`ascii` changed because the source character changed.

### 4. Patch the cast target

`int code = 66;` becomes `char letter`. Change `mov w8, #0x42` (66) to
`mov w8, #0x43` (67), and `letter` prints `C`.

---

## Part E — Conversion instruction map

| C++ conversion | ARM64 instruction(s) |
|---|---|
| `int` → `float`/`double` | `scvtf` (after sign-extension) |
| unsigned int → float | `ucvtf` |
| `double` → `int` (truncate) | `fcvtzs` (or `fcvtzu` unsigned) |
| `float` → `double` | `fcvt dD, sN` |
| `double` → `float` | `fcvt sD, dN` |
| `char` → `int` | `ldrsb` / `ldrb` |
| `int` → `char` | `strb` (low byte) |
| `bool` → `int` | `and w0, w0, #1` |
| `int` → `bool` | `cmp` + `cset ne` |

**Key insight:** conversions are instructions or simple loads/stores. The type
system exists only at compile time.

---

## Exercises

1. Convert `-3.99` to `int` and verify it truncates to `-3`.
2. Convert `300` to `char`. What value is stored? Why?
3. Patch the `scvtf` to `ucvtf` and observe the effect on negative numbers.
4. Change `pi` at runtime with lldb and see how both `truncated` and
   `explicitInt` change.
5. Explain why `char` → `int` uses `ldursb` (signed) rather than `ldurb`.

---

**Next:** Chapter 29 — C++ Strings: Strings Intro
