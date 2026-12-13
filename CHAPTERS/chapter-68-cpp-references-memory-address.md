# Chapter 68 — C++ References: Memory Address

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_references_memory.asp>
>
> **Learning objectives**
> - Get a variable's address with `&`.
> - See an address as an 8-byte value on arm64.
> - Understand why stack addresses change between runs.
> - Patch the variable's value in Ghidra and re-sign.

---

## Part A — The Lesson

The `&` operator returns the address of an object:

```cpp
int x = 42;
cout << &x;      // 0x16b326528 (example)
```

An address is a number. On a 64-bit system a pointer is 8 bytes, so the
value is printed in hexadecimal and usually starts with `0x`. The exact
number depends on where the program was loaded and where the stack sits.

Local variables live on the stack. At `-O0` the compiler addresses them
relative to the frame pointer:

```cpp
sub x8, x29, #0x8     // address of x
```

That address is stored in a temporary and passed to the `ostream` overload
for `const void*`:

```
adrp  x1, ...          ; "&x: "
bl    operator<<(char const*)
ldr   x1, [sp, #0x10]  ; the address
bl    operator<<(void const*)
```

Two things surprise newcomers:

1. The address is not fixed. macOS randomizes the stack on every run
   (ASLR), so the same program can print a different value each time.
2. Printing an address does not print the contents. `&x` is the location;
   `x` is the value stored there.

Debuggers can turn the address back into data. `memory read` takes an
address and shows the bytes, which is exactly what the CPU does when it
dereferences a pointer.

---

## Part B — Build and Run

Use `book/examples/ch68/memory_address.cpp`:

```cpp
int x = 42;
cout << "x: " << x << endl;
cout << "&x: " << &x << endl;
```

Build and run:

```sh
cd book/examples/ch68
clang++ -g -O0 -o memory_address memory_address.cpp
./memory_address
```

Output (the address will differ on your machine and on every run):

```
x: 42
&x: 0x16b326528
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch68
lldb ./memory_address
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) next
(lldb) frame variable
(lldb) disassemble --name main
```

```
(int) x = 42
```

The address computation and the print:

```
0x100000500 <+24>:  sub    x8, x29, #0x8
0x100000504 <+28>:  str    x8, [sp, #0x10]
0x100000508 <+32>:  mov    w8, #0x2a
0x10000050c <+36>:  stur   w8, [x29, #-0x8]
0x100000548 <+92>:  add    x1, x1, #0x100 ; "&x: "
0x100000550 <+100>: ldr    x1, [sp, #0x10]
0x100000554 <+104>: bl     0x100000fc4 ; operator<<(void const*)
```

`0x2a` is 42. The address is `x29 - 8`, kept in `[sp, #0x10]` for the
second print.

### Inspect the address

```
(lldb) expression &x
(int *) $0 = 0x000000016fdfe2b8
(lldb) memory read --format d --size 4 --count 1 &x
0x16fdfe2b8: 42
```

### Change the value at runtime

```
(lldb) expression x = 99
(lldb) continue
```

Output:

```
x: 99
&x: 0x16fdfe2b8
```

The address is unchanged by the value change; only the 4 bytes at that
address differ.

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
2. Directory `~/book`, name `ch68`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch68/memory_address`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `memory_address`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

```sh
nm -n memory_address | grep _main
```

```
00000001000004e8 T _main
```

In Ghidra, **Window → Defined Strings** → filter `&x: ` and follow the
reference to `main`. The decompiler shows a local variable and a call with
its address.

### Step 6: Patch `x` from 42 to 99

1. Press `G` → `0x100000508`.
2. Right-click `mov w8, #0x2a`.
3. **Patch Instruction** → `mov w8, #0x63`.
4. Press Enter.

The bytes change from `48 05 80 52` to `68 0c 80 52`. The file offset is
`0x508`. The address computation is untouched; only the stored value
changes.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch68/memory_address-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch68
chmod +x memory_address-patched
codesign --remove-signature memory_address-patched
codesign -s - memory_address-patched
xattr -d com.apple.quarantine memory_address-patched 2>/dev/null
./memory_address-patched
```

Output (your address will differ):

```
x: 99
&x: 0x16b326528
```

---

## Key takeaways

- `&x` produces an address; `x` produces the value at that address.
- Pointers are 8 bytes on arm64, even when they point at a 4-byte `int`.
- Local addresses are frame-pointer relative, then randomized by ASLR.
- Printing an address uses the `void const*` overload of `operator<<`.
- Patching the value does not move the variable.

---

## Exercises

1. Run the program five times. Which part of the address changes?
2. Print `(long)&x`. How does the output change?
3. Use `memory read --size 1 --count 4 &x` and explain the byte order.
4. Why is `&x` 8 bytes while `x` is 4 bytes?

---

**Next:** [Chapter 69 — C++ Pointers: Create Pointers](chapter-69-cpp-pointers-create.md)
