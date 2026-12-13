# Chapter 24 — C++ Operators: Assignment

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_operators_assignment.asp>
>
> **Learning objectives**
> - Use `=`, `+=`, `-=`, `*=`, `/=`, `%=`.
> - See compound assignment as load/operate/store.
> - Patch `+=` into `-=` in Ghidra and re-sign.

---

## Part A — The Lesson

Basic assignment:

```cpp
int x = 5;
```

Compound assignment:

```cpp
int z = 5;
z += 2;   // z = z + 2
z -= 1;   // z = z - 1
z *= 3;   // z = z * 3
z /= 2;   // z = z / 2
z %= 4;   // z = z % 4
```

Each compound operator is “load, operate, store”. At `-O0` the compiler often
keeps the value in a register between operations.

---

## Part B — Build and Run

Use `book/examples/ch22/operators.cpp`:

```cpp
int z = 5;
z += 2;
z *= 3;
cout << "z = " << z << endl;
```

Build and run:

```sh
cd book/examples/ch22
clang++ -g -O0 -o operators operators.cpp
./operators
```

Output includes:

```
z = 21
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

Look for:

```
0x1000005f4  mov  w8, #0x5
0x1000005f8  stur w8, [x29, #-0x10]   ; z = 5
0x1000005fc  ldur w8, [x29, #-0x10]
0x100000600  add  w8, w8, #0x2        ; z += 2
0x100000604  stur w8, [x29, #-0x10]
0x100000608  ldur w8, [x29, #-0x10]
0x10000060c  mul  w8, w8, w9          ; z *= 3
0x100000610  stur w8, [x29, #-0x10]
```

Change `z` at runtime:

```
(lldb) expression z = 10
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
2. Directory `~/book`, name `ch24`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch22/operators`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `operators`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `z = `.
2. Follow the reference to `main`.

### Step 6: Patch `+=` into `-=`

1. Press `G` → `0x100000600`.
2. Right-click `add w8, w8, #0x2`.
3. **Patch Instruction** → `sub w8, w8, #0x2`.
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch22/operators-assign-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch22
chmod +x operators-assign-patched
codesign --remove-signature operators-assign-patched
codesign -s - operators-assign-patched
xattr -d com.apple.quarantine operators-assign-patched 2>/dev/null
./operators-assign-patched
```

Output:

```
z = 9
```

`z` went from `5` to `3` to `9` instead of `5` to `7` to `21`.

---

## Key takeaways

- Compound assignment is load/operate/store.
- `+=` compiles to `add`; `-=` compiles to `sub`.
- Patching the operation changes the compound assignment.
- Re-sign after patching.

---

## Exercises

1. Patch `mul` to `add` for `z *= 3`.
2. Add `z /= 2;` and find the `sdiv`.
3. Change `z` at runtime after `+=`.
4. Explain why `z += 2` needs `ldur` and `stur`.

---

**Next:** [Chapter 25 — C++ Operators: Comparison](chapter-25-cpp-operators-comparison.md)
