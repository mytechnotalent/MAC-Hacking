# Chapter 67 — C++ References: Create References

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_references.asp>
>
> **Learning objectives**
> - Create a reference with `&`.
> - Use a reference as an alias for an existing variable.
> - See that a reference compiles to a stored address.
> - Patch the assigned value in Ghidra and re-sign.

---

## Part A — The Lesson

A reference is another name for an existing variable. The `&` in a
declaration creates the reference; it is not the address-of operator there:

```cpp
int x = 10;
int &ref = x;   // ref is an alias for x
```

After this, `ref` and `x` name the same 4 bytes. Writing through the
reference writes the original:

```cpp
ref = 20;
cout << x;      // 20
```

Rules to remember:

- A reference must be initialized when it is declared.
- A reference cannot be reseated to name a different variable.
- There is no null reference.
- `&ref` gives the address of the referred object, the same as `&x`.

References are usually described as pointers that are automatically
dereferenced. The compiler implements that with an address stored in a
hidden slot. At `-O0` the code is explicit:

```
sub   x8, x29, #0x8
stur  w9, [x29, #-0x8]   ; x = 10
stur  x8, [x29, #-0x10]  ; hidden address of x
...
ldur  x9, [x29, #-0x10]  ; load the address
str   w8, [x9]           ; *ref = 20
```

Reading `ref` later loads the address and then loads the value. The source
has no `*`, but the machine code does.

---

## Part B — Build and Run

Use `book/examples/ch67/references_create.cpp`:

```cpp
int x = 10;
int &ref = x;
ref = 20;
cout << "x: " << x << endl;
cout << "ref: " << ref << endl;
```

Build and run:

```sh
cd book/examples/ch67
clang++ -g -O0 -o references_create references_create.cpp
./references_create
```

Output:

```
x: 20
ref: 20
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch67
lldb ./references_create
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

LLDB shows the reference as an address plus the value it names:

```
(int) x = 20
(int &) ref = 0x000000016fdfe2a8 (&ref = 20)
```

The store through the reference:

```
0x100000500 <+24>:  sub    x8, x29, #0x8
0x100000504 <+28>:  mov    w9, #0xa
0x100000508 <+32>:  stur   w9, [x29, #-0x8]
0x10000050c <+36>:  stur   x8, [x29, #-0x10]
0x100000510 <+40>:  ldur   x9, [x29, #-0x10]
0x100000514 <+44>:  mov    w8, #0x14
0x100000518 <+48>:  str    w8, [x9]
0x100000534 <+76>:  ldur   w1, [x29, #-0x8]
0x10000055c <+116>: ldur   x8, [x29, #-0x10]
0x100000560 <+120>: ldr    w1, [x8]
```

The `mov w8, #0x14` is the value 20. It is stored through the pointer in
`x9`; the original `x` slot at `x29 - 0x8` is updated indirectly.

### Prove they share storage

```
(lldb) expression &x
(int *) $0 = 0x000000016fdfe2a8
(lldb) expression &ref
(int *) $1 = 0x000000016fdfe2a8
```

The two addresses are equal.

### Change the value at runtime

```
(lldb) expression ref = 99
(lldb) continue
```

Output:

```
x: 99
ref: 99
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
2. Directory `~/book`, name `ch67`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch67/references_create`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `references_create`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

```sh
nm -n references_create | grep _main
```

```
00000001000004e8 T _main
```

In Ghidra, **Window → Defined Strings** → filter `ref: ` and follow the
reference to `main`. The decompiler shows `x` and a pointer slot that the
source called `ref`.

### Step 6: Patch the assignment from 20 to 99

1. Press `G` → `0x100000514`.
2. Right-click `mov w8, #0x14`.
3. **Patch Instruction** → `mov w8, #0x63`.
4. Press Enter.

The bytes change from `88 02 80 52` to `68 0c 80 52`. The file offset is
`0x514`.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch67/references_create-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch67
chmod +x references_create-patched
codesign --remove-signature references_create-patched
codesign -s - references_create-patched
xattr -d com.apple.quarantine references_create-patched 2>/dev/null
./references_create-patched
```

Output:

```
x: 99
ref: 99
```

---

## Key takeaways

- A reference is an alias, not a separate value.
- The compiler stores the target address in a hidden pointer slot.
- `ref = 20` becomes load-address, then store-through-pointer.
- `&x` and `&ref` produce the same address.
- Patching the stored immediate changes both names.

---

## Exercises

1. Change `int x = 10` to `int x = 50` at `0x100000504`. What prints?
2. Declare `int &ref2 = ref;`. How many pointer slots exist?
3. Why can a reference not be left uninitialized?
4. In the decompiler, what type does the hidden slot have?

---

**Next:** [Chapter 68 — C++ References: Memory Address](chapter-68-cpp-references-memory-address.md)
