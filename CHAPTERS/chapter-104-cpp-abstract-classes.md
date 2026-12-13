# Chapter 104 — C++ Polymorphism: Abstract Classes

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_polymorphism_abstract.asp> (Abstract Classes)
>
> **Learning objectives**
> - Declare a pure virtual function and an abstract class.
> - See `__cxa_pure_virtual` in an abstract vtable.
> - Call a concrete override through a base pointer.
> - Patch a floating-point constant in Ghidra and re-sign.

---

## Part A — The Lesson

A **pure virtual** function has no body:

```cpp
class Shape {
public:
    virtual double area() const = 0;
    virtual ~Shape() {}
};

class Rect : public Shape {
    double w;
    double h;

public:
    Rect(double w, double h) : w(w), h(h) {}

    double area() const override {
        return w * h;
    }
};
```

`Shape` is **abstract**: it cannot be instantiated because `area()` has
no implementation. A derived class becomes concrete by overriding every
pure virtual function.

The compiler fills the abstract vtable slot with
`___cxa_pure_virtual`, a libc++abi routine that aborts if called. The
concrete `Rect` vtable points at `Rect::area` instead:

```
Shape vtable (0x100004050)
  +0x10  ___cxa_pure_virtual   (bind to libc++abi)
  +0x18  Shape::~Shape (D1)
  +0x20  Shape::~Shape (D0)

Rect vtable (0x100004000)
  +0x10  0x00100000000007f4    Rect::area
```

`Rect` fields start after the vptr:

```
+0x00  vptr
+0x08  double w
+0x10  double h
```

`area()` loads both doubles and executes `fmul d0, d0, d1`.

---

## Part B — Build and Run

Use `book/examples/ch104/abstract_classes.cpp`:

```cpp
int main() {
    Rect r(3, 4);
    Shape* s = &r;
    cout << "Area: " << s->area() << endl;
    return 0;
}
```

Build and run:

```sh
cd book/examples/ch104
clang++ -g -O0 -o abstract_classes abstract_classes.cpp
./abstract_classes
```

Output:

```
Area: 12
```

The vtable slots:

```sh
nm -nm abstract_classes | grep -E 'area|ZTV|ZTI|ZTS'
```

```
00000001000007f4 (__TEXT,__text) non-external (was a private external) __ZNK4Rect4areaEv
0000000100001383 (__TEXT,__const) non-external (was a private external) __ZTS4Rect
0000000100001389 (__TEXT,__const) non-external (was a private external) __ZTS5Shape
0000000100004000 (__DATA_CONST,__const) non-external (was a private external) __ZTV4Rect
0000000100004028 (__DATA_CONST,__const) non-external (was a private external) __ZTI4Rect
0000000100004050 (__DATA_CONST,__const) non-external (was a private external) __ZTV5Shape
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch104
lldb ./abstract_classes
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
```

The first stop is `main` entry. Continue to the line breakpoint:

```
(lldb) breakpoint set --file abstract_classes.cpp --line 25
Breakpoint 2: where = abstract_classes`main + 44 at abstract_classes.cpp:25:10, address = 0x00000001000005b4
(lldb) continue
(lldb) frame variable r.w r.h
```

```
(double) r.w = 3
(double) r.h = 4
```

Call the virtual function directly:

```
(lldb) expression s->area()
```

```
(double) $0 = 12
```

### Disassemble

```
(lldb) disassemble --name main
```

```
0x1000005a0  fmov  d0, #3.00000000
0x1000005a4  fmov  d1, #4.00000000
0x1000005a8  bl    0x10000064c    ; Rect::Rect(double, double)
...
0x1000005d0  ldur  x0, [x29, #-0x28] ; s
0x1000005d4  ldr   x8, [x0]           ; vptr
0x1000005d8  ldr   x8, [x8]           ; slot 0: area
0x1000005dc  blr   x8
```

The override:

```
0x1000007f4  Rect::area() const:
0x100000800  ldr   d0, [x8, #0x8]   ; w
0x100000804  ldr   d1, [x8, #0x10]  ; h
0x100000808  fmul  d0, d0, d1
0x100000810  ret
```

### Change a field at runtime

```
(lldb) expression r.w = 5
(lldb) continue
```

Output:

```
Area: 20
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
2. Directory `~/book`, name `ch104`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch104/abstract_classes`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `abstract_classes`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main` and the vtables

1. **Window → Defined Strings** → filter `Area: `.
2. Follow the reference to `main`.
3. **Symbol Tree → Labels** → `__ZTV4Rect` at `0x100004000`;
   slot `+0x10` holds `Rect::area`.
4. `__ZTV5Shape` at `0x100004050`; its slot `+0x10` is the
   `___cxa_pure_virtual` import.

### Step 6: Patch the width `3.0` to `5.0`

1. Press `G` → `0x1000005a0`.
2. Right-click `fmov d0, #3.00000000`.
3. **Patch Instruction** → `fmov d0, #5.00000000`.
4. Press Enter.

The Python equivalent:

```python
data[0x5a0:0x5a4] = bytes.fromhex("0090621e")   # fmov d0, #5.0
```

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch104/abstract_classes-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch104
chmod +x abstract_classes-patched
codesign --remove-signature abstract_classes-patched
codesign -s - abstract_classes-patched
xattr -d com.apple.quarantine abstract_classes-patched 2>/dev/null
./abstract_classes-patched
```

Output:

```
Area: 20
```

---

## Key takeaways

- A pure virtual function makes its class abstract.
- Abstract vtable slots contain `___cxa_pure_virtual`.
- A concrete override occupies the same slot index.
- Floating-point constants are encoded directly in `fmov` immediates.

---

## Exercises

1. Add a `Circle` class with its own `area()`.
2. Find the width and height offsets in `Rect`.
3. Try to instantiate `Shape` and read the compiler error.
4. Why does the vtable slot for `area` come before the destructor?

---

**Next:** [Chapter 105 — C++ Operator Overload](chapter-105-cpp-operator-overload.md)
