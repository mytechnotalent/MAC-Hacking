# Chapter 49 — C++ If...Else: Real-Life Examples

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_conditions_reallife.asp>
>
> **Learning objectives**
> - Apply `if`, `else if`, and `else` to a realistic price rule.
> - See a three-way decision and where each result is stored.
> - Change the customer age at runtime and watch the price change.
> - Patch the senior boundary in Ghidra and re-sign.

---

## Part A — The Lesson

Real programs use conditions to choose prices, permissions, messages, and
error paths. A ticket counter is a small example with three age bands:

```cpp
int age = 65;
int price;

if (age < 12) {
    price = 5;        // child
} else if (age < 65) {
    price = 20;       // adult
} else {
    price = 15;       // senior
}
```

The tests are ordered. Age 65 fails `age < 12` and `age < 65`, so it reaches
the final `else` and costs 15.

Each branch assigns a different constant to the same local variable. The
program then prints both the input and the result, which makes the decision
easy to verify.

This pattern appears in:

- discount and tax rules
- access levels
- shipping costs
- form validation

When the number of bands grows, a `switch` or a table may be cleaner, but a
short chain like this is normal production code.

---

## Part B — Build and Run

Use `book/examples/ch49/real_life.cpp`:

```cpp
int age = 65;
int price;
if (age < 12) {
    price = 5;
} else if (age < 65) {
    price = 20;
} else {
    price = 15;
}
cout << "Age: " << age << endl;
cout << "Ticket price: " << price << endl;
```

Build and run:

```sh
cd book/examples/ch49
clang++ -g -O0 -o real_life real_life.cpp
./real_life
```

Output:

```
Age: 65
Ticket price: 15
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch49
lldb ./real_life
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) next
(lldb) frame variable
(lldb) disassemble --name main
```

`frame variable`:

```
(int) age = 65
(int) price = 1
```

`price` has no initializer and has not been assigned yet, so the value shown
is leftover stack data. Only `age` is meaningful at this stop; the `price`
value can differ between runs.

Key instructions:

```
0x1000004f8  mov   w8, #0x41        ; age = 65
0x100000504  subs  w8, w8, #0xc     ; age - 12
0x100000508  b.ge  0x10000051c      ; age >= 12 -> next band
0x100000510  mov   w8, #0x5         ; child price
0x10000051c  ldur  w8, [x29, #-0x8]
0x100000520  subs  w8, w8, #0x41    ; age - 65
0x100000524  b.ge  0x100000538      ; age >= 65 -> senior
0x10000052c  mov   w8, #0x14        ; adult price 20
0x100000538  mov   w8, #0xf         ; senior price 15
```

### Change at runtime

```
(lldb) expression age = 30
(lldb) continue
```

Output:

```
Age: 30
Ticket price: 20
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
2. Directory `~/book`, name `ch49`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch49/real_life`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `real_life`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `Ticket price`.
2. Follow the reference to `main`.

### Step 6: Patch the senior boundary

At `0x100000520` the program computes `age - 65`. Raising 65 to 70 makes an
age of 65 fall into the adult band instead of the senior band.

1. Press `G` → `0x100000520`.
2. Right-click `subs w8, w8, #0x41`.
3. **Patch Instruction** → `subs w8, w8, #0x46`.
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch49/real_life-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch49
chmod +x real_life-patched
codesign --remove-signature real_life-patched
codesign -s - real_life-patched
xattr -d com.apple.quarantine real_life-patched 2>/dev/null
./real_life-patched
```

Output:

```
Age: 65
Ticket price: 20
```

Verify the patched instruction:

```sh
otool -tV real_life-patched | grep 100000520
```

```
0000000100000520	subs	w8, w8, #0x46
```

---

## Key takeaways

- A three-band rule is an ordered `if` / `else if` / `else` chain.
- Each band writes a constant to the same result variable.
- The order of the tests defines which band wins.
- Changing one boundary moves values between two price bands.

---

## Exercises

1. Patch the child boundary at `0x100000504` from 12 to 70. What does age 65
   cost?
2. Set `age = 10` at runtime. What price prints?
3. Change the senior price constant to 0 and run the patched binary.
4. Explain why `price` is uninitialized at the first breakpoint.

---

**Next:** [Chapter 50 — C++ Switch](chapter-50-cpp-switch.md)
