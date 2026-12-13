# Chapter 79 — C++ Function Parameters: Return Values

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_function_return.asp>
>
> **Learning objectives**
> - Return a value from a function with `return`.
> - Use a function result in an expression.
> - See the return value arrive in `w0`.
> - Patch the returned constant in Ghidra and re-sign.

---

## Part A — The Lesson

A function declares its return type before its name:

```cpp
int clampScore(int score) {
    if (score > 100) {
        return 100;
    }
    return score;
}
```

`return` does two things:

1. It computes the value.
2. It leaves the function immediately.

For an `int` return, Apple Silicon uses `w0`. A `void` function has no
meaningful return value, though it still executes `ret`.

Because a function returns only one value, callers often combine a function
with other expressions:

```cpp
cout << "clampScore(120): " << clampScore(120) << endl;
```

The compiler calls `clampScore`, then passes `w0` to the stream operator.

---

## Part B — Build and Run

Use `book/examples/ch79/return_values.cpp`:

```cpp
int clampScore(int score) {
    if (score > 100) {
        return 100;
    }
    return score;
}

int main() {
    cout << "clampScore(120): " << clampScore(120) << endl;
    cout << "clampScore(80): " << clampScore(80) << endl;
    return 0;
}
```

Build and run:

```sh
cd book/examples/ch79
clang++ -g -O0 -o return_values return_values.cpp
./return_values
```

Output:

```
clampScore(120): 100
clampScore(80): 80
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch79
lldb ./return_values
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) breakpoint set --name clampScore
(lldb) run
(lldb) disassemble --name main
```

The call sites:

```
0x100000558  mov  w0, #0x78       ; 120
0x10000055c  bl   0x1000004e8     ; call clampScore
...
0x100000590  mov  w0, #0x50       ; 80
0x100000594  bl   0x1000004e8     ; call clampScore
```

The function:

```
0x1000004e8  sub  sp, sp, #0x10
0x1000004ec  str  w0, [sp, #0x8]  ; score
0x1000004f0  ldr  w8, [sp, #0x8]
0x1000004f4  subs w8, w8, #0x64   ; compare with 100
0x1000004f8  b.le 0x10000050c     ; score <= 100 -> return score
0x100000500  mov  w8, #0x64       ; cap = 100
0x100000504  str  w8, [sp, #0xc]
0x100000508  b    0x100000518
0x10000050c  ldr  w8, [sp, #0x8]
0x100000510  str  w8, [sp, #0xc]
0x100000518  ldr  w0, [sp, #0xc]  ; return value in w0
0x100000520  ret
```

Continue to the first call:

```
(lldb) continue
(lldb) frame variable
```

```
(int) score = 120
```

Change the input before the comparison runs:

```
(lldb) expression score = 75
(lldb) breakpoint disable 2
(lldb) continue
```

Output:

```
clampScore(120): 75
clampScore(80): 80
```

The printed label still says `120` because it is a string literal; only the
argument changed. Quit:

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
2. Directory `~/book`, name `ch79`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch79/return_values`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `return_values`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `clampScore(120): `.
2. Follow the reference to `main`, then follow the call to `clampScore`.

### Step 6: Patch the returned cap

1. Press `G` → `0x100000500`.
2. Right-click `mov w8, #0x64`.
3. **Patch Instruction** → `mov w8, #0x32` (50).
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch79/return_values-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch79
chmod +x return_values-patched
codesign --remove-signature return_values-patched
codesign -s - return_values-patched
xattr -d com.apple.quarantine return_values-patched 2>/dev/null
./return_values-patched
```

Verified output:

```
clampScore(120): 50
clampScore(80): 80
```

### Command-line check of the same bytes

```sh
python3 - <<'EOF'
import struct
d = bytearray(open("return_values", "rb").read())
d[0x500:0x504] = struct.pack("<I", 0x52800648)  # mov w8, #0x32
open("return_values-patched", "wb").write(d)
EOF
```

---

## Key takeaways

- `return` exits the function and places the result in the return register.
- An `int` result is in `w0`.
- The comparison limit and the returned cap are separate constants.
- Patching the cap changes only inputs that exceed the limit.

---

## Exercises

1. Patch the comparison limit at `0x1000004f4` from `100` to `50`.
2. Change the cap to `200`. What do both calls print?
3. Break on `clampScore` and set `score = 100`. Which branch runs?
4. Where is the return value consumed in `main`?

---

**Next:** [Chapter 80 — C++ Function Parameters: Pass By Reference](chapter-80-cpp-function-pass-by-reference.md)
