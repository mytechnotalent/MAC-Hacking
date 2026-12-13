# Chapter 96 — C++ Encapsulation

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_encapsulation.asp>
>
> **Learning objectives**
> - Hide data behind `private` and expose safe methods.
> - See a validation branch in assembly.
> - Change an argument at runtime to cross the guard.
> - Invert the guard in Ghidra and re-sign.

---

## Part A — The Lesson

**Encapsulation** means keeping an object's data private and letting
only methods change it. The methods can validate input:

```cpp
class Account {
private:
    int balance;

public:
    Account() { balance = 0; }

    void deposit(int amount) {
        if (amount < 0) {
            cout << "Rejected" << endl;
            return;
        }
        balance += amount;
        cout << "Balance: " << balance << endl;
    }
};
```

`balance` cannot be set to an arbitrary value from outside. Every
change goes through `deposit`, which rejects negative amounts.

The check `amount < 0` compiles into a sign-bit test:

```
0x10000057c  ldur  w8, [x29, #-0xc]      ; amount
0x100000580  tbz   w8, #0x1f, 0x1000005ac ; if bit 31 clear, accept
0x100000584  b     0x100000588           ; else reject
0x100000588  adrp  x0, 4 ; 0x100004000
0x100000590  adrp  x1, 1 ; 0x100001000
0x100000594  add   x1, x1, #0x1a0        ; "Rejected"
```

`tbz w8, #0x1f` means "test bit 31 and branch if it is zero". Bit 31
is the sign bit of a 32-bit integer, so this is exactly `amount >= 0`.

The patch is a single bit: `tbz` and `tbnz` differ in bit 24 of the
instruction word.

---

## Part B — Build and Run

Use `book/examples/ch96/encapsulation.cpp`:

```cpp
int main() {
    Account a;
    a.deposit(50);
    a.deposit(-20);
    return 0;
}
```

Build and run:

```sh
cd book/examples/ch96
clang++ -g -O0 -o encapsulation encapsulation.cpp
./encapsulation
```

Output:

```
Balance: 50
Rejected
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch96
lldb ./encapsulation
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
```

The first stop is `main` entry. Continue to the line breakpoint:

```
(lldb) breakpoint set --file encapsulation.cpp --line 14
Breakpoint 2: where = encapsulation`Account::deposit(int) + 28 at encapsulation.cpp:14:13, address = 0x000000010000057c
(lldb) continue
```

```
...
-> 14  	        if (amount < 0) {
```

```
(lldb) frame variable amount
```

```
(int) amount = 50
```

### Disassemble

```
(lldb) disassemble --name main
```

```
0x100000508  bl    0x100000534    ; Account::Account()
0x100000510  mov   w1, #0x32       ; 50
0x100000514  bl    0x10000105c    ; Account::deposit(int)
0x10000051c  mov   w1, #-0x14      ; -20
0x100000520  bl    0x10000105c    ; Account::deposit(int)
```

Inside the method:

```
(lldb) disassemble --name 'Account::deposit(int)'
```

```
0x10000057c  ldur  w8, [x29, #-0xc]
0x100000580  tbz   w8, #0x1f, 0x1000005ac
0x100000584  b     0x100000588
0x1000005ac  ldr   x9, [sp, #0x8]        ; accepted path
0x1000005b8  add   w8, w8, w10
```

### Change an argument at runtime

```
(lldb) expression amount = 10
(lldb) continue
```

Output:

```
Balance: 10
```

The breakpoint is hit again for the second call:

```
(lldb) frame variable amount
```

```
(int) amount = -20
```

```
(lldb) continue
```

Output:

```
Rejected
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
2. Directory `~/book`, name `ch96`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch96/encapsulation`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `encapsulation`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find the guard

1. **Window → Defined Strings** → filter `Rejected`.
2. Follow the reference into `Account::deposit(int)` (`0x100000560`).
3. The branch is at `0x100000580`.

### Step 6: Invert the validation

1. Press `G` → `0x100000580`.
2. Right-click `tbz w8, #0x1f, 0x1000005ac`.
3. **Patch Instruction** → `tbnz w8, #0x1f, 0x1000005ac`.
4. Press Enter.

The Python equivalent flips bit 24:

```python
word = 0x36F80168 ^ (1 << 24)      # 0x37F80168
data[0x580:0x584] = word.to_bytes(4, "little")
```

After the patch, the positive deposit falls through to `Rejected`, and
the negative deposit takes the accepted path and prints a negative
balance.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch96/encapsulation-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch96
chmod +x encapsulation-patched
codesign --remove-signature encapsulation-patched
codesign -s - encapsulation-patched
xattr -d com.apple.quarantine encapsulation-patched 2>/dev/null
./encapsulation-patched
```

Output:

```
Rejected
Balance: -20
```

---

## Key takeaways

- Encapsulation is enforced by the compiler and by the methods' logic.
- `amount < 0` becomes a test of bit 31.
- `tbz` and `tbnz` differ by one bit and invert a guard.
- Inverting validation lets invalid data through.

---

## Exercises

1. Change the threshold from `0` to `10`.
2. Patch the `Rejected` string to `Denied`.
3. Set `amount` to `0` at runtime and observe the boundary.
4. Why is a sign-bit test cheaper than a comparison against zero?

---

**Next:** [Chapter 97 — C++ Friend Functions](chapter-97-cpp-friend-functions.md)
