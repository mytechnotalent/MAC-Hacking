# Chapter 14 — C++ Data Types: Basic Data Types

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_data_types.asp> (Basic Data Types)
>
> **Learning objectives**
> - Know the basic C++ data types and their sizes.
> - See each type’s storage in lldb.
> - Patch an `int` in Ghidra and re-sign the binary.

---

## Part A — The Lesson

C++ has several basic types:

| Type | Size on macOS arm64 | Example |
|---|---|---|
| `int` | 4 bytes | `int x = 1000;` |
| `float` | 4 bytes | `float f = 5.75f;` |
| `double` | 8 bytes | `double d = 19.99;` |
| `char` | 1 byte | `char c = 'D';` |
| `bool` | 1 byte | `bool b = true;` |
| `string` | 24 bytes (`libc++`) | `string s = "Hello";` |

The type determines:

- how many bytes are reserved
- how the bytes are interpreted
- which instructions the compiler emits

You can check sizes with `sizeof`:

```cpp
cout << sizeof(int) << endl;
cout << sizeof(double) << endl;
```

---

## Part B — Build and Run

Use `book/examples/ch14/types.cpp`:

```cpp
#include <iostream>
#include <string>
using namespace std;

int main() {
    int myNum = 1000;
    float myFloat = 5.75f;
    double myDouble = 19.99;
    char myLetter = 'D';
    bool myBoolean = true;
    string myText = "Hello";

    cout << "int: " << myNum << " (size " << sizeof(int) << ")" << endl;
    cout << "float: " << myFloat << " (size " << sizeof(float) << ")" << endl;
    cout << "double: " << myDouble << " (size " << sizeof(double) << ")" << endl;
    cout << "char: " << myLetter << " (size " << sizeof(char) << ")" << endl;
    cout << "bool: " << myBoolean << " (size " << sizeof(bool) << ")" << endl;
    cout << "string: " << myText << " (size " << sizeof(string) << ")" << endl;

    return 0;
}
```

Build and run:

```sh
cd book/examples/ch14
clang++ -g -O0 -o types types.cpp
./types
```

Output:

```
int: 1000 (size 4)
float: 5.75 (size 4)
double: 19.99 (size 8)
char: D (size 1)
bool: 1 (size 1)
string: Hello (size 24)
```

---

## Part C — LLDB Hacking

### Step 1: Start lldb

```sh
cd book/examples/ch14
lldb ./types
```

### Step 2: Disable ASLR and break at `main`

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
```

### Step 3: Inspect the variables

```
(lldb) frame variable
```

```
(int) myNum = 1000
(float) myFloat = 5.75
(double) myDouble = 19.989999999999998
(char) myLetter = 'D'
(bool) myBoolean = true
(std::string) myText = "Hello"
```

### Step 4: Disassemble

```
(lldb) disassemble --name main
```

Look for:

```
0x1000004fc  mov  w8, #0x3e8      ; 1000
0x100000500  stur w8, [x29, #-0x18]
0x100000504  fmov s0, #5.75000000
0x100000508  stur s0, [x29, #-0x1c]
0x10000050c  mov  x8, #0xa3d
...
```

### Step 5: Change the int at runtime

```
(lldb) expression myNum = 7
(lldb) continue
```

Output:

```
int: 7 (size 4)
```

### Step 6: Quit

```
(lldb) quit
```

---

## Part D — Ghidra Static Hacking

### Step 1: Launch Ghidra

```sh
~/ghidra-launch.sh
```

### Step 2: Create a project

1. **File → New Project → Non-Shared Project → Next**.
2. Project directory: `~/book`.
3. Project name: `ch14`.
4. Click **Finish**.

### Step 3: Import the binary

1. **File → Import File…**.
2. Select `book/examples/ch14/types`.
3. Confirm format **Mach-O** and language **AARCH64:LE:64:AppleSilicon**.
4. Click **OK**, then **OK**.

### Step 4: Analyze

1. Double-click `types` in the project tree.
2. When asked to analyze, click **Yes**.
3. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
4. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings**.
2. Filter for `int: `.
3. Follow the reference to `main`.

### Step 6: Patch the integer

1. Press `G` and enter `0x1000004fc`.
2. Right-click the instruction `mov w8, #0x3e8`.
3. Choose **Patch Instruction**.
4. Change it to:

   ```asm
   mov w8, #0x7
   ```

5. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output file: `book/examples/ch14/types-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch14
chmod +x types-patched
codesign --remove-signature types-patched
codesign -s - types-patched
xattr -d com.apple.quarantine types-patched 2>/dev/null
./types-patched
```

Output:

```
int: 7 (size 4)
float: 5.75 (size 4)
...
```

---

## Key takeaways

- Each type has a specific size and representation.
- `int` and `char` use simple `mov`/`stur`/`sturb` instructions.
- `double` is built from multiple instructions.
- Patching the initializer changes the value at runtime.
- Always re-sign a patched binary on Apple Silicon.

---

## Exercises

1. Patch `myNum` to `2000` and find the new immediate.
2. Change `myLetter` to `'Z'` in Ghidra.
3. Change `myBoolean` to `false`.
4. Explain why `double` needs more than one instruction to load.

---

**Next:** [Chapter 15 — C++ Data Types: Numbers](chapter-15-cpp-data-types-numbers.md)
