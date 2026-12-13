# Chapter 1 — Hello World: Your First Dynamic and Static Patch

> **Before you start:** complete [Setup](preamble-00-setup.md) and read the
> Preamble chapters (at minimum Preambles 1–5). They install the tools and teach
> the byte-level vocabulary used here.
>
> **Goal:** Write a tiny C++ program, build it from VS Code, run it, then use
> **lldb** to change `"Hello World!"` into `"Hello Cora!"` while the program is
> running, and finally use a hex editor and **Ghidra** to make the same change
> permanently in the binary.

This chapter introduces the full loop you will use for the rest of the book:

1. Build a program.
2. Run it and observe its behavior.
3. Find the interesting bytes at **runtime** with a debugger (dynamic analysis).
4. Find the same bytes **on disk** with Ghidra (static analysis).
5. Patch the bytes and verify the new behavior.

Everything here runs on **macOS Apple Silicon (arm64)**. If you are on Linux,
the command names are almost identical (`lldb` or `gdb`, `objdump` instead of
`otool`); if you are on Windows, use WSL2 and follow the Linux path.

---

## 1. Create the project in VS Code

Open a terminal and create a folder for the chapter:

```sh
mkdir -p ~/book/ch01
cd ~/book/ch01
code .
```

In VS Code, create a file called **`hello.cpp`**:

```cpp
#include <iostream>

int main()
{
    std::cout << "Hello World!" << std::endl;
    return 0;
}
```

That is the entire program. It prints one line and exits.

---

## 2. Build it

We use `clang++` (the default C++ compiler on macOS) with two important flags:

```sh
clang++ -g -O0 -o hello hello.cpp
```

- **`-g`** keeps debugging information (variable names, line numbers, function
  names in the symbol table). We want this for the first chapter so we can
  learn; later chapters use stripped binaries.
- **`-O0`** disables compiler optimization. The generated assembly will follow
  the source code literally, which makes it much easier to read and step
  through.

Run it:

```sh
./hello
```

Output:

```
Hello World!
```

---

## 3. Look at the binary before debugging

Check what kind of file you built:

```sh
file hello
```

On an M-series Mac you will see:

```
hello: Mach-O 64-bit executable arm64
```

List the program's symbols:

```sh
nm hello | grep -i main
```

```
00000001000004e8 T _main
```

`T` means "text" (executable code), and `_main` is the C++ `main` function.
Everything after the leading underscore is the C symbol name.

Find the string in the file:

```sh
strings -t x hello | grep "Hello World"
```

```
10a4 Hello World!
```

`strings -t x` prints the **file offset** of each string in hexadecimal. So the
bytes for `"Hello World!"` start at file offset **`0x10a4`**.

Why does that matter? A Mach-O executable's `__TEXT` segment is mapped at
virtual address `0x100000000` and starts at file offset `0`, so:

```
virtual address = file offset + 0x100000000
```

That means the string lives at virtual address **`0x1000010a4`** when the
program is loaded.

Confirm it in the section table:

```sh
otool -l hello | grep -A4 "__cstring"
```

```
  sectname __cstring
   segname __TEXT
      addr 0x00000001000010a4
      size 0x000000000000000d
```

- `addr 0x1000010a4` is where the string starts.
- `size 0xd` is 13 bytes: 12 characters plus the terminating `\0`.

The 32-bit disassembly of `main` shows how the address is loaded:

```sh
otool -tv -p _main hello
```

```
_main:
00000001000004e8	sub	sp, sp, #0x20
00000001000004ec	stp	x29, x30, [sp, #0x10]
...
0000000100000508	adrp	x1, 1 ; 0x100001000
000000010000050c	add	x1, x1, #0xa4 ; literal pool for: "Hello World!"
0000000100000510	bl	__ZNSt3__1ls...   ; std::operator<<(std::cout, "Hello World!")
```

`adrp` + `add` build the virtual address `0x1000010a4` into `x1`, and the call
to `std::operator<<` receives that pointer. That is the string we are going to
change.

---

## Part C — LLDB Hacking

A debugger lets you stop the program at a chosen instruction, inspect memory
and registers, and even modify them before the program continues.

Start lldb:

```sh
lldb ./hello
```

Inside lldb, turn off Address Space Layout Randomization (ASLR) so the
addresses match the ones we found on disk:

```
(lldb) settings set target.disable-aslr true
```

Set a breakpoint at `main`:

```
(lldb) breakpoint set --name main
```

```
Breakpoint 1: where = hello`main + 24 at hello.cpp:5:15, address = 0x0000000100000500
```

Run:

```
(lldb) run
```

The program stops at the first statement of `main`, just before
`std::cout << "Hello World!"`.

Inspect the string in memory:

```
(lldb) memory read --format s --count 20 0x1000010a4
```

```
0x1000010a4: "Hello World!"
```

The `--format s` tells lldb to display the bytes as a C string.

### Change the string in memory

`"Hello World!"` is 12 characters:

```
H  e  l  l  o  _  W  o  r  l  d  !
0  1  2  3  4  5  6  7  8  9 10 11
```

We want `"Hello Cora!"`:

```
H  e  l  l  o  _  C  o  r  a  !  \0
0  1  2  3  4  5  6  7  8  9 10 11
```

Notice that both strings share the first **6** characters (`"Hello "`). So we
only need to replace the 6 bytes starting at index 6 (the `W`) with
`Cora!\0`:

```
index:   6  7  8  9 10 11
before:  W  o  r  l  d  !
after:   C  o  r  a  ! \0
```

The address of index 6 is `0x1000010a4 + 6 = 0x1000010aa`.

Write those bytes with lldb:

```
(lldb) memory write 0x1000010aa 0x43 0x6f 0x72 0x61 0x21 0x00
```

Those hexadecimal numbers are the ASCII codes:

| Byte | Hex | Character |
|------|-----|-----------|
| `0x43` | 67 | `C` |
| `0x6f` | 111 | `o` |
| `0x72` | 114 | `r` |
| `0x61` | 97 | `a` |
| `0x21` | 33 | `!` |
| `0x00` | 0 | `\0` (string terminator) |

Read the string again:

```
(lldb) memory read --format s --count 20 0x1000010a4
```

```
0x1000010a4: "Hello Cora!"
```

Continue the program:

```
(lldb) continue
```

Output:

```
Hello Cora!
Process 3895 resuming
Process 3895 exited with status = 0 (0x00000000)
```

Quit lldb:

```
(lldb) quit
```

**This proves the string is just bytes in memory.** The program asked the
operating system to print whatever bytes were at `0x1000010a4`, and we changed
them before that happened.

---

## 5. Static analysis: patch the binary on disk

Dynamic patching is temporary. When you quit lldb, the change is gone. To make
the change permanent, edit the binary file itself.

The file offset of index 6 is:

```
0x10a4 + 6 = 0x10aa
```

Make a copy so the original stays intact:

```sh
cp hello hello-patched
```

Use Python to replace the 6 bytes:

```sh
python3 - <<'PY'
data = bytearray(open("hello-patched", "rb").read())

offset = 0x10aa
print("before:", data[offset:offset+6])

data[offset:offset+6] = b"Cora!\x00"

open("hello-patched", "wb").write(data)
print("after: ", data[offset:offset+6])
PY
```

Output:

```
before: b'World!'
after:  b'Cora!\x00'
```

Make it executable and run it:

```sh
chmod +x hello-patched
./hello-patched
```

On modern macOS you will likely see **nothing**, and the exit status will be
`137` (128 + 9, killed by `SIGKILL`):

```sh
./hello-patched
echo $?
```

```
137
```

### Why did macOS kill it?

Apple Silicon requires every executable to have a valid **code signature**.
The signature includes SHA-256 hashes of the executable pages. Changing even
one byte invalidates those hashes, and the kernel refuses to run the file.

Fix it by replacing the signature with an **ad-hoc signature**:

```sh
codesign --remove-signature hello-patched
codesign -s - hello-patched
```

Now run it:

```sh
./hello-patched
```

```
Hello Cora!
```

**This is the same patch as the lldb patch, but now it is permanent.**

### Why `"Cora!\0"` and not `"Cora!"`?

The original string occupies 13 bytes:

```
"Hello World!\0"
```

We are overwriting the last 6 bytes (`"World!"`) with 6 new bytes
(`"Cora!\0"`). That leaves a valid C string:

```
"Hello Cora!\0"
```

We did not need to change any code, any lengths, or any pointers. The
`std::cout` call simply prints the bytes at the same address until it reaches
the `\0`.

---

## Part D — Ghidra Static Hacking

Ghidra is a full reverse-engineering suite. We will use it to find the same
string and patch it without a debugger.

### 6.1 Create a project and import

1. Launch Ghidra (on macOS use `./ghidra-launch.sh` from the game project if
   you have it; otherwise launch Ghidra normally).
2. **File → New Project → Non-Shared Project → Next**.
3. Pick a project directory (e.g. `~/book`), name it `ch01`, click **Finish**.
4. **File → Import File…** and select `hello`.
5. Ghidra auto-detects **Mach-O / AARCH64:LE:64:AppleSilicon**. Click **OK**,
   then **OK** again.
6. Double-click `hello` in the project tree to open it in the CodeBrowser.
7. When asked to analyze, click **Yes**, keep the default analyzers, and click
   **Analyze**. This tiny program analyzes in under a second.

### 6.2 Find the string

1. **Window → Defined Strings**.
2. In the filter box, type `Hello World`.
3. You should see:

   ```
   Address       Value
   1000010a4     "Hello World!"
   ```

4. Double-click the row. The Listing view jumps to `0x1000010a4` in
   `__TEXT,__cstring`.
5. Right-click the string → **References → Show References to…**. You will see
   one reference from `main` at `0x100001050c` (`add x1, x1, #0xa4`).

This is the static equivalent of what lldb showed us: the string lives at
`0x1000010a4`, and `main` loads its address into `x1`.

### 6.3 Patch the bytes in Ghidra

Ghidra can patch data bytes directly. There are two easy ways.

#### Option A — Use the companion script

The script `PatchString.java` in `book/examples/ch01/` does the work:

```java
public class PatchString extends GhidraScript {
    public void run() throws Exception {
        Address addr = toAddr(0x1000010aaL);
        byte[] patch = new byte[] { 'C', 'o', 'r', 'a', '!', 0 };
        setBytes(addr, patch);
    }
}
```

1. **Window → Script Manager**.
2. Click the **Script Directories** tab (the folder icon) and add
   `book/examples/ch01`.
3. In the Script Manager filter, type `PatchString`.
4. Double-click `PatchString.java` to run it.
5. The Console shows:

   ```
   PatchString.java> Patched 6 bytes at 1000010aa
   ```

#### Option B — Patch by hand in the Listing

1. Press **`G`** and enter `0x1000010aa`.
2. Select the bytes for `World!` (6 bytes).
3. Right-click → **Patch Data…** (or use **Edit → Patch Data…**).
4. Replace the hex bytes with:

   ```
   43 6f 72 61 21 00
   ```

5. Click **OK**.

Either way, the Listing now shows the string as `"Hello Cora!"`.

### 6.4 Export the patched program

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output file: `hello-ghidra-patched`.
4. Click **OK**.

Make it executable and re-sign it (same reason as before):

```sh
chmod +x hello-ghidra-patched
codesign --remove-signature hello-ghidra-patched
codesign -s - hello-ghidra-patched
```

Run it:

```sh
./hello-ghidra-patched
```

```
Hello Cora!
```

You have now made the same permanent patch with a third tool: Ghidra.

---

## 7. What you learned

| Concept | What you did |
|---------|--------------|
| Compilation | Built `hello.cpp` with `clang++ -g -O0`. |
| Symbols | Used `nm` to find `_main`, `strings -t x` to find the string offset. |
| Virtual address ↔ file offset | `virtual address = file offset + 0x100000000` for `__TEXT`. |
| Dynamic analysis | Used lldb to break at `main`, read memory, and write new bytes. |
| Registers | Saw `x1` receive the string address before the `std::cout` call. |
| Static patching | Edited the binary with Python and with Ghidra. |
| Code signing | Learned why macOS kills patched binaries and how to ad-hoc sign them. |
| String termination | Replaced `"World!"` with `"Cora!\0"` without changing any code. |

### Exercises

1. Change the program to print `"Hello World!"` twice, then patch both
   occurrences.
2. Find the `"Hello Cora!"` string in `hello-ghidra-patched` with `strings`
   and confirm its offset is still `0x10a4`.
3. Use lldb to change the string to `"Goodbye!"` at runtime. What happens to
   the extra bytes?
4. Patch the string to something longer than 12 characters. Why does it
   corrupt the program? (Hint: the next string or data follows immediately in
   `__cstring`.)

---

## 8. Cheat sheet

```sh
# Build
clang++ -g -O0 -o hello hello.cpp

# Inspect
file hello
nm hello | grep -i main
strings -t x hello | grep "Hello World"
otool -l hello | grep -A4 "__cstring"
otool -tv -p _main hello

# Debug
lldb ./hello
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) run
(lldb) memory read --format s --count 20 0x1000010a4
(lldb) memory write 0x1000010aa 0x43 0x6f 0x72 0x61 0x21 0x00
(lldb) continue

# Static patch
cp hello hello-patched
python3 -c "d=bytearray(open('hello-patched','rb').read()); d[0x10aa:0x10b0]=b'Cora!\x00'; open('hello-patched','wb').write(d)"
chmod +x hello-patched
codesign --remove-signature hello-patched
codesign -s - hello-patched
./hello-patched
```

---

**Next:** [Chapter 2 — C++ Syntax: Syntax](chapter-02-cpp-syntax-syntax.md)
