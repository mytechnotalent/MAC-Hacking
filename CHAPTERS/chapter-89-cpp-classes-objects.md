# Chapter 89 — C++ Classes/Objects

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_classes.asp> (Classes/Objects)
>
> **Learning objectives**
> - Create a class and multiple objects from it.
> - See that each object gets its own copy of the attributes.
> - Find an object's fields at fixed offsets.
> - Patch one object's year in Ghidra and re-sign.

---

## Part A — The Lesson

A class is a user-defined type. Each object built from it has its own
attributes:

```cpp
class Car {
public:
    string brand;
    string model;
    int year;
};

int main() {
    Car c1;
    c1.brand = "BMW";
    c1.model = "X5";
    c1.year = 1999;

    Car c2;
    c2.brand = "Ford";
    c2.model = "Mustang";
    c2.year = 1969;
}
```

`c1` and `c2` are independent objects. Changing `c2.year` leaves
`c1.year` alone.

With `-O0`, clang lays the members out in declaration order:

| Offset | Member |
|---|---|
| `+0x00` | `string brand` (24 bytes) |
| `+0x18` | `string model` (24 bytes) |
| `+0x30` | `int year` |

The exact offsets appear in the disassembly as
`str w8, [x0, #0x30]` and friends. In this chapter the two objects live
on the stack, and `year` for `c2` is written by
`mov w8, #0x7b1` / `str w8, [sp, #0x98]`.

A string is not stored inline. libc++'s `std::string` keeps a pointer,
a size, and a small buffer; small strings may live inside the 24 bytes.
That is why `frame variable` can print `brand = "BMW"` even though the
bytes are not simply `42 4d 57` at offset zero.

---

## Part B — Build and Run

Use `book/examples/ch89/classes_objects.cpp`:

```cpp
Car c1;
c1.brand = "BMW";
c1.model = "X5";
c1.year = 1999;

Car c2;
c2.brand = "Ford";
c2.model = "Mustang";
c2.year = 1969;

cout << c1.year << " " << c1.brand << " " << c1.model << endl;
cout << c2.year << " " << c2.brand << " " << c2.model << endl;
```

Build and run:

```sh
cd book/examples/ch89
clang++ -g -O0 -o classes_objects classes_objects.cpp
./classes_objects
```

Output:

```
1999 BMW X5
1969 Ford Mustang
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch89
lldb ./classes_objects
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
```

The first stop is `main` entry. Continue to the line breakpoint:

```
(lldb) breakpoint set --file classes_objects.cpp --line 22
Breakpoint 2: where = classes_objects`main + 148 at classes_objects.cpp:22:16, address = 0x000000010000057c
(lldb) continue
```

Both objects are fully initialised at this point:

```
(lldb) frame variable c1 c2
```

```
(Car) c1 = (brand = "BMW", model = "X5", year = 1999)
(Car) c2 = (brand = "Ford", model = "Mustang", year = 1969)
```

### Disassemble

```
(lldb) disassemble --name main
```

The two year assignments:

```
0x100000534  mov   w8, #0x7cf      ; 1999
0x100000538  stur  w8, [x29, #-0x20]
...
0x100000574  mov   w8, #0x7b1      ; 1969
0x100000578  str   w8, [sp, #0x98]
```

`0x7cf` is 1999 and `0x7b1` is 1969. Only `c2` is patched in this
chapter, so `c1` keeps its value.

### Change a member at runtime

```
(lldb) expression c2.year = 2026
(lldb) continue
```

Output:

```
1999 BMW X5
2026 Ford Mustang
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
2. Directory `~/book`, name `ch89`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch89/classes_objects`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `classes_objects`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `Mustang`.
2. Follow the reference to `main`.

### Step 6: Patch `c2.year = 1969` to `2026`

1. Press `G` → `0x100000574`.
2. Right-click `mov w8, #0x7b1`.
3. **Patch Instruction** → `mov w8, #0x7ea`.
4. Press Enter.

The Python equivalent:

```python
data[0x574:0x578] = bytes.fromhex("48fd8052")   # mov w8, #0x7ea
```

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch89/classes_objects-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch89
chmod +x classes_objects-patched
codesign --remove-signature classes_objects-patched
codesign -s - classes_objects-patched
xattr -d com.apple.quarantine classes_objects-patched 2>/dev/null
./classes_objects-patched
```

Output:

```
1999 BMW X5
2026 Ford Mustang
```

---

## Key takeaways

- Every object has its own copy of the non-static attributes.
- Member offsets follow declaration order, with alignment padding.
- A `std::string` member is a 24-byte descriptor, not raw text.
- Patching one object's immediate constant leaves sibling objects alone.

---

## Exercises

1. Patch `c1.year` to `2026` as well.
2. Add a `double price` member and find its offset.
3. Break before the assignments and watch the stack slots change.
4. Why are both `year` writes immediate `mov`s rather than memory copies?

---

**Next:** [Chapter 90 — C++ Class Methods](chapter-90-cpp-class-methods.md)
