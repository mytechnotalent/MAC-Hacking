# Preamble 4 — Flags and Instruction Encoding

> **Learning objectives**
> - Understand the `NZCV` condition flags.
> - Know how `cmp`, `subs`, and `fcmp` set flags.
> - Read ARM64 condition codes (`eq`, `ne`, `hi`, `lt`, …).
> - Decode a few real instructions bit by bit.
> - Understand how to turn an instruction into its 4 little-endian bytes.

This chapter connects assembly mnemonics to the actual 32 bits the CPU decodes,
so you can patch confidently.

---

## 1. The `NZCV` flags

Most ARM64 instructions can optionally set four condition flags, stored in
`PSTATE`:

| Flag | Name | Meaning |
|------|------|---------|
| `N` | Negative | Result’s sign bit is 1 |
| `Z` | Zero | Result is exactly 0 |
| `C` | Carry | Carry out / no borrow (depends on operation) |
| `V` | Overflow | Signed overflow occurred |

Instructions that set flags end in `s`:

```asm
adds  w0, w1, w2   ; w0 = w1 + w2, set NZCV
subs  w0, w1, w2   ; w0 = w1 - w2, set NZCV
ands  w0, w1, w2   ; w0 = w1 & w2, set NZCV
```

`cmp a, b` is an alias for `subs xzr, a, b`: it subtracts, discards the
result, and sets flags.

```asm
cmp  w8, #0x1
```

If `w8 == 1`, then `w8 - 1 == 0`, so `Z = 1`. If `w8 < 1`, the result is
negative, so `N = 1`.

---

## 2. Condition codes

A conditional branch (`b.cond`) or conditional select (`csel`) uses the flags:

| Suffix | Meaning | Flag condition | Typical use |
|---|---|---|---|
| `eq` | equal | `Z == 1` | `a == b` |
| `ne` | not equal | `Z == 0` | `a != b` |
| `lt` | signed less than | `N != V` | signed `a < b`, float `a < b` |
| `le` | signed less/equal | `Z == 1 or N != V` | signed `a <= b` |
| `gt` | signed greater than | `Z == 0 and N == V` | signed `a > b` |
| `ge` | signed greater/equal | `N == V` | signed `a >= b` |
| `hi` | unsigned higher | `C == 1 and Z == 0` | unsigned `a > b`; float `a > b` |
| `hs` | unsigned higher/same | `C == 1` | unsigned `a >= b` |
| `lo` | unsigned lower | `C == 0` | unsigned `a < b` |
| `ls` | unsigned lower/same | `C == 0 or Z == 1` | unsigned `a <= b` |
| `mi` | minus | `N == 1` | value `< 0` |
| `pl` | plus | `N == 0` | value `>= 0` |

**Important:** `b.hi` is used for float `>` after `fcmp` because the carry bit
is set when the comparison is “greater”. This is why a naive reading of float
comparisons can be confusing.

---

## 3. Compare-and-branch without flags

Three families test a register directly and do not touch `NZCV`:

```asm
cbz  w0, label     ; branch if w0 == 0
cbnz w0, label     ; branch if w0 != 0
tbz  w8, #3, label ; branch if bit 3 of w8 is 0
tbnz w8, #3, label ; branch if bit 3 of w8 is 1
```

These are extremely common after functions that return a boolean:

```asm
bl   CheckCollisionRecs   ; returns 1 or 0 in w0
cbz  w0, no_collision     ; if 0, skip
```

And after loading an `alive` flag:

```asm
ldrb w8, [x0, #0x80]      ; load bool alive
tbz  w8, #0, game_over    ; if bit 0 is 0 (false), jump
```

---

## 4. Instruction encoding: 32 bits

Every instruction is a 32-bit word. Let’s decode three that appear in this
book.

### 4.1 `nop`

```
32-bit value: 0xd503201f
Binary:       1101 0101 0000 0011 0010 0000 0001 1111
Bytes (LE):   1f 20 03 d5
```

`nop` does nothing. It is the standard “delete this instruction” patch.

### 4.2 `ret`

```
32-bit value: 0xd65f03c0
Bytes (LE):   c0 03 5f d6
```

`ret` branches to the address in `x30` (`lr`). If a function has no stack frame
yet, replacing its first instruction with `ret` makes it return immediately.

### 4.3 `strb wzr, [x0, #0x80]`

```
32-bit value: 0x3902001f
Bytes (LE):   1f 00 02 39
```

Breakdown:

```
bits 31..30  size      = 00   (byte access)
bits 29..27  opc       = 111  (store)
bits 26..24  variant   = 001  (unsigned offset)
bits 23..22  opc2      = 00
bits 21..10  imm12     = 0x080 (128 = 0x80)
bits 9..5    Rn        = 00000 (x0)
bits 4..0    Rt        = 11111 (wzr / zero register)
```

That tells you the instruction stores the low byte of `wzr` (zero) to
`[x0 + 0x80]`.

---

## 5. From mnemonic to bytes and back

If you know the 32-bit value, the file bytes are its little-endian
representation:

```
value:  0x1e203820
bytes:  20 38 20 1e
```

That is `fsub s0, s1, s0`.

Change the second byte from `0x38` to `0x28`:

```
value:  0x1e202820
bytes:  20 28 20 1e
```

That is `fadd s0, s1, s0`.

A one-byte change turns subtraction into addition. This is the essence of
binary patching.

---

## 6. Reading a Ghidra listing

Ghidra shows both the bytes and the disassembly:

```
100001658 1f 00 02 39   strb wzr, [x0, #0x80]
```

- `100001658` is the virtual address.
- `1f 00 02 39` are the four bytes in memory.
- `strb wzr, [x0, #0x80]` is the decoded instruction.

To patch, you either replace the four bytes or use Ghidra’s **Patch
Instruction** and type a new mnemonic. Both produce the same result.

---

## 7. Key takeaways

- `NZCV` are the four condition flags.
- `cmp` is a flag-setting subtraction that discards the result.
- `cbz`, `cbnz`, `tbz`, `tbnz` test registers directly without flags.
- Every instruction is 4 bytes; the file stores them little-endian.
- `nop` is `1f 20 03 d5`; `ret` is `c0 03 5f d6`.
- A single-byte change can turn `fsub` into `fadd`.

---

## Exercises

1. What 4 bytes represent `ret` in a file?
2. If `w8 = 0`, which of these branch: `cbz w8, L`, `cbnz w8, L`,
   `tbz w8, #0, L`?
3. Decode the bytes `1f 20 03 d5`. What instruction is it?
4. Change `fsub s0, s1, s0` (`20 38 20 1e`) into `fadd s0, s1, s0`. Which byte
   changes, and to what?

---

**Next:** [Preamble 5 — Constants and Memory Addressing](preamble-05-constants-and-memory-addressing.md)
