# Chapter 65 — C++ Structures

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_structs.asp>
>
> **Learning objectives**
> - Define a `struct` with several members.
> - Create a struct variable and assign to its members.
> - See member offsets in the stack frame.
> - Patch a member value in Ghidra and re-sign.

---

## Part A — The Lesson

A structure groups related variables under one type:

```cpp
struct Car {
    string brand;
    int year;
};
```

`Car` now has two members. A variable of that type contains both:

```cpp
Car myCar;
myCar.brand = "BMW";
myCar.year = 1999;
```

Access uses the dot operator. Each object gets its own copy of the members;
changing `myCar.year` does not affect any other `Car`.

The compiler assigns each member a fixed offset. On macOS arm64 with
libc++, `std::string` is 24 bytes, so `brand` lives at offset `0` and
`year` at offset `24` (`0x18`). Adding a member changes the layout, so
offsets are part of the ABI, not of the source syntax.

A struct with a `std::string` member is not trivial. The compiler generates
a default constructor to build the string and a destructor to release it.
In the disassembly you see calls to `Car::Car()` and `Car::~Car()` around
the body of `main`. The integer member is just a store at a fixed offset:

```
mov   w8, #0x7cf        ; 1999
stur  w8, [x29, #-0x10] ; myCar.year
```

`0x7cf` is 1999, and the store lands 24 bytes after the string member's
base. That immediate is our patch target.

---

## Part B — Build and Run

Use `book/examples/ch65/structures.cpp`:

```cpp
struct Car {
    string brand;
    int year;
};

int main() {
    Car myCar;
    myCar.brand = "BMW";
    myCar.year = 1999;
    cout << myCar.brand << " " << myCar.year << endl;
    return 0;
}
```

Build and run:

```sh
cd book/examples/ch65
clang++ -g -O0 -o structures structures.cpp
./structures
```

Output:

```
BMW 1999
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch65
lldb ./structures
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) next
(lldb) next
(lldb) next
(lldb) frame variable
(lldb) disassemble --name main
```

After the three assignments:

```
(Car) myCar = (brand = "BMW", year = 1999)
```

The relevant instructions:

```
0x1000004f8 <+16>:  sub    x0, x29, #0x28
0x100000500 <+24>:  bl     0x1000005b4 ; Car::Car
0x10000050c <+36>:  add    x1, x1, #0x488 ; "BMW"
0x10000051c <+52>:  mov    w8, #0x7cf
0x100000520 <+56>:  stur   w8, [x29, #-0x10]
0x100000554 <+108>: ldur   w1, [x29, #-0x10]
0x100000580 <+152>: bl     0x100000720 ; Car::~Car
```

The object base is `x29 - 0x28`. The year is stored at `x29 - 0x10`, which
is `0x18` bytes into the object, exactly after the 24-byte string.

### Inspect the members

```
(lldb) frame variable myCar
(Car) myCar = (brand = "BMW", year = 1999)
(lldb) memory read --format d --size 4 --count 1 &myCar.year
0x16fdfe2a8: 1999
```

### Change the year at runtime

```
(lldb) expression myCar.year = 2026
(lldb) continue
```

Output:

```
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
2. Directory `~/book`, name `ch65`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch65/structures`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `structures`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

```sh
nm -n structures | grep _main
```

```
00000001000004e8 T _main
```

In Ghidra, **Window → Defined Strings** → filter `BMW` and follow the
reference to `main`. You land near the `Car::Car()` call and the `"BMW"`
assignment.

### Step 6: Patch the year from 1999 to 2026

1. Press `G` → `0x10000051c`.
2. Right-click `mov w8, #0x7cf`.
3. **Patch Instruction** → `mov w8, #0x7ea`.
4. Press Enter.

`0x7cf` is 1999; `0x7ea` is 2026. The bytes change from `e8 f9 80 52`
to `48 fd 80 52`. The file offset is `0x51c`.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch65/structures-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch65
chmod +x structures-patched
codesign --remove-signature structures-patched
codesign -s - structures-patched
xattr -d com.apple.quarantine structures-patched 2>/dev/null
./structures-patched
```

Output:

```
BMW 2026
```

---

## Key takeaways

- A struct lays out members at fixed offsets in one object.
- `std::string` is 24 bytes here, so the `int` member starts at `0x18`.
- A struct with a string gets generated constructor and destructor calls.
- Member assignment is an ordinary store at `base + offset`.
- Patching the integer immediate changes the printed year.

---

## Exercises

1. Add a `double price` member. What is the new size and alignment?
2. Patch the year to `1886` (`0x75e`). What bytes do you expect?
3. Change `"BMW"` to another three-letter string in the same pool. Does the
   output length change?
4. Why does `frame variable myCar` show the members by name?

---

**Next:** [Chapter 66 — C++ Enums](chapter-66-cpp-enums.md)
