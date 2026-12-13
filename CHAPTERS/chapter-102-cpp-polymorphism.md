# Chapter 102 — C++ Polymorphism: Polymorphism

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_polymorphism.asp> (Polymorphism)
>
> **Learning objectives**
> - Use a base-class pointer for a derived object.
> - See static (compile-time) binding without `virtual`.
> - Prove the call target is fixed in the instruction stream.
> - Retarget the call in Ghidra and re-sign.

---

## Part A — The Lesson

**Polymorphism** means "many forms": one interface can stand for
several concrete types. The classic setup is a base pointer:

```cpp
class Animal {
public:
    void speak() { cout << "Animal speaks" << endl; }
};

class Dog : public Animal {
public:
    void speak() { cout << "Dog barks" << endl; }
};

int main() {
    Dog d;
    Animal* a = &d;
    a->speak();   // which one?
    d.speak();
}
```

Because `Animal::speak` is **not virtual**, the compiler binds the call
statically. The declared type of `a` is `Animal*`, so the call goes to
`Animal::speak`, even though the object really is a `Dog`. The output
is therefore:

```
Animal speaks
Dog barks
```

This is early binding. It is fast and predictable, and it is exactly
what you see in the binary: two direct `bl` instructions with different
targets. There is no vtable and the object is empty.

The next chapter adds `virtual`, which changes the call into an
indirect `blr` through a vtable.

---

## Part B — Build and Run

Use `book/examples/ch102/polymorphism.cpp`:

```cpp
Dog d;
Animal* a = &d;
a->speak();
d.speak();
```

Build and run:

```sh
cd book/examples/ch102
clang++ -g -O0 -o polymorphism polymorphism.cpp
./polymorphism
```

Output:

```
Animal speaks
Dog barks
```

The two methods are separate weak symbols:

```sh
nm -nm polymorphism | grep speak
```

```
000000010000052c (__TEXT,__text) weak external __ZN6Animal5speakEv
0000000100000568 (__TEXT,__text) weak external __ZN3Dog5speakEv
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch102
lldb ./polymorphism
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
```

The first stop is `main` entry. Continue to the line breakpoint:

```
(lldb) breakpoint set --file polymorphism.cpp --line 21
Breakpoint 2: where = polymorphism`main + 36 at polymorphism.cpp:21:5, address = 0x000000010000050c
(lldb) continue
(lldb) frame variable d a
```

```
(Dog) d = {}
(Animal *) a = 0x000000016fdfe2ab
```

`a` points at a `Dog`, but its static type is `Animal*`.

### Disassemble

```
(lldb) disassemble --name main
```

```
0x10000050c  ldr   x0, [sp, #0x10] ; a
0x100000510  bl    0x100000fec    ; Animal::speak()
0x100000514  ldr   x0, [sp]       ; &d
0x100000518  bl    0x100000ff8    ; Dog::speak()
```

There is no load of a vptr. The first call is fixed to
`Animal::speak` by the compiler.

### Call the derived method explicitly

```
(lldb) expression d.speak()
```

```
Dog barks
```

```
(lldb) continue
```

Output:

```
Animal speaks
Dog barks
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
2. Directory `~/book`, name `ch102`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch102/polymorphism`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `polymorphism`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `Animal speaks`.
2. Follow the reference to `Animal::speak()`, then to `main`.
3. The two calls are at `0x100000510` and `0x100000518`.

### Step 6: Retarget the first call to `Dog::speak()`

1. Press `G` → `0x100000510`.
2. Right-click `bl 0x100000fec`.
3. **Patch Instruction** → `bl 0x100000ff8`.
4. Press Enter.

The Python equivalent:

```python
data[0x510:0x514] = bytes.fromhex("ba020094")   # bl 0x100000ff8
```

The displacement is `(0x100000ff8 - 0x100000510) / 4 = 0x2ba`, which
replaces the old `0x2b7`.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch102/polymorphism-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch102
chmod +x polymorphism-patched
codesign --remove-signature polymorphism-patched
codesign -s - polymorphism-patched
xattr -d com.apple.quarantine polymorphism-patched 2>/dev/null
./polymorphism-patched
```

Output:

```
Dog barks
Dog barks
```

---

## Key takeaways

- Without `virtual`, calls bind to the declared type at compile time.
- Polymorphism at runtime requires indirection; early binding has none.
- Two `bl` instructions can be retargeted independently.
- An `Animal*` pointing at a `Dog` does not change the call target.

---

## Exercises

1. Change the second call's target to `Animal::speak`.
2. Predict the output if `a` pointed at an `Animal`.
3. Add a `Cat` class and observe the call sites.
4. Why does `sizeof(Dog)` equal `sizeof(Animal)` here?

---

**Next:** [Chapter 103 — C++ Polymorphism: Virtual Functions](chapter-103-cpp-virtual-functions.md)
