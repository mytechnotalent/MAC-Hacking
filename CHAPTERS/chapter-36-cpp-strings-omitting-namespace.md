# Chapter 36 — C++ Strings: Omitting Namespace

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_strings_namespace.asp>
>
> **Learning objectives**
> - Understand `using namespace std;`.
> - Compare `cout` with `std::cout`.
> - See that namespaces are compile-time only.
> - Patch a string in Ghidra and re-sign.

---

## Part A — The Lesson

Without `using namespace std;`, you must qualify names:

```cpp
#include <iostream>
#include <string>

int main() {
    std::string name = "Cora";
    std::cout << name << std::endl;
    return 0;
}
```

With `using namespace std;`:

```cpp
using namespace std;

int main() {
    string name = "Cora";
    cout << name << endl;
    return 0;
}
```

Both compile to the same machine code. Namespaces only affect how the compiler
resolves names.

You can also use individual declarations:

```cpp
using std::cout;
using std::string;
```

This is often preferred in larger programs.

---

## Part B — Build and Run

Use `book/examples/ch29/strings.cpp`, which uses `using namespace std;`:

```sh
cd book/examples/ch29
clang++ -g -O0 -o strings strings.cpp
./strings
```

Output includes:

```
C-style
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch29
lldb ./strings
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) disassemble --name main
```

Look for the `"C-style"` literal:

```
adrp x1, 2 ; 0x100002000
add  x1, x1, #0x6ef   ; "C-style"
```

`"C-style"` is at `0x1000026ef`.

### Patch it at runtime

```
(lldb) memory write 0x1000026ef 0x43 0x5f 0x53 0x54 0x59 0x4c 0x45
(lldb) continue
```

Output:

```
C_STYLE
```

### Quit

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
2. Directory `~/book`, name `ch36`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch29/strings`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `strings`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `"C-style"`

1. **Window → Defined Strings** → filter `C-style`.
2. Double-click at `0x1000026ef`.

### Step 6: Patch it

1. Press `G` → `0x1000026ef`.
2. Select 7 bytes.
3. Right-click → **Patch Data…**.
4. Write:

   ```
   43 5f 53 54 59 4c 45
   ```

   (`C_STYLE`)
5. Click **OK**.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch29/strings-namespace-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch29
chmod +x strings-namespace-patched
codesign --remove-signature strings-namespace-patched
codesign -s - strings-namespace-patched
xattr -d com.apple.quarantine strings-namespace-patched 2>/dev/null
./strings-namespace-patched
```

Output includes:

```
C_STYLE
```

---

## Key takeaways

- `using namespace std;` is a compile-time shortcut.
- `std::cout` and `cout` compile to the same code.
- Namespaces leave no runtime trace.
- Patching literals is independent of namespaces.

---

## Exercises

1. Rewrite the program with `std::` everywhere and compare the disassembly.
2. Use `using std::cout;` and `using std::string;`.
3. Patch `"C-style"` to `"C++style"`.
4. Why do namespaces not exist at runtime?

---

**Next:** [Chapter 37 — C++ Strings: C-Style Strings](chapter-37-cpp-strings-c-style-strings.md)
