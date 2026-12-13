# Preamble 5 — Constants and Memory Addressing

> **Learning objectives**
> - Load small and large constants with `mov`, `movz`, `movk`, `movn`.
> - Use every common load/store addressing mode.
> - Understand scaled vs. unscaled offsets (`ldr` vs. `ldur`).
> - Read pre-index and post-index writeback.
> - Compute addresses with `adrp` + `add`.

Most reverse engineering questions are really “what memory is this instruction
touching?” This chapter answers that.

---

## 1. Moving constants into registers

A 32-bit instruction cannot hold an arbitrary 64-bit constant. ARM64 uses
16-bit chunks:

### `movz` — move wide with zero

```asm
movz x0, #0x1234, lsl #16
```

Writes `0x1234` into bits 31..16 and zeroes everything else.

`mov` is an alias for `movz` when the immediate fits.

```asm
mov w0, #42        ; w0 = 42
mov x0, #0xffff    ; x0 = 0xffff (zero-extended)
```

### `movk` — move wide with keep

```asm
movz x0, #0x5678
movk x0, #0x1234, lsl #16
```

After both, `x0 = 0x12345678`. `movk` changes only the selected 16-bit chunk.

### `movn` — move wide with NOT

```asm
movn w0, #0        ; w0 = 0xffffffff = -1
```

### Building a float bit pattern

Floats are often loaded as integer bit patterns:

```asm
mov   w8, #0x42c80000    ; 100.0f
fmov  s0, w8             ; move bits into float register
```

Or as a 64-bit pair:

```asm
mov   x8, #0x42c8000000000000  ; upper half = 100.0f, lower half = 0
```

This is how `Character::health = 100.0f` is initialized.

---

## 2. Load and store widths

| Load | Store | Width | Extends |
|---|---|---|---|
| `ldrb wD, [xN, #off]` | `strb wD, [xN, #off]` | 1 byte | zero-extend |
| `ldrsb wD, [xN, #off]` | — | 1 byte | sign-extend |
| `ldrh wD, [xN, #off]` | `strh wD, [xN, #off]` | 2 bytes | zero-extend |
| `ldrsh wD, [xN, #off]` | — | 2 bytes | sign-extend |
| `ldr wD, [xN, #off]` | `str wD, [xN, #off]` | 4 bytes | zero-extend to 64 |
| `ldr xD, [xN, #off]` | `str xD, [xN, #off]` | 8 bytes | — |
| `ldr sD, [xN, #off]` | `str sD, [xN, #off]` | 4 bytes | float |
| `ldr dD, [xN, #off]` | `str dD, [xN, #off]` | 8 bytes | double or two floats |
| `ldr qD, [xN, #off]` | `str qD, [xN, #off]` | 16 bytes | SIMD block |

Examples:

```asm
ldrb  w8, [x0, #0x80]    ; load 1 byte (alive flag)
ldr   s1, [x0, #0xb0]    ; load 4-byte float (health)
ldr   d0, [x19, #0x78]   ; load 8 bytes (Vector2 velocity)
ldr   q0, [x0, #0x30]    ; load 16 bytes
strb  wzr, [x0, #0x80]   ; store zero byte
str   s0, [x0, #0xb0]    ; store float
```

---

## 3. Scaled vs. unscaled offsets

`ldr`/`str` encode a 12-bit unsigned offset **scaled by the access size**:

- 32-bit access: offset must be a multiple of 4.
- 64-bit access: offset must be a multiple of 8.
- 128-bit access: offset must be a multiple of 16.

`ldur`/`stur` encode a signed 9-bit **unscaled byte offset** (`-256` to
`+255`), with no alignment requirement.

That is why you see both forms:

```asm
str   q0, [x0, #0x30]    ; scaled, offset is a multiple of 16
stur  q0, [x0, #0x8]     ; unscaled, offset is not a multiple of 16
ldur  x0, [x29, #-0xe0]  ; negative offset, must use unscaled
```

---

## 4. Pre-index and post-index

### Base + offset (no writeback)

```asm
ldr s1, [x0, #0xb0]
```

`x0` is unchanged.

### Pre-index `[base, #off]!`

Updates the base **before** accessing memory:

```asm
stp x29, x30, [sp, #-0x20]!
```

This does:

1. `sp = sp - 0x20`
2. store `x29`, `x30` at `[sp]`, `[sp + 8]`

### Post-index `[base], #off`

Accesses memory **first**, then updates the base:

```asm
ldp x29, x30, [sp], #0x20
```

This does:

1. load `x29`, `x30` from `[sp]`, `[sp + 8]`
2. `sp = sp + 0x20`

Post-index is the standard epilogue “pop” form.

---

## 5. Load/store pairs

`ldp`/`stp` move two registers to two consecutive memory slots:

```asm
stp w21, w20, [x0, #0x84]   ; store w21 at x0+0x84, w20 at x0+0x88
ldp s2, s3, [x0, #0x14]     ; load s2 from x0+0x14, s3 from x0+0x18
```

This is why a single instruction can initialize two adjacent fields, such as
`windowWidth` and `windowHeight`.

---

## 6. PC-relative addresses: `adrp` + `add`

To load the address of a string or global:

```asm
adrp x1, 1 ; 0x100001000
add  x1, x1, #0xa4
```

1. `adrp` computes the **4 KB page base** of the target relative to `pc`.
2. `add` adds the **12-bit offset within that page**.

Result: `x1 = 0x1000010a4`, the address of `"Hello World!"`.

`adrp` is also used to load the address of a global variable:

```asm
adrp x8, 148 ; 0x100095000
ldr  x8, [x8, #0xaa0]   ; load a global pointer
```

---

## 7. Reading a real access

```asm
ldr s1, [x0, #0xb0]
```

Break it down:

- `x0` is the base pointer (`this`, a `Character*`).
- `0xb0` is the byte offset of the `health` member.
- `s1` receives a 4-byte float.
- No writeback: `x0` is unchanged.

That is a member load in a C++ method. The same pattern with `str` is a member
store.

---

## 8. Key takeaways

- `movz`/`movk`/`movn` build constants in 16-bit chunks.
- Float constants are often moved as integer bits and then `fmov`.
- `ldr`/`str` use scaled offsets; `ldur`/`stur` use unscaled signed offsets.
- Pre-index updates before access; post-index updates after.
- `ldp`/`stp` move pairs of registers.
- `adrp` + `add` computes a full address.
- `[x0, #off]` is member access when `x0` is `this`.

---

## Exercises

1. Which instruction would you use to load a `float` at `[x0 + 0xb0]`?
2. Why can’t `str q0, [x0, #0x8]` be encoded as a scaled `str`?
3. What are the two effects of `stp x29, x30, [sp, #-0x20]!`?
4. If `adrp x1, 1` gives `0x100001000`, what does `add x1, x1, #0xa4`
   produce?

---

**Next:** [Preamble 6 — Integer Logic and Branches](preamble-06-integer-logic-and-branches.md)
