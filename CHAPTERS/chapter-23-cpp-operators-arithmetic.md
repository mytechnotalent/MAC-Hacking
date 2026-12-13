# Chapter 23 — C++ Operators: Arithmetic

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_operators_arithmetic.asp>
>
> **Learning objectives**
> - Use `+`, `-`, `*`, `/`, `%`, `++`, `--`.
> - See each arithmetic operator as instructions.
> - Patch multiplication into addition in Ghidra and re-sign.

---

## Part A — The Lesson

| Operator | Meaning | Example |
|---|---|---|
| `+` | add | `x + y` |
| `-` | subtract | `x - y` |
| `*` | multiply | `x * y` |
| `/` | divide | `x / y` |
| `%` | remainder | `x % y` |
| `++` | increment | `x++` |
| `--` | decrement | `x--` |

Integer division truncates toward zero. Modulo is the remainder.

```cpp
int x = 10, y = 3;
cout << x + y;   // 13
cout << x / y;   // 3
cout << x % y;   // 1
```

---

## Part B — Build and Run

Use `book/examples/ch22/operators.cpp` and run it:

```sh
cd book/examples/ch22
clang++ -g -O0 -o operators operators.cpp
./operators
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch22
lldb ./operators
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) disassemble --name main
```

Relevant instructions:

```
0x10000052c  add  w1, w8, w9    ; x + y
0x10000055c  subs w1, w8, w9    ; x - y
0x100000584  mul  w1, w8, w9    ; x * y
0x1000005ac  sdiv w1, w8, w9    ; x / y
0x1000005d4  sdiv w9, w8, w10   ; x % y
0x1000005d8  mul  w9, w9, w10
0x1000005dc  subs w1, w8, w9
```

Change `x` and `y` at runtime:

```
(lldb) expression x = 20
(lldb) expression y = 6
(lldb) continue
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
2. Directory `~/book`, name `ch23`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch22/operators`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `operators`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `x * y`.
2. Follow the reference to `main`.

### Step 6: Patch `mul` to `add`

1. Press `G` → `0x100000584`.
2. Right-click `mul w1, w8, w9`.
3. **Patch Instruction** → `add w1, w8, w9`.
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch22/operators-arith-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch22
chmod +x operators-arith-patched
codesign --remove-signature operators-arith-patched
codesign -s - operators-arith-patched
xattr -d com.apple.quarantine operators-arith-patched 2>/dev/null
./operators-arith-patched
```

Output:

```
x + y = 13
x - y = 7
x * y = 13
x / y = 3
x % y = 1
```

---

## Key takeaways

- `+` is `add`, `-` is `sub`/`subs`, `*` is `mul`, `/` is `sdiv`.
- `%` is computed with `sdiv`, `mul`, `subs`.
- Patching `mul` to `add` changes multiplication into addition.

---

## Exercises

1. Patch `add` to `mul` for `x + y`.
2. Patch `sdiv` to `mul` for `x / y`.
3. Explain the three instructions used for `%`.
4. Change `y` to `0` at runtime. What happens on `/` and `%`?

---

**Next:** [Chapter 24 — C++ Operators: Assignment](chapter-24-cpp-operators-assignment.md)
