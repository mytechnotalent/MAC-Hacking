# Chapter 21 — C++ Data Types: Real-Life Example

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_data_types_real_life.asp>
>
> **Learning objectives**
> - Combine several data types in a realistic program.
> - Inspect a student record in lldb.
> - Patch a field in Ghidra and re-sign.
> - Review all the types together.

---

## Part A — The Lesson

Real programs mix types:

```cpp
string studentName = "Cora";
int studentAge = 20;
double tuition = 1250.50;
char grade = 'A';
bool enrolled = true;
```

Each type has a different size:

| Field | Type | Size |
|---|---|---|
| `studentName` | `string` | 24 bytes |
| `studentAge` | `int` | 4 bytes |
| `tuition` | `double` | 8 bytes |
| `grade` | `char` | 1 byte |
| `enrolled` | `bool` | 1 byte |

This is a realistic “record” made of separate variables. In later chapters we
will see how to group them into a `struct` or `class`.

---

## Part B — Build and Run

Use `book/examples/ch21/real_life.cpp`:

```cpp
#include <iostream>
#include <string>
using namespace std;

int main() {
    string studentName = "Cora";
    int studentAge = 20;
    double tuition = 1250.50;
    char grade = 'A';
    bool enrolled = true;

    cout << "Student: " << studentName << endl;
    cout << "Age: " << studentAge << endl;
    cout << "Tuition: " << tuition << endl;
    cout << "Grade: " << grade << endl;
    cout << "Enrolled: " << enrolled << endl;
    return 0;
}
```

Build and run:

```sh
cd book/examples/ch21
clang++ -g -O0 -o real_life real_life.cpp
./real_life
```

Output:

```
Student: Cora
Age: 20
Tuition: 1250.5
Grade: A
Enrolled: 1
```

---

## Part C — LLDB Hacking

### Step 1: Start lldb

```sh
cd book/examples/ch21
lldb ./real_life
```

### Step 2: Break at `main`

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
```

### Step 3: Inspect the record

```
(lldb) frame variable
```

```
(std::string) studentName = "Cora"
(int) studentAge = 20
(double) tuition = 1250.5
(char) grade = 'A'
(bool) enrolled = true
```

### Step 4: Change fields at runtime

```
(lldb) expression studentAge = 21
(lldb) expression grade = 'B'
(lldb) expression enrolled = false
(lldb) continue
```

Output:

```
Age: 21
Grade: B
Enrolled: 0
```

### Step 5: Disassemble

```
(lldb) disassemble --name main
```

```
0x1000004f8  sub  x0, x29, #0x20    ; studentName
0x100000504  bl   string constructor
0x100000508  mov  w8, #0x14         ; studentAge = 20
0x10000050c  stur w8, [x29, #-0x24]
0x100000510  mov  x8, #0x8a00...    ; tuition
0x10000051c  stur d0, [x29, #-0x30]
0x100000520  mov  w8, #0x41         ; 'A'
0x100000524  sturb w8, [x29, #-0x31]
0x100000528  mov  w8, #0x1          ; true
0x10000052c  sturb w8, [x29, #-0x32]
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

### Step 2: New project

1. **File → New Project → Non-Shared Project → Next**.
2. Directory `~/book`, name `ch21`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch21/real_life`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `real_life`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `Student: `.
2. Follow the reference to `main`.

### Step 6: Patch `studentAge`

1. Press `G` → `0x100000508`.
2. Right-click `mov w8, #0x14` (20).
3. **Patch Instruction** → `mov w8, #0x15` (21).
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch21/real_life-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch21
chmod +x real_life-patched
codesign --remove-signature real_life-patched
codesign -s - real_life-patched
xattr -d com.apple.quarantine real_life-patched 2>/dev/null
./real_life-patched
```

Output:

```
Student: Cora
Age: 21
Tuition: 1250.5
Grade: A
Enrolled: 1
```

---

## Key takeaways

- Real programs combine many types.
- Each field has its own size and instructions.
- You can patch any field’s initializer.
- Re-sign every patched binary.

---

## Exercises

1. Patch `grade` to `'B'`.
2. Patch `enrolled` to `false`.
3. Change `tuition` at runtime to `0.0`.
4. Which fields are stored in a single instruction, and which need more?
5. How would you group these variables into a `struct`?

---

**Next:** [Chapter 22 — C++ Operators: Operators](chapter-22-cpp-operators-operators.md)
