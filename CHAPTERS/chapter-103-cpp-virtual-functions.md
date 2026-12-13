# Chapter 103 — C++ Polymorphism: Virtual Functions

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_polymorphism_virtual.asp> (Virtual Functions)
>
> **Learning objectives**
> - Declare a `virtual` method and override it.
> - Find the vptr and the vtable in the binary.
> - See an indirect `blr` call through a vtable slot.
> - Patch a vtable entry in Ghidra and re-sign.

---

## Part A — The Lesson

Marking a method `virtual` tells the compiler to choose the
implementation from the **object**, not from the pointer type:

```cpp
class Animal {
public:
    virtual void speak() {
        cout << "Animal speaks" << endl;
    }
    virtual ~Animal() {}
};

class Dog : public Animal {
public:
    void speak() override {
        cout << "Dog barks" << endl;
    }
};

int main() {
    Dog d;
    Animal* a = &d;
    a->speak();      // Dog::speak
}
```

Now `a->speak()` prints `Dog barks`. The mechanism is a **vtable**:

1. Every polymorphic object starts with a hidden pointer, the **vptr**.
2. The vptr points at the class's vtable (here `__ZTV3Dog + 0x10`).
3. A virtual call loads the vptr, loads slot 0, and does `blr x8`.

The object layout is:

```
Dog object (8 bytes)
  +0x00  vptr -> __ZTV3Dog + 0x10
```

The vtable is in `__DATA_CONST`:

```
0x100004000  0x0000000000000000   ; offset-to-top
0x100004008  0x0010000000004028   ; &__ZTI3Dog (RTTI)
0x100004010  0x00100000000006b4   ; Dog::speak
0x100004018  0x0010000000000628   ; Dog::~Dog (D1)
0x100004020  0x00100000000006f0   ; Dog::~Dog (D0)
```

`__ZTI3Dog` is the type_info record, and `__ZTS3Dog` is the type name
string. Together they implement RTTI (`typeid`, `dynamic_cast`).

The two destructor slots are the complete-object (`D1`) and deleting
(`D0`) variants.

---

## Part B — Build and Run

Use `book/examples/ch103/virtual_functions.cpp`:

```cpp
Dog d;
Animal* a = &d;
a->speak();
```

Build and run:

```sh
cd book/examples/ch103
clang++ -g -O0 -o virtual_functions virtual_functions.cpp
./virtual_functions
```

Output:

```
Dog barks
```

The vtable and RTTI symbols:

```sh
nm -nm virtual_functions | grep -E 'ZTV|ZTI|ZTS|speak'
```

```
00000001000006b4 (__TEXT,__text) non-external (was a private external) __ZN3Dog5speakEv
0000000100000720 (__TEXT,__text) non-external (was a private external) __ZN6Animal5speakEv
0000000100001384 (__TEXT,__const) non-external (was a private external) __ZTS3Dog
0000000100001389 (__TEXT,__const) non-external (was a private external) __ZTS6Animal
0000000100004000 (__DATA_CONST,__const) non-external (was a private external) __ZTV3Dog
0000000100004028 (__DATA_CONST,__const) non-external (was a private external) __ZTI3Dog
0000000100004050 (__DATA_CONST,__const) non-external (was a private external) __ZTV6Animal
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch103
lldb ./virtual_functions
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
```

The first stop is `main` entry. Continue to the line breakpoint:

```
(lldb) breakpoint set --file virtual_functions.cpp --line 23
Breakpoint 2: where = virtual_functions`main + 36 at virtual_functions.cpp:23:5, address = 0x00000001000005ac
(lldb) continue
(lldb) frame variable d a
```

```
(Dog) d = {}
(Dog *) a = 0x000000016fdfe2b0
```

Read the first word of the object - the vptr:

```
(lldb) memory read --size 8 --format x --count 1 &d
```

```
0x16fdfe2b0: 0x0000000100004010
```

That is `__ZTV3Dog + 0x10`, the first virtual-function slot.

### Disassemble

```
(lldb) disassemble --name main
```

```
0x1000005a0  bl    0x1000005fc    ; Dog::Dog()
0x1000005ac  ldr   x0, [sp, #0x18] ; a
0x1000005b0  ldr   x8, [x0]        ; vptr
0x1000005b4  ldr   x8, [x8]        ; slot 0: speak
0x1000005b8  blr   x8
```

The constructors install the vptr:

```
0x10000066c  bl    0x100000690    ; Animal::Animal()
0x100000674  adrp  x8, 4 ; 0x100004000
0x100000678  add   x8, x8, #0x0
0x10000067c  add   x8, x8, #0x10
0x100000680  str   x8, [x0]        ; vptr = __ZTV3Dog + 0x10
```

### Prove the dispatch is virtual

```
(lldb) expression a->speak()
```

```
Dog barks
```

```
(lldb) continue
```

Output:

```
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
2. Directory `~/book`, name `ch103`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch103/virtual_functions`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `virtual_functions`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find the vtable

1. **Window → Symbol Tree → Labels** → `__ZTV3Dog`.
2. Double-click it; the listing shows the RTTI pointer at `+0x08`
   and `Dog::speak` at `+0x10`.
3. `0x1000006b4` is `Dog::speak`; `0x100000720` is `Animal::speak`.

### Step 6: Point the vtable slot at `Animal::speak`

1. Press `G` → `0x100004010`.
2. Right-click the 8-byte value `0x00100000000006b4`.
3. **Patch Data…** → enter `0x0010000000000720`.
4. Click **OK**.

The Python equivalent:

```python
data[0x4010:0x4018] = (0x0010000000000720).to_bytes(8, "little")
```

The high bits are the Mach-O chained-fixup encoding; keep them and
change only the target.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch103/virtual_functions-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch103
chmod +x virtual_functions-patched
codesign --remove-signature virtual_functions-patched
codesign -s - virtual_functions-patched
xattr -d com.apple.quarantine virtual_functions-patched 2>/dev/null
./virtual_functions-patched
```

Output:

```
Animal speaks
```

---

## Key takeaways

- `virtual` adds a vptr at offset zero and a vtable.
- A virtual call is `ldr vptr` / `ldr slot` / `blr`.
- The vtable holds RTTI, method slots, and destructor variants.
- Patching a vtable slot changes dispatch without touching `main`.

---

## Exercises

1. Patch slot 1 (the destructor) and observe the crash.
2. Add a second virtual method and find its slot index.
3. Dump `__ZTI3Dog` and locate the type name pointer.
4. Why does the vptr point at `vtable + 0x10` rather than the start?

---

**Next:** [Chapter 104 — C++ Polymorphism: Abstract Classes](chapter-104-cpp-abstract-classes.md)
