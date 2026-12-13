# Chapter 83 — C++ Function Parameters: Real-Life Example

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_function_reallife.asp>
>
> **Learning objectives**
> - Use a function for a real calculation (sales tax).
> - Call the same function more than once with the same variables.
> - See integer multiply and divide in the callee.
> - Patch a tax rate in Ghidra and re-sign.

---

## Part A — The Lesson

Functions keep a calculation in one place. A small shop program can compute
tax and reuse the function for the total:

```cpp
int tax(int amount, int percent) {
    return amount * percent / 100;
}

int price = 200;
int rate = 8;

cout << "Tax: " << tax(price, rate) << endl;
cout << "Total: " << price + tax(price, rate) << endl;
```

Because `price` and `rate` are ordinary `int` variables, both calls receive
copies of the same values. The function does not remember anything between
calls.

Integer arithmetic truncates: `200 * 8 / 100` is `16`, and
`200 * 25 / 100` is `50`.

---

## Part B — Build and Run

Use `book/examples/ch83/real_life.cpp`:

```cpp
int tax(int amount, int percent) {
    return amount * percent / 100;
}

int main() {
    int price = 200;
    int rate = 8;
    cout << "Tax: " << tax(price, rate) << endl;
    cout << "Total: " << price + tax(price, rate) << endl;
    return 0;
}
```

Build and run:

```sh
cd book/examples/ch83
clang++ -g -O0 -o real_life real_life.cpp
./real_life
```

Output:

```
Tax: 16
Total: 216
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch83
lldb ./real_life
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) breakpoint set --name tax
(lldb) run
(lldb) disassemble --name main
```

`main` stores both variables, then passes them twice:

```
0x100000528  mov  w8, #0xc8       ; price = 200
0x10000052c  stur w8, [x29, #-0x8]
0x100000530  mov  w8, #0x8        ; rate = 8
0x100000534  stur w8, [x29, #-0xc]
...
0x100000554  ldur w0, [x29, #-0x8]
0x100000558  ldur w1, [x29, #-0xc]
0x10000055c  bl   0x1000004e8     ; tax(price, rate)
...
0x1000005a0  bl   0x1000004e8     ; tax(price, rate) again
```

The callee:

```
0x1000004e8  sub  sp, sp, #0x10
0x1000004ec  str  w0, [sp, #0xc]  ; amount
0x1000004f0  str  w1, [sp, #0x8]  ; percent
0x1000004f8  ldr  w9, [sp, #0x8]
0x1000004fc  mul  w8, w8, w9
0x100000500  mov  w9, #0x64       ; 100
0x100000504  sdiv w0, w8, w9
0x10000050c  ret
```

Continue to the first call:

```
(lldb) continue
(lldb) frame variable
```

```
(int) amount = 200
(int) percent = 8
```

Change the parameter copy:

```
(lldb) expression percent = 25
(lldb) breakpoint disable 2
(lldb) continue
```

Output:

```
Tax: 50
Total: 216
```

This is an important result. The first call uses `25`, but the second call
reads `rate` from `main`, which is still `8`. Changing a parameter does not
change the caller's variable. Quit:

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
2. Directory `~/book`, name `ch83`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch83/real_life`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `real_life`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `Tax: `.
2. Follow the reference to `main`, then follow the calls to `tax`.

### Step 6: Patch the tax rate

1. Press `G` → `0x100000530`.
2. Right-click `mov w8, #0x8`.
3. **Patch Instruction** → `mov w8, #0x19` (25).
4. Press Enter.

Because this changes `rate` itself, both calls now use `25`.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch83/real_life-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch83
chmod +x real_life-patched
codesign --remove-signature real_life-patched
codesign -s - real_life-patched
xattr -d com.apple.quarantine real_life-patched 2>/dev/null
./real_life-patched
```

Verified output:

```
Tax: 50
Total: 250
```

### Command-line check of the same bytes

```sh
python3 - <<'EOF'
import struct
d = bytearray(open("real_life", "rb").read())
d[0x530:0x534] = struct.pack("<I", 0x52800328)  # mov w8, #0x19
open("real_life-patched", "wb").write(d)
EOF
```

---

## Key takeaways

- A function can be called repeatedly with the same values.
- Parameters are copies; caller variables are unchanged by the callee.
- Integer `*` and `/` map to `mul` and `sdiv`.
- Patching the stored rate changes every call; patching a parameter changes one.

---

## Exercises

1. Patch `price` from `200` to `500`.
2. Patch the divisor `100` at `0x100000500` to `10`.
3. Change `percent` at runtime on both calls and compare `Tax` and `Total`.
4. Why is the result of `sdiv` truncated toward zero?

---

**Next:** [Chapter 84 — C++ Function Overloading](chapter-84-cpp-function-overloading.md)
