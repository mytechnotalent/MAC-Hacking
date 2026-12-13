# Chapter 100 — C++ Inheritance: Multiple Inheritance

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_inheritance_multiple.asp> (Multiple Inheritance)
>
> **Learning objectives**
> - Derive one class from two base classes.
> - See how the bases are laid out in one object.
> - Resolve which base provides a name.
> - Patch a base method's string in Ghidra and re-sign.

---

## Part A — The Lesson

C++ allows a class to inherit from more than one base:

```cpp
class Swimmer {
public:
    void swim() { cout << "Swimming" << endl; }
};

class Flyer {
public:
    int wings = 2;
    void fly() { cout << "Flying" << endl; }
};

class Duck : public Swimmer, public Flyer {
public:
    void quack() { cout << "Quack" << endl; }
};

int main() {
    Duck d;
    cout << "Wings: " << d.wings << endl;
    d.swim();
    d.fly();
    d.quack();
}
```

`Duck` gets both interfaces. If two bases had a member with the same
name, `d.name` would be ambiguous and you would qualify it as
`d.Swimmer::name`.

The bases are laid out in declaration order. `Swimmer` has no data, so
the empty-base optimisation gives it no storage here; `Flyer::wings`
lands at offset 0. With two non-empty bases you would see one base at
offset 0 and the next at a rounded-up offset, and a `Duck*` converted
to `Flyer*` could need a pointer adjustment. Watch for `add x0, x0,
#0x8`-style adjustments in larger programs.

`d.fly()` calls `Flyer::fly` directly - no vtable is involved because
none of these methods is virtual.

---

## Part B — Build and Run

Use `book/examples/ch100/multiple.cpp`:

```cpp
Duck d;
cout << "Wings: " << d.wings << endl;
d.swim();
d.fly();
d.quack();
```

Build and run:

```sh
cd book/examples/ch100
clang++ -g -O0 -o multiple multiple.cpp
./multiple
```

Output:

```
Wings: 2
Swimming
Flying
Quack
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch100
lldb ./multiple
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
```

The first stop is `main` entry. Continue to the line breakpoint:

```
(lldb) breakpoint set --file multiple.cpp --line 29
Breakpoint 2: where = multiple`main + 36 at multiple.cpp:29:10, address = 0x000000010000050c
(lldb) continue
```

LLDB prints the base that contributes data:

```
(lldb) frame variable d
```

```
(Duck) d = {
  Flyer = (wings = 2)
}
```

### Disassemble

```
(lldb) disassemble --name main
```

```
0x100000508  bl    0x10000055c    ; Duck::Duck()
0x100000520  ldur  w1, [x29, #-0x8] ; wings at offset 0
0x100000538  bl    0x1000010d8    ; Swimmer::swim()
0x100000540  bl    0x1000010e4    ; Flyer::fly()
0x100000548  bl    0x1000010f0    ; Duck::quack()
```

The `Flyer` constructor sets the field:

```
0x100000730  Flyer::Flyer():
0x10000073c  mov   w8, #0x2
0x100000740  str   w8, [x0]
```

### Change an inherited field at runtime

```
(lldb) expression d.wings = 4
(lldb) continue
```

Output:

```
Wings: 4
Swimming
Flying
Quack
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
2. Directory `~/book`, name `ch100`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch100/multiple`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `multiple`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `Flyer::fly()`

1. **Window → Defined Strings** → filter `Flying`.
2. Follow the reference to `Flyer::fly()` (`0x10000068c`).
3. `main` also calls `Swimmer::swim()` and `Duck::quack()`.

### Step 6: Patch `"Flying"` to `"Diving"`

1. Press `G` → `0x100001239`.
2. Select the six bytes `46 6c 79 69 6e 67` (`Flying`).
3. Right-click → **Patch Data…**.
4. Set the length to 6 and type `Diving` in the **Ascii** field.
5. Click **OK**.

The Python equivalent:

```python
data[0x1239:0x123f] = b"Diving"   # was b"Flying"
```

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch100/multiple-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch100
chmod +x multiple-patched
codesign --remove-signature multiple-patched
codesign -s - multiple-patched
xattr -d com.apple.quarantine multiple-patched 2>/dev/null
./multiple-patched
```

Output:

```
Wings: 2
Swimming
Diving
Quack
```

---

## Key takeaways

- Multiple inheritance concatenates base subobjects.
- Empty bases can be optimised away, changing apparent offsets.
- Ambiguous names require explicit qualification.
- Base methods are still ordinary direct calls when non-virtual.

---

## Exercises

1. Give `Swimmer` an `int fins` field and find both offsets.
2. Add a name conflict and resolve it with `Duck::`.
3. Make both bases polymorphic and inspect both vptrs.
4. Why is no pointer adjustment needed for `swim()` here?

---

**Next:** [Chapter 101 — C++ Inheritance: Access Specifiers](chapter-101-cpp-inheritance-access.md)
