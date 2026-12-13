# Chapter 101 — C++ Inheritance: Access Specifiers

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_inheritance_access.asp> (Access Specifiers)
>
> **Learning objectives**
> - Compare public, protected, and private inheritance.
> - See what each base member becomes in the derived class.
> - Inspect all three regions in the debugger.
> - Patch a protected member's initial value in Ghidra and re-sign.

---

## Part A — The Lesson

The inheritance mode changes the *maximum* access that inherited
members keep in the derived class:

| Base member | `public` inheritance | `protected` inheritance | `private` inheritance |
|---|---|---|---|
| `public` | public | protected | private |
| `protected` | protected | protected | private |
| `private` | not accessible | not accessible | not accessible |

```cpp
class A {
public:
    int pub = 1;

protected:
    int prot = 2;

private:
    int priv = 3;
};

class B : protected A {
public:
    int getPub()  { return pub; }    // ok
    int getProt() { return prot; }   // ok
    // priv is not accessible here
};
```

Outside code can still call `b.getPub()` and `b.getProt()`, but it
cannot name `b.pub` or `b.prot` because protected inheritance lowered
them to `protected`.

The three fields still exist, in declaration order:

```
+0x00  pub
+0x04  prot
+0x08  priv
```

The constructor writes all three, including the private one:

```
0x1000006f0  mov   w8, #0x1
0x1000006f4  str   w8, [x0]       ; pub
0x1000006f8  mov   w8, #0x2
0x1000006fc  str   w8, [x0, #0x4] ; prot
0x100000700  mov   w8, #0x3
0x100000704  str   w8, [x0, #0x8] ; priv
```

Access specifiers are a compile-time contract; the layout is unchanged.

---

## Part B — Build and Run

Use `book/examples/ch101/inheritance_access.cpp`:

```cpp
class B : protected A {
public:
    int getPub()  { return pub; }
    int getProt() { return prot; }
};

int main() {
    B b;
    cout << "pub: " << b.getPub() << endl;
    cout << "prot: " << b.getProt() << endl;
}
```

Build and run:

```sh
cd book/examples/ch101
clang++ -g -O0 -o inheritance_access inheritance_access.cpp
./inheritance_access
```

Output:

```
pub: 1
prot: 2
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch101
lldb ./inheritance_access
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
```

The first stop is `main` entry. Continue to the line breakpoint:

```
(lldb) breakpoint set --file inheritance_access.cpp --line 28
Breakpoint 2: where = inheritance_access`main + 48 at inheritance_access.cpp:28:10, address = 0x0000000100000518
(lldb) continue
```

All three regions are visible, even the private one:

```
(lldb) frame variable b
```

```
(B) b = {
  A = (pub = 1, prot = 2, priv = 3)
}
```

### Disassemble

```
(lldb) disassemble --name main
```

```
0x100000508  bl    0x100000594    ; B::B()
0x100000530  bl    0x100001090    ; B::getPub()
0x10000056c  bl    0x1000010a8    ; B::getProt()
```

The base constructor:

```
0x1000006e4  A::A():
0x1000006f0  mov   w8, #0x1
0x1000006f4  str   w8, [x0]
0x1000006f8  mov   w8, #0x2
0x1000006fc  str   w8, [x0, #0x4]
0x100000700  mov   w8, #0x3
0x100000704  str   w8, [x0, #0x8]
```

### Change the protected field at runtime

```
(lldb) expression b.prot = 9
(lldb) continue
```

Output:

```
pub: 1
prot: 9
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
2. Directory `~/book`, name `ch101`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch101/inheritance_access`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `inheritance_access`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `A::A()`

1. **Window → Defined Strings** → filter `prot: `.
2. Follow the reference to `B::getProt()`, then to `main`.
3. The base constructor is `A::A()` at `0x1000006e4`.

### Step 6: Patch `prot = 2` to `9`

1. Press `G` → `0x1000006f8`.
2. Right-click `mov w8, #0x2`.
3. **Patch Instruction** → `mov w8, #0x9`.
4. Press Enter.

The Python equivalent:

```python
data[0x6f8:0x6fc] = bytes.fromhex("28018052")   # mov w8, #0x9
```

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch101/inheritance_access-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch101
chmod +x inheritance_access-patched
codesign --remove-signature inheritance_access-patched
codesign -s - inheritance_access-patched
xattr -d com.apple.quarantine inheritance_access-patched 2>/dev/null
./inheritance_access-patched
```

Output:

```
pub: 1
prot: 9
```

---

## Key takeaways

- Inheritance mode changes access, not layout.
- Private base members exist but are inaccessible to the derived class.
- Debug information still names every field and offset.
- A single constructor immediate controls all inherited state.

---

## Exercises

1. Switch to `private` inheritance and confirm the output is unchanged.
2. Add a `private` inheritance and try to return `pub` from `B`.
3. Patch `priv` from 3 to 30.
4. Why is `priv` present in the object even though `B` cannot use it?

---

**Next:** [Chapter 102 — C++ Polymorphism: Polymorphism](chapter-102-cpp-polymorphism.md)
