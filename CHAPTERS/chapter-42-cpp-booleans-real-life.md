# Chapter 42 — C++ Booleans: Real-Life Example

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_booleans.asp> (Real-Life Example)
>
> **Learning objectives**
> - Use booleans for real checks such as age limits.
> - See a runtime comparison (`subs` + `cset`).
> - Patch the comparison in Ghidra and re-sign.

---

## Part A — The Lesson

A common use of booleans is a condition:

```cpp
int age = 20;
bool isAdult = (age >= 18);

if (isAdult) {
    cout << "You are an adult";
}
```

The comparison `age >= 18` produces a boolean. The same idea applies to:

- `isLoggedIn`
- `isGameOver`
- `hasPermission`
- `isValid`

---

## Part B — Build and Run

Use `book/examples/ch42/bool_real_life.cpp`:

```cpp
int age = 20;
bool isAdult = (age >= 18);
cout << "Age: " << age << endl;
cout << "Adult: " << isAdult << endl;
```

Build and run:

```sh
cd book/examples/ch42
clang++ -g -O0 -o bool_real_life bool_real_life.cpp
./bool_real_life
```

Output:

```
Age: 20
Adult: 1
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch42
lldb ./bool_real_life
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) disassemble --name main
```

Key instructions:

```
0x100000500  mov   w8, #0x14        ; age = 20
0x100000504  stur  w8, [x29, #-0x8]
0x100000508  ldur  w8, [x29, #-0x8]
0x10000050c  subs  w8, w8, #0x12    ; age - 18
0x100000510  cset  w8, ge           ; isAdult = (age >= 18)
0x100000514  sturb w8, [x29, #-0x9]
```

### Change at runtime

```
(lldb) expression age = 15
(lldb) continue
```

Output:

```
Age: 15
Adult: 0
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
2. Directory `~/book`, name `ch42`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch42/bool_real_life`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `bool_real_life`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `Adult: `.
2. Follow the reference to `main`.

### Step 6: Patch the comparison

1. Press `G` → `0x100000510`.
2. Right-click `cset w8, ge`.
3. **Patch Instruction** → `cset w8, lt`.
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch42/bool_real_life-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch42
chmod +x bool_real_life-patched
codesign --remove-signature bool_real_life-patched
codesign -s - bool_real_life-patched
xattr -d com.apple.quarantine bool_real_life-patched 2>/dev/null
./bool_real_life-patched
```

Output:

```
Age: 20
Adult: 0
```

---

## Key takeaways

- Real checks use comparisons that produce booleans.
- `subs` sets flags; `cset` materializes `1`/`0`.
- Patching the condition changes the decision.
- Re-sign after patching.

---

## Exercises

1. Patch `subs w8, w8, #0x12` to `#0x19` (25). What is `Adult` for age 20?
2. Patch `cset ge` to `cset gt`.
3. Change `age` at runtime to 18 and check the boundary.
4. Why is `>=` `cset ge` rather than `cset gt`?

---

**Next:** [Chapter 43 — C++ If...Else: if](chapter-43-cpp-if-else-if.md)
