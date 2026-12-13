# Chapter 12 — C++ Variables: Real-Life Examples

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_variables_real_life.asp>
>
> **Learning objectives**
> - Combine several variable types in a realistic program.
> - Inspect a student record in memory.
> - Find and patch one field.
> - Review how each type is stored.

---

## Part A — The Lesson

Real programs combine variables of different types:

```cpp
string studentName = "Cora";
int studentAge = 20;
double tuition = 1250.50;
char grade = 'A';
bool enrolled = true;
```

Each type has a different size and representation:

| Variable | Type | Size | Representation |
|---|---|---|---|
| `studentName` | `string` | 24 bytes | object with small-string optimization |
| `studentAge` | `int` | 4 bytes | two’s-complement integer |
| `tuition` | `double` | 8 bytes | IEEE-754 double |
| `grade` | `char` | 1 byte | ASCII code |
| `enrolled` | `bool` | 1 byte | `0` or `1` |

You can print them:

```cpp
cout << "Student: " << studentName << endl;
cout << "Age: " << studentAge << endl;
cout << "Tuition: " << tuition << endl;
cout << "Grade: " << grade << endl;
cout << "Enrolled: " << enrolled << endl;
```

---

## Part B — Build and Run

Use `book/examples/ch12/real_life.cpp`:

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
cd book/examples/ch12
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

```sh
lldb ./real_life
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) frame variable
```

```
(std::string) studentName = "Cora"
(int) studentAge = 20
(double) tuition = 1250.5
(char) grade = 'A'
(bool) enrolled = true
```

Disassemble:

```
(lldb) disassemble --name main
```

```
0x1000004f8  sub  x0, x29, #0x20      ; studentName
0x100000504  bl   string constructor
0x100000508  mov  w8, #0x14           ; studentAge = 20
0x10000050c  stur w8, [x29, #-0x24]
0x100000510  mov  x8, #0x8a00...      ; tuition = 1250.50
0x100000518  fmov d0, x8
0x10000051c  stur d0, [x29, #-0x30]
0x100000520  mov  w8, #0x41           ; 'A'
0x100000524  sturb w8, [x29, #-0x31]
0x100000528  mov  w8, #0x1            ; true
0x10000052c  sturb w8, [x29, #-0x32]
```

### Change a field at runtime

```
(lldb) expression studentAge = 21
(lldb) expression grade = 'B'
(lldb) continue
```

Output:

```
Age: 21
Grade: B
```

---

## Part D — Ghidra Static Hacking

1. Import `real_life`, analyze.
2. Find `main` via `"Student: "`.
3. The decompiler shows the five variables and their initial values.

### Patch `studentAge`

At `0x100000508`, `mov w8, #0x14` (20). Patch to `mov w8, #0x15` (21).

Export, re-sign, run:

```sh
./real_life-patched
```

Output:

```
Age: 21
```

### Patch `grade`

At `0x100000520`, `mov w8, #0x41` (`'A'`). Patch to `mov w8, #0x42` (`'B'`).

---

### Code-sign and run

Apple Silicon refuses to run a modified Mach-O until it is re-signed. After
exporting `real_life-patched` from Ghidra, run:

```sh
cd book/examples/ch12
chmod +x real_life-patched
codesign --remove-signature real_life-patched
codesign -s - real_life-patched
xattr -d com.apple.quarantine real_life-patched 2>/dev/null
./real_life-patched
```


## Key takeaways

- Real programs mix types; each has a different size and representation.
- A `std::string` is an object, not a simple byte array.
- `double` values are built from integer bit patterns.
- `char` and `bool` are one byte.
- You can patch any field by finding its initializer or use site.

---

## Exercises

1. Change `tuition` at runtime to `0.0`.
2. Patch `enrolled` to `false` (`mov w8, #0x0`) and observe the output.
3. Find the `double` constant for `1250.50` and decode its bytes.
4. Add a `string major = "CS";` field and inspect it in lldb.
5. Explain why `studentName` uses a constructor call while `studentAge` uses a
   simple `mov`/`stur`.

---

**Next:** [Chapter 13 — C++ User Input](chapter-13-cpp-user-input.md)
