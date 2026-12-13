# Chapter 97 — C++ Friend Functions

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_friend_functions.asp>
>
> **Learning objectives**
> - Declare a `friend` function that can read private members.
> - See a friend as a free function, not a method.
> - Read the private field through the debugger.
> - Patch a private initial value in Ghidra and re-sign.

---

## Part A — The Lesson

A `friend` function is not a member, but it is allowed to access the
class's private and protected members:

```cpp
class Box {
private:
    int width;

public:
    Box() { width = 10; }

    friend void printWidth(Box b);
};

void printWidth(Box b) {
    cout << "Width: " << b.width << endl;
}
```

The `friend` declaration inside the class grants permission; the
function itself is defined at namespace scope. It receives a `Box` by
value, so the object is copied into the call.

The mangled name reflects the free function:

```
__Z10printWidth3Box
```

There is no hidden `this` because it is not a method. The argument is
passed like any other small struct: this 4-byte `Box` travels in `w0`.
`main` copies the object to the stack, reloads it into `x0`, and calls
the function:

```
0x100000618  ldr   w8, [sp, #0x8]
0x10000061c  str   w8, [sp, #0x4]
0x100000620  ldr   w8, [sp, #0x4]
0x100000624  mov   x0, x8
0x100000628  bl    __Z10printWidth3Box
```

Friendship affects compilation only. Once compiled, `printWidth` reads
`width` from the copied object like any other function.

---

## Part B — Build and Run

Use `book/examples/ch97/friend.cpp`:

```cpp
class Box {
private:
    int width;
public:
    Box() { width = 10; }
    friend void printWidth(Box b);
};

void printWidth(Box b) {
    cout << "Width: " << b.width << endl;
}

int main() {
    Box b;
    printWidth(b);
    return 0;
}
```

Build and run:

```sh
cd book/examples/ch97
clang++ -g -O0 -o friend friend.cpp
./friend
```

Output:

```
Width: 10
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch97
lldb ./friend
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
```

The first stop is `main` entry. Continue to the line breakpoint:

```
(lldb) breakpoint set --file friend.cpp --line 22
Breakpoint 2: where = friend`main + 32 at friend.cpp:22:16, address = 0x0000000100000618
(lldb) continue
(lldb) frame variable b
```

```
(Box) b = (width = 10)
```

### Disassemble

```
(lldb) disassemble --name main
```

```
0x100000614  bl    0x10000063c    ; Box::Box()
0x100000618  ldr   w8, [sp, #0x8]  ; copy b
0x100000624  mov   x0, x8
0x100000628  bl    0x1000004e8    ; printWidth(Box)
```

The constructor sets the private member:

```
0x100000668  Box::Box():
0x100000670  ldr   x0, [sp, #0x8]
0x100000674  mov   w8, #0xa       ; 10
0x100000678  str   w8, [x0]
```

### Change the private field at runtime

```
(lldb) expression b.width = 77
(lldb) continue
```

Output:

```
Width: 77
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
2. Directory `~/book`, name `ch97`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch97/friend`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `friend`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `Width: `.
2. Follow the reference to `printWidth(Box)`, then to `main`.
3. The constructor is at `0x100000668`.

### Step 6: Patch `width = 10` to `77`

1. Press `G` → `0x100000674`.
2. Right-click `mov w8, #0xa`.
3. **Patch Instruction** → `mov w8, #0x4d`.
4. Press Enter.

The Python equivalent:

```python
data[0x674:0x678] = bytes.fromhex("a8098052")   # mov w8, #0x4d
```

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch97/friend-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch97
chmod +x friend-patched
codesign --remove-signature friend-patched
codesign -s - friend-patched
xattr -d com.apple.quarantine friend-patched 2>/dev/null
./friend-patched
```

Output:

```
Width: 77
```

---

## Key takeaways

- A friend is a free function with access to private members.
- Its symbol has no class prefix and no hidden `this`.
- Small objects can travel by value in a register.
- The debugger ignores access control, like a friend does.

---

## Exercises

1. Make `printWidth` a member and compare the symbol.
2. Pass `Box` by reference and compare the call.
3. Add a friend that writes `width`.
4. Why does the mangled name contain `3Box`?

---

**Next:** [Chapter 98 — C++ Inheritance: Inheritance](chapter-98-cpp-inheritance.md)
