# Chapter 8 — C++ Variables: Declare Variables

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_variables.asp> (Declare Variables)
>
> **Learning objectives**
> - Declare a variable and assign a value.
> - Understand types and initialization.
> - See a variable become a stack slot or register.
> - Change a variable at runtime and in the binary.

---

## Part A — The Lesson

A variable is a named piece of storage with a type:

```cpp
int age = 25;
```

- `int` — type (4 bytes).
- `age` — name.
- `25` — initial value.
- `;` — ends the statement.

You can declare first and assign later:

```cpp
int age;
age = 25;
```

Or declare and initialize in one line:

```cpp
int age = 25;
```

Common types:

```cpp
int count = 10;
double price = 19.99;
char grade = 'A';
bool alive = true;
string name = "Cora";
```

The type tells the compiler how many bytes to reserve and how to interpret
them.

---

## Part B — Build and Run

Use `book/examples/ch08/variables.cpp`:

```cpp
#include <iostream>
#include <string>
using namespace std;

int main() {
    int age = 25;
    double price = 19.99;
    char grade = 'A';
    string name = "Cora";
    bool isStudent = true;
    const int minutesPerHour = 60;

    cout << "Name: " << name << endl;
    cout << "Age: " << age << endl;
    cout << "Price: " << price << endl;
    cout << "Grade: " << grade << endl;
    cout << "Student: " << isStudent << endl;
    cout << "Minutes per hour: " << minutesPerHour << endl;

    age = 30;
    cout << "New age: " << age << endl;

    return 0;
}
```

Build and run:

```sh
cd book/examples/ch08
clang++ -g -O0 -o variables variables.cpp
./variables
```

Output:

```
Name: Cora
Age: 25
Price: 19.99
Grade: A
Student: 1
Minutes per hour: 60
New age: 30
```

---

## Part C — LLDB Hacking

```sh
lldb ./variables
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) frame variable
```

```
(int) age = 25
(double) price = 19.989999999999998
(char) grade = 'A'
(std::string) name = "Cora"
(bool) isStudent = true
(const int) minutesPerHour = 60
```

Disassemble:

```
(lldb) disassemble --name main
```

```
0x1000004f8  mov    w8, #0x19        ; age = 25
0x1000004fc  stur   w8, [x29, #-0x8]
0x100000500  mov    x8, #0xa3d       ; price bits
...
0x100000514  stur   d0, [x29, #-0x10]
0x100000518  mov    w8, #0x41        ; 'A'
0x10000051c  sturb  w8, [x29, #-0x11]
```

Each variable is a stack slot at a fixed offset from `x29`.

### Change a variable

```
(lldb) expression age = 99
(lldb) continue
```

Output:

```
Age: 99
```

---

## Part D — Ghidra Static Hacking

1. Import `variables`, analyze.
2. Find `main` via `"Name: "`.
3. The decompiler shows the declarations with their initial values.

### Patch `age`

Find `mov w8, #0x19` at `0x1000004f8`. Patch it to `mov w8, #0x63` (99).
Export, re-sign, run:

```sh
./variables-patched
```

Output:

```
Age: 99
```

---

### Code-sign and run

Apple Silicon refuses to run a modified Mach-O until it is re-signed. After
exporting `variables-patched` from Ghidra, run:

```sh
cd book/examples/ch08
chmod +x variables-patched
codesign --remove-signature variables-patched
codesign -s - variables-patched
xattr -d com.apple.quarantine variables-patched 2>/dev/null
./variables-patched
```


## Key takeaways

- A declaration reserves storage; initialization writes a value.
- Each variable becomes a stack slot or a register.
- Names exist in debug information, not in the CPU.
- Patching the initializer changes the starting value.

---

## Exercises

1. Declare `int x;` and assign it later. Find the two steps in lldb.
2. Change `price` at runtime to `0.01`.
3. Patch the `age` initializer to `0` and observe the output.
4. Explain why `double price` uses four `mov`/`movk` instructions.

---

**Next:** [Chapter 9 — C++ Variables: Multiple Variables](chapter-09-cpp-variables-multiple.md)
