# Chapter 95 — C++ Access Specifiers

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_access_specifiers.asp>
>
> **Learning objectives**
> - Use `public`, `private`, and `protected`.
> - See that access control is a compile-time rule.
> - Read a private member with the debugger and with a patch.
> - Patch a private initial value in Ghidra and re-sign.

---

## Part A — The Lesson

C++ classes have three access regions:

| Specifier | Who can access |
|---|---|
| `public` | Any code |
| `private` | Only the class itself (and friends) |
| `protected` | The class and its derived classes |

```cpp
class Account {
private:
    int balance;

public:
    Account() {
        balance = 100;
    }

    int getBalance() {
        return balance;
    }
};

int main() {
    Account a;
    cout << "Balance: " << a.getBalance() << endl;
}
```

`a.balance` would be a compile error outside the class, but the field
still exists in memory. Access specifiers change what the compiler
*allows you to write*; they do not encrypt or hide the bytes.

That is why a debugger can show `balance = 100` and why a patch can
change the constructor's immediate. Reverse engineers routinely ignore
`private` and read the layout directly.

The getter is a normal method:

```
Account::Account()   -> __ZN7AccountC1Ev
Account::getBalance()-> __ZN7Account10getBalanceEv
```

---

## Part B — Build and Run

Use `book/examples/ch95/access_specifiers.cpp`:

```cpp
class Account {
private:
    int balance;

public:
    Account() { balance = 100; }
    int getBalance() { return balance; }
};

int main() {
    Account a;
    cout << "Balance: " << a.getBalance() << endl;
    return 0;
}
```

Build and run:

```sh
cd book/examples/ch95
clang++ -g -O0 -o access_specifiers access_specifiers.cpp
./access_specifiers
```

Output:

```
Balance: 100
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch95
lldb ./access_specifiers
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
```

The first stop is `main` entry. Continue to the line breakpoint:

```
(lldb) breakpoint set --file access_specifiers.cpp --line 20
Breakpoint 2: where = access_specifiers`main + 36 at access_specifiers.cpp:20:10, address = 0x000000010000050c
(lldb) continue
```

The debugger does not enforce `private`:

```
(lldb) frame variable a
```

```
(Account) a = (balance = 100)
```

```
(lldb) expression a.balance
```

```
(int) $0 = 100
```

### Disassemble

```
(lldb) disassemble --name main
```

```
0x10000052c  bl    0x100001000    ; Account::getBalance()
```

The constructor writes the private field:

```
0x100000664  Account::Account():
0x10000066c  ldr   x0, [sp, #0x8]
0x100000670  mov   w8, #0x64       ; 100
0x100000674  str   w8, [x0]        ; this->balance
```

### Change the private field at runtime

```
(lldb) expression a.balance = 500
(lldb) continue
```

Output:

```
Balance: 500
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
2. Directory `~/book`, name `ch95`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch95/access_specifiers`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `access_specifiers`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `Balance: `.
2. Follow the reference to `main`.
3. The constructor is `Account::Account()` at `0x100000664`.

### Step 6: Patch `balance = 100` to `999`

1. Press `G` → `0x100000670`.
2. Right-click `mov w8, #0x64`.
3. **Patch Instruction** → `mov w8, #0x3e7`.
4. Press Enter.

The Python equivalent:

```python
data[0x670:0x674] = bytes.fromhex("e87c8052")   # mov w8, #0x3e7
```

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch95/access_specifiers-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch95
chmod +x access_specifiers-patched
codesign --remove-signature access_specifiers-patched
codesign -s - access_specifiers-patched
xattr -d com.apple.quarantine access_specifiers-patched 2>/dev/null
./access_specifiers-patched
```

Output:

```
Balance: 999
```

---

## Key takeaways

- Access specifiers are checked by the compiler, not by the CPU.
- Private members keep their names in the debug information.
- A getter still loads the field from a known offset.
- Patching the constructor changes the private state for every object.

---

## Exercises

1. Make `balance` public and compare the generated code.
2. Add a `protected` member and find its offset.
3. Break in `getBalance()` and print `this`.
4. Why does `a.balance = 500` work in LLDB but not in source?

---

**Next:** [Chapter 96 — C++ Encapsulation](chapter-96-cpp-encapsulation.md)
