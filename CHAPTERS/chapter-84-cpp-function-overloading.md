# Chapter 84 — C++ Function Overloading

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_function_overloading.asp>
>
> **Learning objectives**
> - Define several functions with the same name and different parameters.
> - Understand how the compiler picks an overload.
> - See overloads as distinct mangled symbols.
> - Patch an argument in Ghidra and re-sign.

---

## Part A — The Lesson

**Function overloading** lets several functions share a name as long as their
parameter lists differ:

```cpp
void show(int value)    { cout << "int: " << value << endl; }
void show(double value) { cout << "double: " << value << endl; }
void show(string value) { cout << "string: " << value << endl; }

show(7);        // int overload
show(2.5);      // double overload
show("hello");  // string overload
```

The return type alone cannot distinguish overloads; the parameters must
differ.

C++ has no runtime overload resolution. The compiler chooses a function at
compile time and emits a call to a **mangled name** that encodes the
parameter types:

| Source | Mangled symbol |
|---|---|
| `show(int)` | `__Z4showi` |
| `show(double)` | `__Z4showd` |
| `show(std::string)` | `__Z4showNSt3__112basic_string...` |

---

## Part B — Build and Run

Use `book/examples/ch84/overloading.cpp`:

```cpp
void show(int value)    { cout << "int: " << value << endl; }
void show(double value) { cout << "double: " << value << endl; }
void show(string value) { cout << "string: " << value << endl; }

int main() {
    show(7);
    show(2.5);
    show("hello");
    return 0;
}
```

Build and run:

```sh
cd book/examples/ch84
clang++ -g -O0 -o overloading overloading.cpp
./overloading
```

Output:

```
int: 7
double: 2.5
string: hello
```

List the overloads:

```sh
nm -n overloading | grep '__Z4show'
```

```
00000001000004e8 T __Z4showi
00000001000005f4 T __Z4showd
0000000100000638 T __Z4showNSt3__112basic_stringIcNS_11char_traitsIcEENS_9allocatorIcEEEE
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch84
lldb ./overloading
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) breakpoint set --name 'show(int)'
(lldb) run
(lldb) disassemble --name main
```

`main` calls three different symbols:

```
0x1000006dc  mov  w0, #0x7         ; int argument
0x1000006e0  bl   0x1000004e8      ; show(int)
0x1000006e4  fmov d0, #2.50000000  ; double argument
0x1000006e8  bl   0x1000005f4      ; show(double)
0x1000006f4  adrp x1, 1
0x1000006f8  add  x1, x1, #0x34c   ; "hello"
0x100000704  bl   0x100000638      ; show(string)
```

Continue to `show(int)`:

```
(lldb) continue
(lldb) frame variable
```

```
(int) value = 7
```

Change the value:

```
(lldb) expression value = 42
(lldb) breakpoint disable 2
(lldb) continue
```

Output:

```
int: 42
double: 2.5
string: hello
```

Quit:

```
(lldb) quit
```

Using `breakpoint set --name show` would create three breakpoint locations.
Naming `show(int)` selects one overload.

---

## Part D — Ghidra Static Hacking

### Step 1: Launch Ghidra

```sh
~/ghidra-launch.sh
```

### Step 2: New project

1. **File → New Project → Non-Shared Project → Next**.
2. Directory `~/book`, name `ch84`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch84/overloading`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `overloading`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `double: `.
2. Follow the reference to the matching `show` overload, then follow the
   callers back to `main`.

Ghidra's demangler names the three functions `show(int)`, `show(double)`,
and `show(std::string)`.

### Step 6: Patch the integer argument

1. Press `G` → `0x1000006dc`.
2. Right-click `mov w0, #0x7`.
3. **Patch Instruction** → `mov w0, #0x2a` (42).
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch84/overloading-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch84
chmod +x overloading-patched
codesign --remove-signature overloading-patched
codesign -s - overloading-patched
xattr -d com.apple.quarantine overloading-patched 2>/dev/null
./overloading-patched
```

Verified output:

```
int: 42
double: 2.5
string: hello
```

### Command-line check of the same bytes

```sh
python3 - <<'EOF'
import struct
d = bytearray(open("overloading", "rb").read())
d[0x6dc:0x6e0] = struct.pack("<I", 0x52800540)  # mov w0, #0x2a
open("overloading-patched", "wb").write(d)
EOF
```

---

## Key takeaways

- Overloads share a source name but have different parameter lists.
- The compiler selects the overload and emits a mangled symbol.
- `nm` shows `__Z4showi`, `__Z4showd`, and the string version separately.
- At `-O0` each overload is a real function with its own address.

---

## Exercises

1. Patch the `fmov d0, #2.50000000` instruction to another double.
2. Add `show(long)` and inspect its mangled name.
3. Break on all three `show` functions with one regex breakpoint.
4. Why can't `int show(int)` and `double show(int)` coexist?

---

**Next:** [Chapter 85 — C++ Scope](chapter-85-cpp-scope.md)
