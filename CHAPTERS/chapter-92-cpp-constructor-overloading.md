# Chapter 92 — C++ Constructors: Constructor Overloading

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_constructors.asp> (Constructor Overloading)
>
> **Learning objectives**
> - Overload constructors with different parameter lists.
> - See overload resolution happen at compile time.
> - Identify each overload by its mangled symbol.
> - Patch one overload in Ghidra and re-sign.

---

## Part A — The Lesson

Several constructors can share the class name as long as their
parameters differ:

```cpp
class Car {
public:
    string brand;
    int year;

    Car() {                        // no arguments
        brand = "Generic";
        year = 2000;
    }

    Car(string b, int y) {         // two arguments
        brand = b;
        year = y;
    }
};
```

The compiler chooses the overload from the call:

```cpp
Car a;                 // Car::Car()
Car b("BMW", 1999);    // Car::Car(string, int)
```

There is no runtime lookup. The call site names the exact function:

```
__ZN3CarC1Ev                                  # Car()
__ZN3CarC1ENSt3__112basic_stringIcNS0_11char_traitsIcEENS0_9allocatorIcEEEEi
```

The long second name is `Car::Car(std::string, int)`. The main function
contains different `bl` targets for `a` and `b`, and the `1999` is a
plain immediate:

```
0x1000004fc  bl    Car::Car()
0x10000051c  mov   w2, #0x7cf     ; 1999
0x100000520  bl    Car::Car(string, int)
```

`__ZN3CarC2...` (base-object variant) is called from the
complete-object `C1` wrapper, just as in the previous chapter.

---

## Part B — Build and Run

Use `book/examples/ch92/ctor_overloading.cpp`:

```cpp
Car() {
    brand = "Generic";
    year = 2000;
}

Car(string b, int y) {
    brand = b;
    year = y;
}

int main() {
    Car a;
    Car b("BMW", 1999);
    a.show();
    b.show();
    return 0;
}
```

Build and run:

```sh
cd book/examples/ch92
clang++ -g -O0 -o ctor_overloading ctor_overloading.cpp
./ctor_overloading
```

Output:

```
Generic 2000
BMW 1999
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch92
lldb ./ctor_overloading
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
```

The first stop is `main` entry. Continue to the line breakpoint:

```
(lldb) breakpoint set --file ctor_overloading.cpp --line 27
Breakpoint 2: where = ctor_overloading`main + 72 at ctor_overloading.cpp:27:7, address = 0x0000000100000530
(lldb) continue
```

Both objects were built by different overloads:

```
(lldb) frame variable a b
```

```
(Car) a = (brand = "Generic", year = 2000)
(Car) b = (brand = "BMW", year = 1999)
```

### Disassemble

```
(lldb) disassemble --name main
```

The two constructor calls:

```
0x1000004fc  bl    0x1000005c0    ; Car::Car()
0x10000051c  mov   w2, #0x7cf     ; 1999
0x100000520  bl    0x100000620    ; Car::Car(string, int)
```

### Change a member at runtime

```
(lldb) expression b.year = 2026
(lldb) continue
```

Output:

```
Generic 2000
BMW 2026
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
2. Directory `~/book`, name `ch92`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch92/ctor_overloading`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `ctor_overloading`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `Generic`.
2. Follow the reference to `main`.
3. The two-argument constructor starts at `0x100000620`.

### Step 6: Patch `1999` to `2026`

1. Press `G` → `0x10000051c`.
2. Right-click `mov w2, #0x7cf`.
3. **Patch Instruction** → `mov w2, #0x7ea`.
4. Press Enter.

The Python equivalent:

```python
data[0x51c:0x520] = bytes.fromhex("42fd8052")   # mov w2, #0x7ea
```

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch92/ctor_overloading-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch92
chmod +x ctor_overloading-patched
codesign --remove-signature ctor_overloading-patched
codesign -s - ctor_overloading-patched
xattr -d com.apple.quarantine ctor_overloading-patched 2>/dev/null
./ctor_overloading-patched
```

Output:

```
Generic 2000
BMW 2026
```

---

## Key takeaways

- Overloads are distinct functions chosen at compile time.
- Mangled names encode the full parameter list.
- Each overload can be patched independently.
- There is no runtime cost for overload resolution.

---

## Exercises

1. Add a third constructor and predict its symbol.
2. Patch the default year instead of the two-argument one.
3. Break on the two-argument constructor and read `w2`.
4. Why can the compiler resolve the call without a vtable?

---

**Next:** [Chapter 93 — C++ Destructors](chapter-93-cpp-destructors.md)
