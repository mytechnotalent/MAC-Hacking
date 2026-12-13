# Chapter 81 — C++ Function Parameters: Pass Arrays

> **W3Schools lesson:** <https://www.w3schools.com/cpp/cpp_function_array.asp>
>
> **Learning objectives**
> - Pass an array to a function.
> - Understand that an array parameter is really a pointer.
> - Pass the length separately and loop over the elements.
> - Patch the length argument in Ghidra and re-sign.

---

## Part A — The Lesson

An array does not travel with its length. When you pass it to a function, it
**decays to a pointer** to its first element:

```cpp
int sumArray(int values[], int size) {
    int total = 0;
    for (int i = 0; i < size; i++) {
        total += values[i];
    }
    return total;
}

int data[5] = {1, 2, 3, 4, 5};
sumArray(data, 5);
```

`int values[]` in a parameter list means the same thing as `int *values`.
The function has no way to know the array has five elements, so the caller
must also pass `size`.

Inside the loop, `values[i]` is an indexed load: base pointer plus
`i * 4`.

---

## Part B — Build and Run

Use `book/examples/ch81/pass_arrays.cpp`:

```cpp
int sumArray(int values[], int size) {
    int total = 0;
    for (int i = 0; i < size; i++) {
        total += values[i];
    }
    return total;
}

int main() {
    int data[5] = {1, 2, 3, 4, 5};
    cout << "sumArray(data, 5): " << sumArray(data, 5) << endl;
    return 0;
}
```

Build and run:

```sh
cd book/examples/ch81
clang++ -g -O0 -o pass_arrays pass_arrays.cpp
./pass_arrays
```

Output:

```
sumArray(data, 5): 15
```

---

## Part C — LLDB Hacking

```sh
cd book/examples/ch81
lldb ./pass_arrays
```

```
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) breakpoint set --name sumArray
(lldb) run
(lldb) disassemble --name main
```

The call passes the array address in `x0` and the length in `w1`:

```
0x1000005f4  ldr  x0, [sp, #0x8]   ; pointer to data
0x1000005fc  mov  w1, #0x5         ; size = 5
0x100000600  bl   0x100000538      ; call sumArray
```

The loop:

```
0x100000538  sub  sp, sp, #0x20
0x10000053c  str  x0, [sp, #0x18]  ; values
0x100000540  str  w1, [sp, #0x14]  ; size
0x100000544  str  wzr, [sp, #0x10] ; total = 0
0x100000548  str  wzr, [sp, #0xc]  ; i = 0
0x100000550  ldr  w8, [sp, #0xc]
0x100000554  ldr  w9, [sp, #0x14]
0x100000558  subs w8, w8, w9
0x10000055c  b.ge 0x100000590      ; i >= size -> done
0x100000564  ldr  x8, [sp, #0x18]
0x100000568  ldrsw x9, [sp, #0xc]
0x10000056c  ldr  w9, [x8, x9, lsl #2]  ; values[i]
0x100000570  ldr  w8, [sp, #0x10]
0x100000574  add  w8, w8, w9
0x100000578  str  w8, [sp, #0x10]  ; total += values[i]
```

Continue to the function:

```
(lldb) continue
(lldb) frame variable
```

```
(int *) values = 0x000000016fdfe2b0
(int) size = 5
```

`total` is still uninitialized at this point, so ignore it. Change the
length:

```
(lldb) expression size = 3
(lldb) breakpoint disable 2
(lldb) continue
```

Output:

```
sumArray(data, 5): 6
```

Only the first three elements are summed. Quit:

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
2. Directory `~/book`, name `ch81`, **Finish**.

### Step 3: Import

1. **File → Import File…** → `book/examples/ch81/pass_arrays`.
2. Accept **Mach-O / AARCH64:LE:64:AppleSilicon**, **OK**, **OK**.

### Step 4: Analyze

1. Open `pass_arrays`, click **Yes**.
2. Uncheck **Objective-C Message Analyzer** and **Decompiler Switch Analyzer**.
3. Click **Analyze**.

### Step 5: Find `main`

1. **Window → Defined Strings** → filter `sumArray(data, 5): `.
2. Follow the reference to `main`, then follow the call to `sumArray`.

### Step 6: Patch the length

1. Press `G` → `0x1000005fc`.
2. Right-click `mov w1, #0x5`.
3. **Patch Instruction** → `mov w1, #0x3`.
4. Press Enter.

### Step 7: Export

1. **File → Export Program…**.
2. Format: **Original File**.
3. Output: `book/examples/ch81/pass_arrays-patched`.
4. Click **OK**.

### Step 8: Code-sign and run

```sh
cd book/examples/ch81
chmod +x pass_arrays-patched
codesign --remove-signature pass_arrays-patched
codesign -s - pass_arrays-patched
xattr -d com.apple.quarantine pass_arrays-patched 2>/dev/null
./pass_arrays-patched
```

Verified output:

```
sumArray(data, 5): 6
```

### Command-line check of the same bytes

```sh
python3 - <<'EOF'
import struct
d = bytearray(open("pass_arrays", "rb").read())
d[0x5fc:0x600] = struct.pack("<I", 0x52800061)  # mov w1, #0x3
open("pass_arrays-patched", "wb").write(d)
EOF
```

---

## Key takeaways

- An array parameter is a pointer; the length is a separate argument.
- `values[i]` becomes `ldr w9, [x8, x9, lsl #2]`.
- Changing `size` changes how much of the array is read.
- Passing a pointer does not copy the elements.

---

## Exercises

1. Patch `size` to `0`. What is the sum?
2. Change the array initializer so the last element is `100`.
3. Break on `sumArray` and examine `values[0]` with `memory read`.
4. Why can `sumArray` not use `sizeof(values)` to recover the length?

---

**Next:** [Chapter 82 — C++ Function Parameters: Pass Structures](chapter-82-cpp-function-pass-structures.md)
