# Chapter 80 — C++ Function Parameters: Pass By Reference

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_function_reference.asp>
>
> **Learning objectives**
> - Declare a reference parameter with `&`.
> - Modify the caller's variable through the reference.
> - See an address in `x0` and a write through that address.
> - Patch the increment in Ghidra and re-sign.

---

## Part A — The Lesson

A normal parameter is a copy. A reference parameter is an alias for the
caller's variable:

```cpp
void boost(int &value) {
    value += 10;
}

int score = 50;
boost(score);     // score becomes 60
```

The `&` in the parameter type means "refer to this object", not "take the
address of" as it does in an expression.

At the machine level a reference is an address. The caller passes the
address of `score`; the callee loads from it, adds, and stores back. That is
why the change survives after the function returns.

Contrast this with pass by value from Chapter 76: there the callee got a
copy and the caller never changed.

---

## Part B — Build and Run

Use `book/examples/ch80/pass_by_reference.cpp`:

```cpp
void boost(int &value) {
    value += 10;
}

int main() {
    int score = 50;
    boost(score);
    cout << "score: " << score << endl;
    return 0;
}
```

Build and run:

```sh
cd book/examples/ch80
clang++ -g -O0 -o pass_by_reference pass_by_reference.cpp
./pass_by_reference
```

Output:

```
score: 60
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch80
lldb ./pass_by_reference
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) breakpoint set --name boost
(lldb) run
(lldb) disassemble --name main
```

`main` stores `score` and passes its address:

```
0x100000520  add  x0, sp, #0x8     ; x0 = &score
0x100000524  mov  w8, #0x32        ; score = 50
0x100000528  str  w8, [sp, #0x8]
0x10000052c  bl   0x1000004e8      ; call boost
```

`boost` loads through the address and writes back:

```
0x1000004e8  sub  sp, sp, #0x10
0x1000004ec  str  x0, [sp, #0x8]   ; save &value
0x1000004f0  ldr  x9, [sp, #0x8]
0x1000004f4  ldr  w8, [x9]         ; value
0x1000004f8  add  w8, w8, #0xa     ; value += 10
0x1000004fc  str  w8, [x9]         ; write back
0x100000504  ret
```

Continue to `boost`:

```
(lldb) continue
(lldb) frame variable
```

```
(int &) value = 0x000000016fdfe2b8 (&value = 50)
```

Change the referenced object:

```
(lldb) expression value = 90
(lldb) breakpoint disable 2
(lldb) continue
```

The function adds 10 to 90, so the caller prints:

```
score: 100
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
2. Directory `~/book`, name `ch80`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch80/pass_by_reference`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `pass_by_reference`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `score: `.
2. Follow the reference to `main`, then follow the call to `boost`.

### Step 6: Patch the increment

1. Press `G` → `0x1000004f8`.
2. Right-click `add w8, w8, #0xa`.
3. **Patch Instruction** → `add w8, w8, #0x64` (100).
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch80/pass_by_reference-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch80
chmod +x pass_by_reference-patched
codesign --remove-signature pass_by_reference-patched
codesign -s - pass_by_reference-patched
xattr -d com.apple.quarantine pass_by_reference-patched 2>/dev/null
./pass_by_reference-patched
```

Verified output:

```
score: 150
```

### Command-line check of the same bytes

```sh
python3 - <<'EOF'
import struct
d = bytearray(open("pass_by_reference", "rb").read())
d[0x4f8:0x4fc] = struct.pack("<I", 0x11019108)  # add w8, w8, #0x64
open("pass_by_reference-patched", "wb").write(d)
EOF
```

---

## Key takeaways

- A reference parameter is an alias, not a copy.
- The address travels in `x0`; loads and stores go through it.
- A reference cannot be reseated to another object.
- Patching the increment changes the caller's stored value.

---

## Exercises

1. Patch the increment to `#0x1` and check the output.
2. Change `50` at `0x100000524` to `0`.
3. Break on `boost` and inspect the address. Which stack slot does it point to?
4. Why does `frame variable` show both the reference and `&value = 50`?

---

**Next:** [Chapter 81 — C++ Function Parameters: Pass Arrays](chapter-81-cpp-function-pass-arrays.md)
