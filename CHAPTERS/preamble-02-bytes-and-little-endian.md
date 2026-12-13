# Preamble 2 — Bytes, Hexadecimal, and Little-Endian Memory

> **Learning objectives**
> - Read and write hexadecimal confidently.
> - Convert between bits, bytes, words, and doublewords.
> - Understand little-endian byte order.
> - Understand signed vs. unsigned numbers and two’s complement.
> - Distinguish a file offset from a virtual address.

Reverse engineering is byte archaeology. You will constantly read hex dumps,
instruction bytes, struct offsets, and IEEE-754 float encodings. This chapter
makes that vocabulary automatic.

---

## 1. Bits, nibbles, and bytes

| Unit | Bits | Hex digits | Example |
|------|------|------------|---------|
| bit | 1 | — | `0` or `1` |
| nibble | 4 | 1 | `0xf` |
| byte | 8 | 2 | `0x48` (`'H'`) |
| halfword | 16 | 4 | `0x6548` |
| word | 32 | 8 | `0x42c80000` |
| doubleword | 64 | 16 | `0x42c8000000000000` |
| quadword | 128 | 32 | — |

A byte can be interpreted as:

- **Unsigned:** `0` to `255`
- **Signed (two’s complement):** `-128` to `127`
- **ASCII character:** `0x48` = `'H'`
- **Part of a larger number or instruction**

The same byte means different things depending on context. Reverse engineering
is largely the art of figuring out the right context.

---

## 2. Hexadecimal in one page

Hexadecimal is base 16. The digits are:

```
0 1 2 3 4 5 6 7 8 9 a b c d e f
```

`a`=10, `b`=11, `c`=12, `d`=13, `e`=14, `f`=15.

Each hex digit represents 4 bits. Two hex digits represent one byte.

Useful conversions to memorize:

| Hex | Decimal | ASCII |
|-----|---------|-------|
| `0x00` | 0 | NUL `\0` |
| `0x0a` | 10 | newline `\n` |
| `0x20` | 32 | space |
| `0x21` | 33 | `!` |
| `0x30` | 48 | `'0'` |
| `0x41` | 65 | `'A'` |
| `0x43` | 67 | `'C'` |
| `0x48` | 72 | `'H'` |
| `0x61` | 97 | `'a'` |
| `0x65` | 101 | `'e'` |
| `0x7f` | 127 | DEL |

---

## 3. Little-endian byte order

Apple Silicon is **little-endian**: the least significant byte of a multi-byte
value is stored at the lowest memory address.

Take the 32-bit value `0x42c80000` (the IEEE-754 encoding of `100.0f`). In
memory it appears as:

```
address    byte
0x1000     00
0x1001     00
0x1002     c8
0x1003     42
```

The **most significant byte** (`0x42`) is at the **highest** address.

This matters because:

- A hex dump shows bytes in memory order, not the 32-bit integer.
- To patch an instruction, you must write the bytes in little-endian order.
- `xxd` and Ghidra show bytes in memory order.

Example from Chapter 1:

```
File bytes: 43 6f 72 61 21 00
ASCII:      C  o  r  a  !  \0
```

Each byte maps directly to one character.

---

## 4. Signed vs. unsigned and two’s complement

ARM64 has separate instructions for signed and unsigned operations:

- `b.lt`, `b.le`, `b.gt`, `b.ge` = **signed** comparisons.
- `b.lo`, `b.ls`, `b.hi`, `b.hs` = **unsigned** comparisons.
- `sdiv` = signed division; `udiv` = unsigned division.

Negative numbers use **two’s complement**:

```
 1  = 0000 0001
-1  = 1111 1111   (0xff)
-2  = 1111 1110   (0xfe)
```

For a 32-bit signed integer, the sign bit is bit 31. If it is `1`, the number
is negative.

A famous reverse engineering gotcha: the same byte `0xff` is:

- `255` as unsigned
- `-1` as signed
- `'\xff'` as a character (not valid ASCII)

The instruction and the context tell you which interpretation is correct.

---

## 5. Integers vs. floating point

The 32-bit pattern `0x42c80000` is:

- `1120665600` as an unsigned integer
- `1120665600` as a signed integer (positive)
- `100.0f` as an IEEE-754 single-precision float

This is why decompilers sometimes show a constant as an integer when the code
actually uses it as a float, or vice versa. You will learn the float encoding
in **Preamble 7**.

---

## 6. File offsets vs. virtual addresses

There are two coordinate systems in a binary:

### File offset
The byte’s position in the file on disk, starting at 0.

```sh
strings -t x hello | grep "Hello World"
```

```
10a4 Hello World!
```

Here `0x10a4` is a **file offset**.

### Virtual address
The address the byte will have in memory when the program is loaded.

```
0x1000010a4
```

For a macOS Mach-O executable’s `__TEXT` segment:

```
virtual address = file offset + 0x100000000
```

because `__TEXT` starts at file offset `0` and virtual address `0x100000000`.

When a debugger or Ghidra shows you an address like `0x1000010a4`, that is a
virtual address. When `strings -t x` or a hex editor shows `0x10a4`, that is a
file offset. You must convert between them when patching.

> **Rule of thumb:** addresses starting with `0x1000...` are virtual addresses
> in a macOS arm64 executable; small values like `0x10a4` are file offsets.

---

## 7. A practical hex-dump exercise

Create a tiny file:

```sh
printf 'Hello' > sample.bin
xxd sample.bin
```

```
00000000: 4865 6c6c 6f                             Hello
```

- Offset `0x00`: `0x48` = `'H'`
- Offset `0x01`: `0x65` = `'e'`
- Offset `0x02`: `0x6c` = `'l'`
- Offset `0x03`: `0x6c` = `'l'`
- Offset `0x04`: `0x6f` = `'o'`

If you wanted to change `"Hello"` to `"Hallo"`, you would change offset `0x01`
from `0x65` to `0x61`.

That is binary patching in its simplest form.

---

## 8. Key takeaways

- Hex digits map 1:1 to nibbles; two digits make a byte.
- Apple Silicon stores multi-byte values little-endian (LSB first).
- Signed and unsigned interpretations differ; the instruction tells you which.
- The same 32 bits can be an integer or a float.
- File offsets and virtual addresses are different; for `__TEXT`,
  `VA = file offset + 0x100000000`.

---

## Exercises

1. Convert `0x1000010a4` to a file offset for a Mach-O `__TEXT` address.
2. What are the file bytes for the 32-bit value `0x1e203820` in little-endian
   order?
3. `0xfffffffe` is `4294967294` unsigned. What is it as a signed 32-bit
   integer?
4. In `xxd` output, which byte is the most significant byte of a 4-byte
   little-endian word: the first or the last?

---

**Next:** [Preamble 3 — Registers](preamble-03-registers.md)
