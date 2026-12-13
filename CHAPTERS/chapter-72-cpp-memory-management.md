# Chapter 72 — C++ Memory Management: Memory Management

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_memory_management.asp>
>
> **Learning objectives**
> - Compare automatic stack storage with dynamic heap storage.
> - Use `new` and `delete` for a single object.
> - See `operator new` / `operator delete` calls.
> - Patch a heap value in Ghidra and re-sign.

---

## Part A — The Lesson

C++ programs use two main storage areas:

| Area | Lifetime | Managed by |
|------|----------|------------|
| Stack | Until the function returns | Compiler |
| Heap | Until you free it | Programmer (or a smart pointer) |

A local variable is automatic:

```cpp
int stackValue = 7;   // gone when main returns
```

A dynamic object is created with `new`:

```cpp
int *heapValue = new int(42);
```

`new int(42)` asks the runtime for 4 bytes, stores 42 there, and returns the
address. The pointer itself is an ordinary local variable (8 bytes on the
stack); the `int` it points at lives on the heap.

When you are done, release it:

```cpp
delete heapValue;
```

`delete` returns the block to the allocator. Forgetting it leaks memory.
Deleting twice, or using the pointer after deleting it, is undefined
behavior. The pointer variable is not cleared by `delete`; it becomes a
dangling pointer.

At `-O0` the calls are explicit:

```
mov   x0, #0x4
bl    operator new(unsigned long)
mov   w8, #0x2a
str   w8, [x0]
...
bl    operator delete(void*)
```

The size is passed in `x0`; the returned address is also in `x0`. That is
the AAPCS64 return-register convention.

---

## Part B — Build and Run

Use `book/examples/ch72/memory_management.cpp`:

```cpp
int stackValue = 7;
int *heapValue = new int(42);
cout << "stack: " << stackValue << endl;
cout << "heap: " << *heapValue << endl;
delete heapValue;
```

Build and run:

```sh
cd book/examples/ch72
clang++ -g -O0 -o memory_management memory_management.cpp
./memory_management
```

Output:

```
stack: 7
heap: 42
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch72
lldb ./memory_management
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) next
(lldb) next
(lldb) frame variable
(lldb) disassemble --name main
```

```
(int) stackValue = 7
(int *) heapValue = 0x00000001005c4a60
```

The two allocations live in different places: `stackValue` is inside
`main`'s frame, while `heapValue` points at a block returned by the
allocator, outside this frame.

The allocation and release:

```
0x1000004f8 <+16>:  mov    w8, #0x7
0x1000004fc <+20>:  stur   w8, [x29, #-0x8]
0x100000500 <+24>:  mov    x0, #0x4
0x100000504 <+28>:  bl     0x100000fdc ; operator new(unsigned long)
0x100000508 <+32>:  mov    w8, #0x2a
0x10000050c <+36>:  str    w8, [x0]
0x100000510 <+40>:  stur   x0, [x29, #-0x10]
0x100000578 <+136>: ldr    x0, [sp, #0x18]
0x10000057c <+140>: bl     0x100000ff4 ; operator delete(void*)
```

`0x2a` is 42. The `str w8, [x0]` writes into the fresh block.

### Inspect the heap object

```
(lldb) expression heapValue
(int *) $0 = 0x00000001005c4a60
(lldb) memory read --format d --size 4 --count 1 heapValue
0x1005c4a60: 42
```

### Change the heap value at runtime

```
(lldb) expression *heapValue = 99
(lldb) continue
```

Output:

```
stack: 7
heap: 99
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
2. Directory `~/book`, name `ch72`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch72/memory_management`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `memory_management`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

```sh
nm -n memory_management | grep _main
```

```
00000001000004e8 T _main
```

In Ghidra, **Window → Defined Strings** → filter `heap: ` and follow the
reference to `main`. The decompiler shows `operator new` followed by a
store, and `operator delete` near the end.

### Step 6: Patch the heap initializer from 42 to 99

1. Press `G` → `0x100000508`.
2. Right-click `mov w8, #0x2a`.
3. **Patch Instruction** → `mov w8, #0x63`.
4. Press Enter.

The bytes change from `48 05 80 52` to `68 0c 80 52`. The file offset is
`0x508`. The store still targets the freshly allocated block.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch72/memory_management-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch72
chmod +x memory_management-patched
codesign --remove-signature memory_management-patched
codesign -s - memory_management-patched
xattr -d com.apple.quarantine memory_management-patched 2>/dev/null
./memory_management-patched
```

Output:

```
stack: 7
heap: 99
```

---

## Key takeaways

- Stack storage is automatic; heap storage is requested and released.
- `new int(42)` returns an address, not the integer itself.
- The pointer variable lives on the stack; the pointee lives on the heap.
- `operator new` takes a byte count in `x0` and returns the address in `x0`.
- `delete` frees the block but does not null the pointer.

---

## Exercises

1. Patch the stack value at `0x1000004f8` from 7 to 70.
2. Skip `delete` and observe that the program still runs. What is leaked?
3. Move the pointee to the heap with `new int[4]`. Which operator is called?
4. Why must `delete` receive the same address that `new` returned?

---

**Next:** [Chapter 73 — C++ Memory Management: new and delete](chapter-73-cpp-memory-new-delete.md)
