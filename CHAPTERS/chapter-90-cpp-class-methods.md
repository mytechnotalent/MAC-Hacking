# Chapter 90 — C++ Class Methods

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_class_methods.asp>
>
> **Learning objectives**
> - Define methods inside and outside a class.
> - See a method call as a `bl` plus a hidden object pointer.
> - Watch a method mutate an attribute.
> - Patch a method argument in Ghidra and re-sign.

---

## Part A — The Lesson

Methods can be declared in the class and defined outside it:

```cpp
class Car {
public:
    string brand;
    int speed;

    void show();                    // declaration
    void accelerate(int amount);    // declaration
};

void Car::show() {                  // definition
    cout << brand << " speed: " << speed << endl;
}

void Car::accelerate(int amount) {
    speed += amount;
}
```

`Car::` tells the compiler which class the function belongs to.
Inside a method, `brand` and `speed` mean "the members of this object".

A call such as `c.accelerate(20)` becomes:

1. put the address of `c` in `x0`;
2. put `20` in `w1`;
3. `bl` the mangled symbol `__ZN3Car10accelerateEi`.

Because the methods are defined out of line and the program is built
with `-O0`, both are real, external functions:

```
00000001000004e8 (__TEXT,__text) external __ZN3Car4showEv
0000000100000650 (__TEXT,__text) external __ZN3Car10accelerateEi
```

`accelerate` reads `speed` at offset `+0x18`, adds the argument, and
writes it back. That is a direct, non-virtual update: there is no
vtable in this chapter.

---

## Part B — Build and Run

Use `book/examples/ch90/class_methods.cpp`:

```cpp
Car c;
c.brand = "Volvo";
c.speed = 60;
c.accelerate(20);
c.show();
```

Build and run:

```sh
cd book/examples/ch90
clang++ -g -O0 -o class_methods class_methods.cpp
./class_methods
```

Output:

```
Volvo speed: 80
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch90
lldb ./class_methods
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
```

The first stop is `main` entry. Continue to the line breakpoint:

```
(lldb) breakpoint set --file class_methods.cpp --line 26
Breakpoint 2: where = class_methods`main + 76 at class_methods.cpp:26:7, address = 0x00000001000006c4
(lldb) continue
```

The method has already run:

```
(lldb) frame variable c
```

```
(Car) c = (brand = "Volvo", speed = 80)
```

### Disassemble

```
(lldb) disassemble --name main
```

The call site:

```
0x1000006b0  mov   w8, #0x3c       ; speed = 60
0x1000006b4  str   w8, [sp, #0x40]
0x1000006b8  mov   w1, #0x14       ; 20
0x1000006bc  bl    0x100000650    ; Car::accelerate(int)
0x1000006c4  bl    0x1000004e8    ; Car::show()
```

The method body:

```
0x100000664  ldr   w8, [x9, #0x18] ; this->speed
0x100000668  add   w8, w8, w10     ; + amount
0x10000066c  str   w8, [x9, #0x18] ; store back
```

### Change a member at runtime

```
(lldb) expression c.speed = 200
(lldb) continue
```

Output:

```
Volvo speed: 200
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
2. Directory `~/book`, name `ch90`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch90/class_methods`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `class_methods`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `speed: `.
2. Follow the reference to `main`.
3. The method you want is `Car::accelerate(int)` at `0x100000650`.

### Step 6: Patch `accelerate(20)` to `accelerate(99)`

1. Press `G` → `0x1000006b8`.
2. Right-click `mov w1, #0x14`.
3. **Patch Instruction** → `mov w1, #0x63`.
4. Press Enter.

The Python equivalent:

```python
data[0x6b8:0x6bc] = bytes.fromhex("610c8052")   # mov w1, #0x63
```

With 60 as the starting speed the result becomes `60 + 99 = 159`.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch90/class_methods-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch90
chmod +x class_methods-patched
codesign --remove-signature class_methods-patched
codesign -s - class_methods-patched
xattr -d com.apple.quarantine class_methods-patched 2>/dev/null
./class_methods-patched
```

Output:

```
Volvo speed: 159
```

---

## Key takeaways

- A method is a function whose first argument is the object address.
- Out-of-line methods produce external, unmangled-at-runtime symbols.
- `this` is `x0`, and members sit at fixed offsets from it.
- Patching a call's argument changes the method's effect.

---

## Exercises

1. Patch `accelerate(20)` to `accelerate(0)`.
2. Break inside `Car::accelerate` and read `w1`.
3. Add a `brake(int)` method and find its symbol.
4. Why does `show()` load `speed` from `[x8, #0x18]`?

---

**Next:** [Chapter 91 — C++ Constructors: Constructors](chapter-91-cpp-constructors.md)
