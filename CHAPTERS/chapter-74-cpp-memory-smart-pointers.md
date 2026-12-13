# Chapter 74 — C++ Memory Management: Smart Pointers

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_smart_pointers.asp>
>
> **Learning objectives**
> - Create a `std::unique_ptr` with `std::make_unique`.
> - Understand ownership and automatic destruction.
> - See `make_unique` and the smart-pointer destructor in a binary.
> - Patch the owned value in Ghidra and re-sign.

---

## Part A — The Lesson

A smart pointer is a class that owns a heap object and frees it
automatically. The most common is `std::unique_ptr`:

```cpp
#include <memory>

unique_ptr<int> value = make_unique<int>(7);
cout << *value;   // 7
```

`make_unique<int>(7)` allocates one `int` on the heap, initializes it to 7,
and returns a `unique_ptr` that owns it. No `delete` is written. When the
pointer goes out of scope, its destructor calls `delete`.

`unique_ptr` expresses exclusive ownership:

- It cannot be copied, because two owners would both delete.
- It can be moved: `unique_ptr<int> other = move(value);`
- `*value` and `value.get()` access the pointee.
- `value.reset()` frees early; `value.release()` gives up ownership.

`std::shared_ptr` allows several owners and keeps a reference count.
`std::weak_ptr` observes a shared object without keeping it alive. The
trade-off is overhead: a `unique_ptr` is typically one pointer, while a
`shared_ptr` carries a control block.

In the binary, ownership is visible as calls:

```
mov   w8, #0x7
stur  w8, [x29, #-0x14]      ; temporary argument
bl    std::make_unique<int>(...)
...
bl    std::unique_ptr<int>::~unique_ptr()
```

There is still a heap allocation and a delete inside the library, but the
program's own code no longer contains a matching pair. The destructor call
at the end of `main` is the automatic cleanup.

---

## Part B — Build and Run

Use `book/examples/ch74/smart_pointers.cpp`:

```cpp
#include <memory>

unique_ptr<int> value = make_unique<int>(7);
cout << "value: " << *value << endl;
```

Build and run:

```sh
cd book/examples/ch74
clang++ -g -O0 -o smart_pointers smart_pointers.cpp
./smart_pointers
```

Output:

```
value: 7
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch74
lldb ./smart_pointers
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) next
(lldb) frame variable
(lldb) disassemble --name main
```

LLDB shows the smart pointer and its internal pointer:

```
(std::unique_ptr<int>) value = 7 {
  pointer = 0x0000000100670a60
}
```

The creation and the automatic destruction:

```
0x1000004f8 <+16>:  sub    x0, x29, #0x14
0x1000004fc <+20>:  mov    w8, #0x7
0x100000500 <+24>:  stur   w8, [x29, #-0x14]
0x100000504 <+28>:  sub    x8, x29, #0x10
0x100000508 <+32>:  bl     0x100000598 ; std::make_unique<int>(...)
0x10000052c <+68>:  bl     0x100000624 ; unique_ptr::operator*()
0x100000564 <+124>: bl     0x1000006bc ; unique_ptr::~unique_ptr()
```

The `7` is a temporary on the stack, passed by address to `make_unique`.
`operator*` returns the heap address, then the stream prints the `int`.
The destructor runs on every path out of `main`.

### Inspect the owned object

```
(lldb) expression *value
(int) $0 = 7
(lldb) expression &*value
(int *) $1 = 0x0000000100598a60
(lldb) memory read --format d --size 4 --count 1 &*value
0x100598a60: 7
```

The heap address changes from run to run. `value.get()` is an inline
library function and may not exist as a callable symbol at `-O0`, so
`&*value` is the reliable way to ask LLDB for the owned address.

### Change the owned value at runtime

```
(lldb) expression *value = 70
(lldb) continue
```

Output:

```
value: 70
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
2. Directory `~/book`, name `ch74`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch74/smart_pointers`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `smart_pointers`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

```sh
nm -n smart_pointers | grep _main
```

```
00000001000004e8 T _main
```

In Ghidra, **Window → Defined Strings** → filter `value: ` and follow the
reference to `main`. The decompiler shows the `make_unique` call, a
dereference, and the destructor call.

### Step 6: Patch the initial value from 7 to 70

1. Press `G` → `0x1000004fc`.
2. Right-click `mov w8, #0x7`.
3. **Patch Instruction** → `mov w8, #0x46`.
4. Press Enter.

The bytes change from `e8 00 80 52` to `c8 08 80 52`. The file offset is
`0x4fc`. The value is still passed to `make_unique`; only the initializer
changes.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch74/smart_pointers-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch74
chmod +x smart_pointers-patched
codesign --remove-signature smart_pointers-patched
codesign -s - smart_pointers-patched
xattr -d com.apple.quarantine smart_pointers-patched 2>/dev/null
./smart_pointers-patched
```

Output:

```
value: 70
```

---

## Key takeaways

- A `unique_ptr` owns one heap object and deletes it automatically.
- `make_unique<T>(v)` combines allocation and construction.
- The destructor call is the automatic `delete`; source has no `delete`.
- `operator*` returns the owned address, then the value is loaded.
- Ownership rules are a source-level contract; the binary still uses
  `new`/`delete` inside the library.

---

## Exercises

1. Patch the value to `0x63` (99). What prints?
2. Add a second `unique_ptr` and try to copy the first. Why does it fail?
3. Move the pointer with `move(value)` and inspect both variables in LLDB.
4. Find the hidden `operator delete` call inside the destructor with Ghidra.

---

**Next:** [Chapter 75 — C++ Functions](chapter-75-cpp-functions.md)
