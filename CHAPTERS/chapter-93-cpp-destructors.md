# Chapter 93 — C++ Destructors

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_destructors.asp>
>
> **Learning objectives**
> - Write a destructor that runs when an object dies.
> - See the destructor call at scope exit.
> - Change an object's state before destruction.
> - Patch a destructor's message in Ghidra and re-sign.

---

## Part A — The Lesson

A **destructor** runs automatically when an object goes out of scope or
is deleted. It has the class name prefixed with `~`, takes no
parameters, and has no return type:

```cpp
class File {
public:
    const char* name;

    File(const char* n) {
        name = n;
        cout << "Open " << name << endl;
    }

    ~File() {
        cout << "Close " << name << endl;
    }
};

int main() {
    File f("data.txt");
    cout << "Working" << endl;
}                              // ~File() runs here
```

The object is destroyed in reverse order of construction. The compiler
inserts the call even though it does not appear in `main`. Here `main`
calls `File::File(char const*)` after the literal is set up, then calls
`File::~File()` on both the normal exit path and the exception path.

Destructors are ordinary methods with a hidden `this`. They are the
place to release memory, close handles, and log lifetime events -
which makes them easy to spot in a trace.

---

## Part B — Build and Run

Use `book/examples/ch93/destructors.cpp`:

```cpp
int main() {
    File f("data.txt");
    cout << "Working" << endl;
    return 0;
}
```

Build and run:

```sh
cd book/examples/ch93
clang++ -g -O0 -o destructors destructors.cpp
./destructors
```

Output:

```text
Open data.txt
Working
Close data.txt
```

The destructor is a named symbol:

```sh
nm -nm destructors | grep File
```

```
000000010000069c (__TEXT,__text) non-external (was a private external) __ZN4FileC2EPKc
00000001000006fc (__TEXT,__text) non-external (was a private external) __ZN4FileD2Ev
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch93
lldb ./destructors
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
```

The first stop is `main` entry. Continue to the line breakpoint:

```
(lldb) breakpoint set --file destructors.cpp --line 20
Breakpoint 2: where = destructors`main + 60 at destructors.cpp:20:10, address = 0x0000000100000524
(lldb) continue
```

The constructor has run, so the object holds its name:

```
(lldb) frame variable f
```

```
(File) f = (name = "data.txt")
```

### Disassemble

```
(lldb) disassemble --name main
```

```
0x1000004fc  adrp  x1, 1 ; 0x100001000
0x100000500  add   x1, x1, #0x23c   ; "data.txt"
0x100000504  bl    0x10000069c      ; File::File(char const*)
...
0x10000053c  sub   x0, x29, #0x10
0x100000540  bl    0x1000006fc      ; File::~File()
```

The destructor itself loads `this->name` and prints the prefix:

```
0x10000070c  ldur  x8, [x29, #-0x8]
0x10000071c  adrp  x1, 1 ; 0x100001000
0x100000720  add   x1, x1, #0x253   ; "Close "
0x100000724  bl    ...operator<<(char const*)
```

### Change the name before destruction

```
(lldb) expression f.name = "hacked.txt"
(lldb) continue
```

Output:

```
Working
Close hacked.txt
```

`"Open data.txt"` was already printed before the breakpoint. The
destructor reads the updated pointer, so the closing line changes.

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
2. Directory `~/book`, name `ch93`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch93/destructors`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `destructors`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find the destructor

1. **Window → Defined Strings** → filter `Close`.
2. Follow the reference to `File::~File()` (`0x1000006fc`).
3. **Window → Symbol Tree → Functions** also lists `__ZN4FileD2Ev`.

### Step 6: Patch `"Close "` to `"Purge "`

1. Press `G` → `0x100001253`.
2. Select the six bytes `43 6c 6f 73 65 20` (`Close `).
3. Right-click → **Patch Data…**.
4. Set the length to 6 and type `Purge ` in the **Ascii** field.
5. Click **OK**.

The Python equivalent:

```python
data[0x1253:0x1259] = b"Purge "   # was b"Close "
```

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch93/destructors-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch93
chmod +x destructors-patched
codesign --remove-signature destructors-patched
codesign -s - destructors-patched
xattr -d com.apple.quarantine destructors-patched 2>/dev/null
./destructors-patched
```

Output:

```text
Open data.txt
Working
Purge data.txt
```

---

## Key takeaways

- Destructors are called automatically at scope exit.
- The call is visible in `main` even though the source has no call.
- A destructor reads the object's current state, not its state at
  construction.
- Changing a string literal's bytes changes every user of that literal.

---

## Exercises

1. Patch `"Open "` to `"Load "` as well.
2. Add a second `File` object and observe the destruction order.
3. Break on `File::~File()` and inspect `x0`.
4. Why does the destructor also appear on the unwind path?

---

**Next:** [Chapter 94 — C++ The this Pointer](chapter-94-cpp-this-pointer.md)
