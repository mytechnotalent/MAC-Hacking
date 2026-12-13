# Chapter 35 — C++ Strings: User Input Strings

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_strings_input.asp>
>
> **Learning objectives**
> - Read a full line with `getline`.
> - Compare `cin >>` and `getline`.
> - Inspect the input string in lldb.
> - Patch the greeting in Ghidra and re-sign.

---

## Part A — The Lesson

`cin >>` reads one word and stops at whitespace:

```cpp
string name;
cin >> name;      // "Cora" from "Cora the Great"
```

`getline` reads the rest of the line, including spaces:

```cpp
string fullName;
getline(cin, fullName);   // "Cora the Great"
```

If you mix `cin >>` and `getline`, consume the leftover newline:

```cpp
cin.ignore();
getline(cin, fullName);
```

---

## Part B — Build and Run

Use `book/examples/ch35/input_string.cpp`:

```cpp
#include <iostream>
#include <string>
using namespace std;

int main() {
    string fullName;
    cout << "Enter your full name: ";
    getline(cin, fullName);
    cout << "Hello " << fullName << endl;
    return 0;
}
```

Create input:

```sh
printf 'Cora the Great\n' > book/examples/ch35/input.txt
```

Build and run:

```sh
cd book/examples/ch35
clang++ -g -O0 -o input_string input_string.cpp
./input_string < input.txt
```

Output:

```
Enter your full name: Hello Cora the Great
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch35
lldb ./input_string
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) process launch --stdin input.txt
```

### Step 1: Disassemble

```
(lldb) disassemble --name main
```

Look for:

```
bl  std::getline
bl  operator<<(char*)
```

### Step 2: Inspect the input string

Set a breakpoint after `getline` (find the line after it in the source, or set
a breakpoint at the `operator<<` call). Then:

```
(lldb) frame variable fullName
```

```
(std::string) fullName = "Cora the Great"
```

### Step 3: Change the greeting

The literal `"Hello "` is at `0x10000349f`:

```
(lldb) memory write 0x10000349f 0x48 0x6f 0x77 0x64 0x79 0x20
(lldb) continue
```

Output:

```
Howdy Cora the Great
```

### Step 4: Quit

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
2. Directory `~/book`, name `ch35`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch35/input_string`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `input_string`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `"Hello "`

1. **Window → Defined Strings** → filter `Hello`.
2. Double-click `"Hello "` at `0x10000349f`.

### Step 6: Patch `"Hello "` to `"Howdy "`

1. Press `G` → `0x10000349f`.
2. Select 6 bytes.
3. Right-click → **Patch Data…**.
4. Write:

   ```
   48 6f 77 64 79 20
   ```

5. Click **OK**.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch35/input_string-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch35
chmod +x input_string-patched
codesign --remove-signature input_string-patched
codesign -s - input_string-patched
xattr -d com.apple.quarantine input_string-patched 2>/dev/null
./input_string-patched < input.txt
```

Output:

```
Enter your full name: Howdy Cora the Great
```

---

## Key takeaways

- `getline` reads a full line including spaces.
- `cin >>` reads one word.
- The input is stored in a `std::string` on the stack.
- Patching the greeting literal changes the output.
- Re-sign after patching.

---

## Exercises

1. Replace `getline` with `cin >>` and see what happens to `"Cora the Great"`.
2. Patch the prompt `"Enter your full name: "`.
3. Change the input file and observe the output.
4. Why is `cin.ignore()` needed after `cin >>`?

---

**Next:** [Chapter 36 — C++ Strings: Omitting Namespace](chapter-36-cpp-strings-omitting-namespace.md)
