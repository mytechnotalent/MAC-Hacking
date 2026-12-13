# Chapter 85 — C++ Scope

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_scope.asp>
>
> **Learning objectives**
> - Distinguish global, local, and block scope.
> - Understand shadowing when names are reused.
> - See a global in `__data` and locals on the stack.
> - Patch a local initializer in Ghidra and re-sign.

---

## Part A — The Lesson

**Scope** is where a name is visible. **Lifetime** is how long its storage
exists.

```cpp
int score = 100;          // global scope

int main() {
    cout << score;        // 100

    int score = 5;        // local shadows the global
    cout << score;        // 5

    {
        int score = 9;    // block scope
        cout << score;    // 9
    }

    cout << score;        // 5 again
}
```

Three different objects are named `score`:

- the global, stored in the program's data segment;
- the `main` local, stored on `main`'s stack frame;
- the inner block local, stored in another stack slot.

The inner block's `score` disappears at the closing brace. The `main` local
is still `5`, and the global remains `100`.

---

## Part B — Build and Run

Use `book/examples/ch85/scope.cpp`:

```cpp
int score = 100;

int main() {
    cout << "global: " << score << endl;

    int score = 5;
    cout << "local: " << score << endl;

    {
        int score = 9;
        cout << "block: " << score << endl;
    }

    cout << "local after: " << score << endl;
    return 0;
}
```

Build and run:

```sh
cd book/examples/ch85
clang++ -g -O0 -o scope scope.cpp
./scope
```

Output:

```
global: 100
local: 5
block: 9
local after: 5
```

The symbol table shows the global separately:

```sh
nm -n scope | grep score
```

```
0000000100008000 D _score
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch85
lldb ./scope
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) breakpoint set --file scope.cpp --line 10
(lldb) run
(lldb) disassemble --name main
```

Key instructions:

```
0x1000005b0  adrp x8, 8            ; global page
0x1000005b4  ldr  w1, [x8]         ; global score
...
0x1000005d0  mov  w8, #0x5         ; local score = 5
0x1000005d4  stur w8, [x29, #-0x8]
...
0x1000005f8  mov  w8, #0x9         ; block score = 9
0x1000005fc  stur w8, [x29, #-0xc]
...
0x10000062c  ldur w1, [x29, #-0x8] ; local score again
```

Continue to line 10, after the local initializer:

```
(lldb) continue
(lldb) frame variable
```

```
(int) score = 5
```

Change the local:

```
(lldb) expression score = 50
(lldb) breakpoint disable 2
(lldb) continue
```

Output:

```
global: 100
local: 50
block: 9
local after: 50
```

Quit:

```
(lldb) quit
```

At this breakpoint `frame variable score` refers to the `main` local, not the
global. The global lives at `0x100008000`; read it with:

```
(lldb) expression *(int *)0x100008000
(int) $0 = 100
```

---

## Part D — Ghidra Static Hacking

### Step 1: Launch Ghidra

```sh
~/ghidra-launch.sh
```

### Step 2: New project

1. **File → New Project → Non-Shared Project → Next**.
2. Directory `~/book`, name `ch85`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch85/scope`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `scope`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `local after: `.
2. Follow the reference to `main`.

The global appears as `_score` at `0x100008000`.

### Step 6: Patch the local initializer

1. Press `G` → `0x1000005d0`.
2. Right-click `mov w8, #0x5`.
3. **Patch Instruction** → `mov w8, #0x32` (50).
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch85/scope-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch85
chmod +x scope-patched
codesign --remove-signature scope-patched
codesign -s - scope-patched
xattr -d com.apple.quarantine scope-patched 2>/dev/null
./scope-patched
```

Verified output:

```
global: 100
local: 50
block: 9
local after: 50
```

### Command-line check of the same bytes

```sh
python3 - <<'EOF'
import struct
d = bytearray(open("scope", "rb").read())
d[0x5d0:0x5d4] = struct.pack("<I", 0x52800648)  # mov w8, #0x32
open("scope-patched", "wb").write(d)
EOF
```

---

## Key takeaways

- Global variables live in a data section, not on the stack.
- Each pair of braces can introduce a new scope.
- Shadowing creates a new object with the same source name.
- Patching one initializer changes only the object it initializes.

---

## Exercises

1. Patch the block initializer at `0x1000005f8` from `9` to `90`.
2. Patch the global `_score` data at `0x100008000` from `100` to `500`.
3. Break at line 14 and inspect which `score` is visible.
4. What happens if you remove the inner braces?

---

**Next:** [Chapter 86 — C++ Recursion](chapter-86-cpp-recursion.md)
