# Chapter 98 — C++ Inheritance: Inheritance

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_inheritance.asp> (Inheritance)
>
> **Learning objectives**
> - Derive a class from a base class.
> - See the base subobject at offset zero.
> - Recognise inherited methods as plain calls.
> - Patch a derived method's string in Ghidra and re-sign.

---

## Part A — The Lesson

**Inheritance** lets a class reuse another class's members:

```cpp
class Animal {
public:
    int age = 3;

    void eat() {
        cout << "Eating" << endl;
    }
};

class Dog : public Animal {
public:
    void bark() {
        cout << "Woof" << endl;
    }
};

int main() {
    Dog d;
    cout << "Age: " << d.age << endl;
    d.eat();
    d.bark();
}
```

`Dog` inherits `age` and `eat()` from `Animal`. The `public` keyword is
the inheritance mode: public members stay public in `Dog`.

`Dog` is laid out with its base subobject first:

```
Dog object
  +0x00  Animal::age   (int)
```

That is why `d.age` compiles to a load from offset zero of `d`. The
constructor chain is also visible: `Dog::Dog()` calls `Animal::Animal()`
before running its own body. No vtable exists here because nothing is
virtual; `d.eat()` is a direct `bl` to `Animal::eat()`.

---

## Part B — Build and Run

Use `book/examples/ch98/inheritance.cpp`:

```cpp
Dog d;
cout << "Age: " << d.age << endl;
d.eat();
d.bark();
```

Build and run:

```sh
cd book/examples/ch98
clang++ -g -O0 -o inheritance inheritance.cpp
./inheritance
```

Output:

```
Age: 3
Eating
Woof
```

Symbols:

```sh
nm -nm inheritance | grep -E 'Animal|Dog|main'
```

```
00000001000004e8 (__TEXT,__text) external _main
0000000100000554 (__TEXT,__text) non-external (was a private external) __ZN3DogC1Ev
0000000100000648 (__TEXT,__text) weak external __ZN6Animal3eatEv
0000000100000684 (__TEXT,__text) weak external __ZN3Dog4barkEv
00000001000006ec (__TEXT,__text) non-external (was a private external) __ZN6AnimalC2Ev
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch98
lldb ./inheritance
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
```

The first stop is `main` entry. Continue to the line breakpoint:

```
(lldb) breakpoint set --file inheritance.cpp --line 22
Breakpoint 2: where = inheritance`main + 36 at inheritance.cpp:22:10, address = 0x000000010000050c
(lldb) continue
```

LLDB shows the base subobject inside the derived object:

```
(lldb) frame variable d
```

```
(Dog) d = {
  Animal = (age = 3)
}
```

### Disassemble

```
(lldb) disassemble --name main
```

```
0x100000508  bl    0x100000554    ; Dog::Dog()
0x100000520  ldur  w1, [x29, #-0x8] ; d.age at offset 0
0x100000538  bl    0x100001094    ; Animal::eat()
0x100000540  bl    0x1000010a0    ; Dog::bark()
```

The base constructor sets the inherited field:

```
0x1000006ec  Animal::Animal():
0x1000006f4  ldr   x0, [sp, #0x8]
0x1000006f8  mov   w8, #0x3
0x1000006fc  str   w8, [x0]
```

### Change the inherited field at runtime

```
(lldb) expression d.age = 7
(lldb) continue
```

Output:

```
Age: 7
Eating
Woof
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
2. Directory `~/book`, name `ch98`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch98/inheritance`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `inheritance`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `Dog::bark()`

1. **Window → Defined Strings** → filter `Woof`.
2. Follow the reference to `Dog::bark()` (`0x100000684`).
3. `main` calls `Animal::eat()` and `Dog::bark()` directly.

### Step 6: Patch `"Woof"` to `"Meow"`

1. Press `G` → `0x1000011e5`.
2. Select the four bytes `57 6f 6f 66` (`Woof`).
3. Right-click → **Patch Data…**.
4. Set the length to 4 and type `Meow` in the **Ascii** field.
5. Click **OK**.

The Python equivalent:

```python
data[0x11e5:0x11e9] = b"Meow"   # was b"Woof"
```

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch98/inheritance-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch98
chmod +x inheritance-patched
codesign --remove-signature inheritance-patched
codesign -s - inheritance-patched
xattr -d com.apple.quarantine inheritance-patched 2>/dev/null
./inheritance-patched
```

Output:

```
Age: 3
Eating
Meow
```

---

## Key takeaways

- A derived object contains its base subobject, usually at offset zero.
- Inherited attributes are plain fields at fixed offsets.
- Non-virtual inherited methods are direct calls.
- Constructors run base-first.

---

## Exercises

1. Add a `string name` to `Dog` and find its offset.
2. Make `eat()` virtual and compare the call site.
3. Patch `age` in `Animal::Animal()`.
4. Why is `d.age` a load from offset 0?

---

**Next:** [Chapter 99 — C++ Inheritance: Multilevel Inheritance](chapter-99-cpp-multilevel-inheritance.md)
