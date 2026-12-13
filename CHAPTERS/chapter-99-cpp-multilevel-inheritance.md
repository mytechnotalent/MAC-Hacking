# Chapter 99 — C++ Inheritance: Multilevel Inheritance

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_inheritance_multilevel.asp> (Multilevel Inheritance)
>
> **Learning objectives**
> - Build a three-level class hierarchy.
> - See nested base subobjects in memory.
> - Follow inherited calls through the chain.
> - Patch a grandchild method's string in Ghidra and re-sign.

---

## Part A — The Lesson

A class can derive from a derived class:

```cpp
class Animal {
public:
    int age = 3;
    void eat() { cout << "Animal eats" << endl; }
};

class Dog : public Animal {
public:
    void bark() { cout << "Dog barks" << endl; }
};

class Puppy : public Dog {
public:
    void play() { cout << "Puppy plays" << endl; }
};
```

`Puppy` inherits from `Dog`, which inherits from `Animal`. The object
layout nests the bases:

```
Puppy object
  +0x00  Animal::age
```

There is only one copy of `age`, and `p.age` works at any level. The
constructor chain runs `Animal`, then `Dog`, then `Puppy`.

Method calls remain direct because nothing is virtual. `p.eat()`,
`p.bark()`, and `p.play()` each become a `bl` to the function that
defines the method. In a debugger the nesting is explicit, which makes
multilevel layouts easy to read.

---

## Part B — Build and Run

Use `book/examples/ch99/multilevel.cpp`:

```cpp
int main() {
    Puppy p;
    cout << "Age: " << p.age << endl;
    p.eat();
    p.bark();
    p.play();
    return 0;
}
```

Build and run:

```sh
cd book/examples/ch99
clang++ -g -O0 -o multilevel multilevel.cpp
./multilevel
```

Output:

```
Age: 3
Animal eats
Dog barks
Puppy plays
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch99
lldb ./multilevel
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
```

The first stop is `main` entry. Continue to the line breakpoint:

```
(lldb) breakpoint set --file multilevel.cpp --line 29
Breakpoint 2: where = multilevel`main + 36 at multilevel.cpp:29:10, address = 0x000000010000050c
(lldb) continue
(lldb) frame variable p
```

```
(Puppy) p = {
  Dog = {
    Animal = (age = 3)
  }
}
```

### Disassemble

```
(lldb) disassemble --name main
```

```
0x100000508  bl    0x10000055c    ; Puppy::Puppy()
0x100000520  ldur  w1, [x29, #-0x8] ; inherited age
0x100000538  bl    0x100001104    ; Animal::eat()
0x100000540  bl    0x100001110    ; Dog::bark()
0x100000548  bl    0x10000111c    ; Puppy::play()
```

The inherited field is initialised in the root class:

```
0x10000075c  Animal::Animal():
0x100000768  mov   w8, #0x3
0x10000076c  str   w8, [x0]
```

### Change the inherited field at runtime

```
(lldb) expression p.age = 7
(lldb) continue
```

Output:

```
Age: 7
Animal eats
Dog barks
Puppy plays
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
2. Directory `~/book`, name `ch99`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch99/multilevel`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `multilevel`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `Puppy::play()`

1. **Window → Defined Strings** → filter `Puppy plays`.
2. Follow the reference to `Puppy::play()` (`0x1000006c8`).
3. The grandparent field is written in `Animal::Animal()` (`0x10000075c`).

### Step 6: Patch `"Puppy plays"` to `"Puppy rests"`

1. Press `G` → `0x100001270`.
2. Select the eleven bytes of `Puppy plays`.
3. Right-click → **Patch Data…**.
4. Set the length to 11 and type `Puppy rests` in the **Ascii** field.
5. Click **OK**.

The Python equivalent:

```python
data[0x1270:0x127b] = b"Puppy rests"   # was b"Puppy plays"
```

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch99/multilevel-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch99
chmod +x multilevel-patched
codesign --remove-signature multilevel-patched
codesign -s - multilevel-patched
xattr -d com.apple.quarantine multilevel-patched 2>/dev/null
./multilevel-patched
```

Output:

```
Age: 3
Animal eats
Dog barks
Puppy rests
```

---

## Key takeaways

- Multilevel inheritance produces nested base subobjects.
- The root's attributes exist once, at offset zero in this layout.
- Every inherited method is still a direct call.
- Constructor order is root to leaf; destruction is the reverse.

---

## Exercises

1. Add a `Puppy::sleep()` method and find its symbol.
2. Add a field to `Dog` and see where it lands.
3. Make `Animal::eat()` virtual and watch all levels.
4. What is the size of `Puppy` here, and why?

---

**Next:** [Chapter 100 — C++ Inheritance: Multiple Inheritance](chapter-100-cpp-multiple-inheritance.md)
