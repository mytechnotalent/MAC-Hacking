# Chapter 13 — C++ User Input

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_user_input.asp>
>
> **Learning objectives**
> - Read numbers and strings with `cin`.
> - Use `cin >>` and `getline`.
> - Understand whitespace and the input buffer.
> - See how input calls appear in assembly.
> - Inspect input variables in lldb and patch prompts in Ghidra.

---

## Part A — The C++ Lesson

### 1. `cin` and `>>`

`cin` is the standard input stream. The `>>` operator extracts data from it:

```cpp
int age;
cin >> age;
```

The program waits for the user to type something and press Enter.

### 2. Reading multiple values

```cpp
int x, y;
cin >> x >> y;
```

You can type both values separated by whitespace:

```
10 20
```

### 3. Reading strings

`cin >>` reads a **single word** and stops at whitespace:

```cpp
string name;
cin >> name;
```

If the user types `Cora the Great`, `name` becomes `"Cora"`; the rest stays in
the input buffer.

### 4. Reading a full line

To read a whole line (including spaces), use `getline`:

```cpp
string fullName;
getline(cin, fullName);
```

### 5. Mixing `cin >>` and `getline`

`cin >>` leaves the newline character in the buffer. If you call `getline`
immediately after, it may read an empty line. Clear it first:

```cpp
cin.ignore();
getline(cin, fullName);
```

### 6. Input is just a function call

At the machine level, `cin >> age` is a call to `std::operator>>`. The value is
written into the variable’s memory (usually a stack slot). Input is not magic;
it is a library call that fills memory.

---

## Part B — Build and Run

Create `book/examples/ch06/input.cpp`:

```cpp
#include <iostream>
#include <string>
using namespace std;

int main() {
    int age;
    cout << "Enter your age: ";
    cin >> age;
    cout << "You are " << age << " years old." << endl;

    string name;
    cout << "Enter your name: ";
    cin >> name;
    cout << "Hello " << name << endl;

    cin.ignore();
    string fullName;
    cout << "Enter your full name: ";
    getline(cin, fullName);
    cout << "Full name: " << fullName << endl;

    return 0;
}
```

Create an input file so the program runs non-interactively:

```sh
printf '25\nCora\nCora the Great\n' > book/examples/ch06/input.txt
```

Build and run:

```sh
cd book/examples/ch06
clang++ -g -O0 -o input input.cpp
./input < input.txt
```

Output:

```
Enter your age: You are 25 years old.
Enter your name: Hello Cora
Enter your full name: Full name: Cora the Great
```

(The prompts and answers appear on the same line because output is buffered;
the values are correct.)

---

## Part C — LLDB Hacking

lldb can feed a file to the program’s standard input:

```sh
lldb ./input
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --file input.cpp --line 9
(lldb) process launch --stdin input.txt
```

Line 9 is the `cout` after `cin >> age`. At the breakpoint:

```
(lldb) frame variable
```

```
(int) age = 25
(std::string) name = ""
(std::string) fullName = ""
```

`age` already contains the value read from input.

### 1. Disassemble the input call

```
(lldb) disassemble --name main
```

Look for calls near the prompt:

```
adrp x1, ...        ; "Enter your age: "
bl   operator<<     ; print prompt
...
bl   operator>>     ; read int into age
```

The `cin >> age` statement becomes a `bl` to `operator>>`, which writes into the
stack slot for `age`.

### 2. Change the input variable

At the breakpoint:

```
(lldb) expression age = 99
(lldb) continue
```

Output:

```
You are 99 years old.
```

The input was `25`, but we overwrote it in memory. The program prints whatever
is in the variable, not what the user typed.

### 3. Watch the full-line read

Set a breakpoint after `getline`:

```
(lldb) breakpoint set --file input.cpp --line 21
(lldb) continue
(lldb) frame variable fullName
```

```
(std::string) fullName = "Cora the Great"
```

`getline` filled the string object with the entire line.

---

## Part D — Ghidra Static Hacking

### 1. Import and find `main`

1. Import `input` into Ghidra and analyze.
2. **Window → Defined Strings** → filter for `Enter your age`.
3. Follow the reference to `main`.
4. The decompiler shows calls like:

   ```c
   std::operator<<(std::cout, "Enter your age: ");
   std::operator>>(std::cin, &age);
   std::operator<<(std::cout, "You are ");
   std::operator<<(std::cout, age);
   ```

### 2. Find the variables

In the decompiler, `age` is a local `int`; `name` and `fullName` are
`std::string` objects. Follow their addresses into the stack frame.

### 3. Patch a prompt

`"Enter your age: "` is 16 characters. Replace it with another 16-character
string, such as `"Enter your age? "` (same length). In Ghidra:

1. Press `G` → the address of the string (from Defined Strings).
2. Select the 16 bytes.
3. Right-click → **Patch Data…**.
4. Change the colon (`0x3a`) to a question mark (`0x3f`).
5. Export as **Original File**, re-sign, run:

   ```sh
   chmod +x input-patched
   codesign --remove-signature input-patched
   codesign -s - input-patched
   ./input-patched < input.txt
   ```

The prompt now reads `Enter your age? `.

### 4. Patch the greeting

`"Hello "` is 6 characters. Replace it with `"Howdy "` (6 characters). The
output becomes:

```
Howdy Cora
```

---

## Part E — What input teaches us

- `cin >> x` is a function call that writes to memory.
- The input value lives in a normal variable (usually a stack slot).
- `cin >>` stops at whitespace; `getline` reads the rest of the line.
- `cin.ignore()` consumes the leftover newline.
- In a debugger, you can change the variable after input and before it is used.
- In a binary, you can patch prompts and messages, or patch the code that
  processes input.

---

## Exercises

1. Enter a name with a space using `cin >> name`. What does the program print?
   Why?
2. Remove `cin.ignore()` and run the program. What happens to `fullName`?
3. In lldb, change `age` to a negative number and continue. Does the program
   accept it?
4. Patch the prompt `"Enter your name: "` to a different 17-character string.
5. Find the `operator>>` call in Ghidra and identify which stack slot receives
   the integer.

---

**Next:** Chapter 14 — C++ Data Types: Basic Data Types
