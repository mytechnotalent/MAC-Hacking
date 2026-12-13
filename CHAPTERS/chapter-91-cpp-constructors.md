# Chapter 91 — C++ Constructors: Constructors

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_constructors.asp> (Constructors)
>
> **Learning objectives**
> - Write a constructor that initialises an object.
> - See the constructor as a separate function called by `bl`.
> - Watch the object's fields appear after the call.
> - Patch a constructor immediate in Ghidra and re-sign.

---

## Part A — The Lesson

A **constructor** is a special method that runs automatically when an
object is created. It has the same name as the class and no return
type:

```cpp
class Car {
public:
    string brand;
    int year;

    Car() {
        brand = "Unknown";
        year = 2000;
    }

    void show() {
        cout << brand << " " << year << endl;
    }
};

int main() {
    Car c;        // Car::Car() runs here
    c.show();
}
```

`Car c;` does not just reserve memory: the compiler inserts a call to
the constructor. In this binary there are two constructor symbols,
`__ZN3CarC1Ev` (complete object) and `__ZN3CarC2Ev` (base object);
`C1` calls `C2`. Both names encode the class and `C1`/`C2`.

The constructor writes `brand` and `year` into the object:

```
0x10000061c  add   x1, x1, #0x4cc   ; "Unknown"
0x100000620  bl    ...string::operator=
0x10000062c  mov   w8, #0x7d0       ; 2000
0x100000630  str   w8, [x0, #0x18]  ; this->year
```

`0x7d0` is 2000. Changing that immediate changes every default-created
`Car`.

---

## Part B — Build and Run

Use `book/examples/ch91/constructors.cpp`:

```cpp
Car() {
    brand = "Unknown";
    year = 2000;
}

void show() {
    cout << brand << " " << year << endl;
}

int main() {
    Car c;
    c.show();
    return 0;
}
```

Build and run:

```sh
cd book/examples/ch91
clang++ -g -O0 -o constructors constructors.cpp
./constructors
```

Output:

```
Unknown 2000
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch91
lldb ./constructors
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
```

The first stop is `main` entry. Continue to the line breakpoint:

```
(lldb) breakpoint set --file constructors.cpp --line 21
Breakpoint 2: where = constructors`main + 32 at constructors.cpp:21:7, address = 0x0000000100000508
(lldb) continue
```

The constructor has already produced a valid object:

```
(lldb) frame variable c
```

```
(Car) c = (brand = "Unknown", year = 2000)
```

### Disassemble

```
(lldb) disassemble --name main
```

The constructor call:

```
0x1000004f8  add   x0, sp, #0x18   ; address of c
0x100000500  bl    0x10000054c    ; Car::Car()
0x100000508  bl    0x100001350    ; Car::show()
```

### Change a member at runtime

```
(lldb) expression c.year = 2026
(lldb) continue
```

Output:

```
Unknown 2026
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
2. Directory `~/book`, name `ch91`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch91/constructors`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `constructors`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find the constructor

1. **Window → Defined Strings** → filter `Unknown`.
2. Follow the reference into `Car::Car()` (`0x1000005f8`).
3. The actual body is `__ZN3CarC2Ev`; `C1` is a thin wrapper.

### Step 6: Patch the default year `2000` to `2026`

1. Press `G` → `0x10000062c`.
2. Right-click `mov w8, #0x7d0`.
3. **Patch Instruction** → `mov w8, #0x7ea`.
4. Press Enter.

The Python equivalent:

```python
data[0x62c:0x630] = bytes.fromhex("48fd8052")   # mov w8, #0x7ea
```

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch91/constructors-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch91
chmod +x constructors-patched
codesign --remove-signature constructors-patched
codesign -s - constructors-patched
xattr -d com.apple.quarantine constructors-patched 2>/dev/null
./constructors-patched
```

Output:

```
Unknown 2026
```

---

## Key takeaways

- Constructors run automatically at object creation.
- `C1` and `C2` are complete-object and base-object constructor variants.
- Field initialisation appears as immediate stores from the constructor.
- One constructor patch affects every object it creates.

---

## Exercises

1. Patch `brand` to a longer default name.
2. Break on `Car::Car()` and inspect `x0`.
3. Add a constructor parameter and watch the calling convention change.
4. Why does `C1` simply call `C2`?

---

**Next:** [Chapter 92 — C++ Constructors: Constructor Overloading](chapter-92-cpp-constructor-overloading.md)
