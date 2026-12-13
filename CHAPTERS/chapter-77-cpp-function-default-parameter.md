# Chapter 77 — C++ Function Parameters: Default Parameter

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_function_default.asp>
>
> **Learning objectives**
> - Give a parameter a default value.
> - Understand that defaults must be trailing parameters.
> - See the compiler insert the default at each call site.
> - Patch a default argument in Ghidra and re-sign.

---

## Part A — The Lesson

A default parameter supplies a value when the caller omits that argument:

```cpp
void banner(string title, int width = 12) {
    cout << title << " [" << width << "]" << endl;
}

banner("Default");      // width = 12
banner("Custom", 4);    // width = 4
```

Rules:

- Defaults go in the declaration, after all non-default parameters.
- A default is not part of the function's type, so it is not encoded in
  the mangled symbol name.
- The **caller** fills in the missing argument. The default is a compile-time
  constant copied into the call, not a value the callee reads at runtime.

That last point is what makes this chapter interesting: patching the call
site changes the "default" without touching the function.

---

## Part B — Build and Run

Use `book/examples/ch77/default_parameter.cpp`:

```cpp
void banner(string title, int width = 12) {
    cout << title << " [" << width << "]" << endl;
}

int main() {
    banner("Default");
    banner("Custom", 4);
    return 0;
}
```

Build and run:

```sh
cd book/examples/ch77
clang++ -g -O0 -o default_parameter default_parameter.cpp
./default_parameter
```

Output:

```
Default [12]
Custom [4]
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch77
lldb ./default_parameter
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) breakpoint set --name banner
(lldb) run
(lldb) disassemble --name main
```

The first call has the default materialized in `w1`:

```
0x10000067c  adrp x1, 1
0x100000680  add  x1, x1, #0x309    ; "Default"
0x100000684  bl   std::string::string(char const*)
0x100000688  ldr  x0, [sp, #0x10]
0x10000068c  mov  w1, #0xc          ; default width = 12
0x100000690  bl   0x1000004e8       ; call banner
```

The second call supplies its own value:

```
0x1000006b8  mov  w1, #0x4          ; width = 4
0x1000006bc  bl   0x1000004e8       ; call banner
```

Continue to the first call:

```
(lldb) continue
(lldb) frame variable
```

```
(std::string) title = "Default"
(int) width = 12
```

Change the local copy:

```
(lldb) expression width = 40
(lldb) breakpoint disable 2
(lldb) continue
```

Output:

```
Default [40]
Custom [4]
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
2. Directory `~/book`, name `ch77`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch77/default_parameter`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `default_parameter`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `Default`.
2. Follow the reference to `main`.

### Step 6: Patch the default width

1. Press `G` → `0x10000068c`.
2. Right-click `mov w1, #0xc`.
3. **Patch Instruction** → `mov w1, #0x1e` (30).
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch77/default_parameter-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch77
chmod +x default_parameter-patched
codesign --remove-signature default_parameter-patched
codesign -s - default_parameter-patched
xattr -d com.apple.quarantine default_parameter-patched 2>/dev/null
./default_parameter-patched
```

Verified output:

```
Default [30]
Custom [4]
```

### Command-line check of the same bytes

```sh
python3 - <<'EOF'
import struct
d = bytearray(open("default_parameter", "rb").read())
d[0x68c:0x690] = struct.pack("<I", 0x528003C1)  # mov w1, #0x1e
open("default_parameter-patched", "wb").write(d)
EOF
```

---

## Key takeaways

- Default arguments are filled in by the caller.
- The callee cannot tell whether an argument was defaulted.
- The mangled name `...banner...i` contains only the parameter types, not
  the default value.
- Patching the call-site constant changes only calls that omitted the argument.

---

## Exercises

1. Patch the second call's width from `4` to `8`.
2. Why is `void f(int a = 1, int b)` a compile error?
3. Break on `banner` and check `width` for both calls.
4. Could a default value be read from a global variable instead? What would
   the assembly look like?

---

**Next:** [Chapter 78 — C++ Function Parameters: Multiple Parameters](chapter-78-cpp-function-multiple-parameters.md)
