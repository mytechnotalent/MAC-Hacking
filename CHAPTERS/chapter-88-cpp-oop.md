# Chapter 88 — C++ OOP

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_oop.asp>
>
> **Learning objectives**
> - Explain what object-oriented programming (OOP) is.
> - See a class as a blueprint and an object as an instance.
> - Recognise attributes and methods in source and in a binary.
> - Patch an object's data in Ghidra and re-sign.

---

## Part A — The Lesson

Object-oriented programming groups data and the functions that work on
that data into one unit: a **class**.

```cpp
class Player {
public:
    string name;
    int score;

    void show() {
        cout << name << " scored " << score << endl;
    }
};
```

- `Player` is the **class** (the blueprint).
- `name` and `score` are **attributes** (data members).
- `show()` is a **method** (member function).

An **object** is one instance of the class:

```cpp
Player p;
p.name = "Ada";
p.score = 42;
p.show();
```

The dot operator accesses attributes and calls methods.

OOP rests on four ideas:

| Idea | Meaning |
|---|---|
| Encapsulation | Keep data and the code that guards it together. |
| Inheritance | Build a new class from an existing one. |
| Polymorphism | One interface, several implementations. |
| Abstraction | Expose what matters, hide the details. |

At the machine level an object is just a block of memory holding its
attributes. Methods are ordinary functions that receive a hidden first
argument: the address of the object. In this chapter `show()` is the
mangled symbol `__ZN6Player4showEv`.

---

## Part B — Build and Run

Use `book/examples/ch88/oop.cpp`:

```cpp
class Player {
public:
    string name;
    int score;

    void show() {
        cout << name << " scored " << score << endl;
    }
};

int main() {
    Player p;
    p.name = "Ada";
    p.score = 42;
    p.show();
    cout << "Objects: 1" << endl;
    return 0;
}
```

Build and run:

```sh
cd book/examples/ch88
clang++ -g -O0 -o oop oop.cpp
./oop
```

Output:

```
Ada scored 42
Objects: 1
```

The method exists as its own symbol:

```sh
nm -nm oop | grep Player
```

```
0000000100000598 (__TEXT,__text) non-external (was a private external) __ZN6PlayerC1Ev
00000001000005f0 (__TEXT,__text) weak external __ZN6Player4showEv
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch88
lldb ./oop
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
```

The first stop is `main` entry. Continue to the line breakpoint:

```
(lldb) breakpoint set --file oop.cpp --line 18
Breakpoint 2: where = oop`main + 60 at oop.cpp:18:7, address = 0x0000000100000524
(lldb) continue
```

```
...
-> 18  	    p.show();
```

Inspect the object:

```
(lldb) frame variable p
```

```
(Player) p = (name = "Ada", score = 42)
```

### Disassemble

```
(lldb) disassemble --name main
```

Key instructions:

```
0x100000504  ldr   x0, [sp, #0x10]
0x10000051c  mov   w8, #0x2a        ; score = 42
0x100000520  str   w8, [sp, #0x40]
0x100000524  bl    0x10000135c      ; Player::show()
```

`x0` holds the address of `p`; the method is a normal `bl`.

### Change a member at runtime

```
(lldb) expression p.score = 99
(lldb) continue
```

Output:

```
Ada scored 99
Objects: 1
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
2. Directory `~/book`, name `ch88`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch88/oop`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `oop`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `scored`.
2. Follow the reference to `main`, or press `G` → `0x1000004e8`.

### Step 6: Patch `score = 42` to `score = 99`

1. Press `G` → `0x10000051c`.
2. Right-click `mov w8, #0x2a`.
3. **Patch Instruction** → `mov w8, #0x63`.
4. Press Enter.

The local `patch.py` applies the identical byte edit:

```python
data[0x51c:0x520] = bytes.fromhex("680c8052")   # mov w8, #0x63
```

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch88/oop-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch88
chmod +x oop-patched
codesign --remove-signature oop-patched
codesign -s - oop-patched
xattr -d com.apple.quarantine oop-patched 2>/dev/null
./oop-patched
```

Output:

```
Ada scored 99
Objects: 1
```

---

## Key takeaways

- A class is source-level structure; an object is a block of memory.
- Methods are functions with a hidden object pointer in `x0`.
- Mangled names such as `__ZN6Player4showEv` identify methods.
- Patching a stored member changes what every method sees.
- Re-sign after patching on Apple Silicon.

---

## Exercises

1. Patch `p.name = "Ada"` to a different four-letter name.
2. Add an `int level` attribute and find where it is stored.
3. Break on `Player::show()` and inspect `x0`.
4. Why does `sizeof(Player)` include the `string` but not `show()`?

---

**Next:** [Chapter 89 — C++ Classes/Objects](chapter-89-cpp-classes-objects.md)
