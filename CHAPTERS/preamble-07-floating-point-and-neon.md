# Preamble 7 — Floating Point and NEON

> **Learning objectives**
> - Read IEEE-754 single-precision floats from hex.
> - Use scalar float instructions.
> - Use fused multiply-add/subtract.
> - Understand 2-lane NEON vector operations on `Vector2`.
> - Recognize float constants in disassembly.

Games are full of floats: positions, velocities, health, scale, deltas. ARM64
has a separate floating-point/SIMD unit with its own registers and
instructions.

---

## 1. IEEE-754 single precision in one page

A 32-bit `float` has:

- 1 sign bit
- 8 exponent bits (biased by 127)
- 23 fraction bits

You do not need to encode floats by hand, but you must recognize common
constants. Because compilers often load a float as an integer bit pattern:

```asm
mov   w8, #0x42c80000
fmov  s0, w8
```

you will see these hex values in disassembly:

| Float | Hex | Bytes (LE) |
|-------|-----|------------|
| `0.0f` | `0x00000000` | `00 00 00 00` |
| `0.5f` | `0x3f000000` | `00 00 00 3f` |
| `1.0f/12.0f` | `0x3daaaaab` | `ab aa aa 3d` |
| `1.0f` | `0x3f800000` | `00 00 80 3f` |
| `-1.0f` | `0xbf800000` | `00 00 80 bf` |
| `3.5f` | `0x40600000` | `00 00 60 40` |
| `4.0f` | `0x40800000` | `00 00 80 40` |
| `10.0f` | `0x41200000` | `00 00 20 41` |
| `25.0f` | `0x41c80000` | `00 00 c8 41` |
| `35.0f` | `0x420c0000` | `00 00 0c 42` |
| `55.0f` | `0x425c0000` | `00 00 5c 42` |
| `100.0f` | `0x42c80000` | `00 00 c8 42` |
| `300.0f` | `0x43960000` | `00 00 96 43` |
| `384.0f` | `0x43c00000` | `00 00 c0 43` |
| `400.0f` | `0x43c80000` | `00 00 c8 43` |
| `500.0f` | `0x43fa0000` | `00 00 fa 43` |
| `600.0f` | `0x44160000` | `00 00 16 44` |
| `700.0f` | `0x442f0000` | `00 00 2f 44` |
| `800.0f` | `0x44480000` | `00 00 48 44` |

If you want to compute your own, Python helps:

```python
import struct
print(hex(struct.unpack("<I", struct.pack("<f", 100.0))[0]))
```

```
0x42c80000
```

---

## 2. Scalar floating-point instructions

```asm
fadd  s0, s1, s2   ; s0 = s1 + s2
fsub  s0, s1, s2   ; s0 = s1 - s2
fmul  s0, s1, s2   ; s0 = s1 * s2
fdiv  s0, s1, s2   ; s0 = s1 / s2
fneg  s0, s0       ; s0 = -s0
fsqrt s0, s0       ; s0 = sqrt(s0)
fcmp  s0, s1       ; compare, set NZCV
fmov  s0, s1       ; copy float
fmov  s0, w1       ; reinterpret integer bits as float
scvtf s0, w1       ; signed int -> float
fcvtzs w0, s0      ; float -> signed int (truncate)
```

Examples from the game:

```asm
fadd  s0, s0, s1        ; runningTime += deltaTime
fmul  s0, s8, s0        ; deltaTime * damagePerSec
fdiv  s2, s3, s2        ; 1.0 / length
fsqrt s0, s0            ; Vector2Length
```

---

## 3. Fused multiply-add/subtract

`fmadd` and `fmsub` combine a multiply and an add/subtract in one instruction:

```asm
fmadd s0, s1, s2, s3    ; s0 = s3 + (s1 * s2)
fmsub s0, s1, s2, s3    ; s0 = s3 - (s1 * s2)
```

`Vector2Length` is a great example:

```asm
fmul  s1, s1, s1        ; s1 = v.y * v.y
fmadd s0, s0, s0, s1    ; s0 = s1 + (v.x * v.x)
fsqrt s0, s0            ; sqrt(v.x^2 + v.y^2)
```

---

## 4. NEON vector basics

A `Vector2` is two `float`s (8 bytes). The compiler can pack it into a 64-bit
`d` register and treat it as `vN.2s` (two 32-bit lanes).

```asm
fadd.2s v0, v1, v2      ; both .x and .y added
fsub.2s v0, v1, v2      ; both .x and .y subtracted
fmul.2s v0, v1, v2[0]   ; both lanes multiplied by scalar lane 0
fmls.2s v0, v2, v1[0]   ; v0.xy -= v2.xy * v1.x
```

Loading and storing:

```asm
ldr d0, [x0, #0x78]     ; load 8 bytes: {x, y}
str d0, [x0, #0x78]     ; store 8 bytes
ldr q0, [x0, #0x30]     ; load 16 bytes
str q0, [x0, #0x30]     ; store 16 bytes
```

Moving lanes:

```asm
mov.16b v8, v0          ; copy all 16 bytes
mov s1, v0[1]           ; extract lane 1 (.y) into s1
movi.2d v0, #0          ; set all 128 bits to zero
```

Why does returning a `Vector2` put `.x` in `s0` and `.y` in `s1`? Because the
calling convention returns it in consecutive float registers. The compiler uses
`mov s1, v0[1]` to place the second lane.

---

## 5. Float comparisons

`fcmp` sets `NZCV` differently from integer `cmp`:

| Condition | Flags |
|---|---|
| `s0 == s1` | `N=0, Z=1, C=1, V=0` |
| `s0 < s1` | `N=1, Z=0, C=0, V=0` |
| `s0 > s1` | `N=0, Z=0, C=1, V=0` |
| unordered (NaN) | `N=0, Z=0, C=1, V=1` |

That is why compilers often use `b.hi` for “greater than” after `fcmp`, and
`b.mi` for “less than zero”.

Example:

```asm
fcmp s0, #0.0
b.hi done       ; if s0 > 0.0, skip death
strb wzr, [x0, #0x80]
done:
```

---

## 6. Reading floats in Ghidra

Ghidra’s decompiler usually displays float constants as decimals. In the
Listing view, you may see:

```asm
fmov s0, #4.00000000
```

or a load from a constant pool:

```asm
ldr d0, [x8, #0x580]
```

Right-click the `0x100071580` address and inspect the data to see the raw
floats. Cross-referencing the constant pool is a fast way to find
`updateTime`, `speed`, `scale`, and other gameplay values.

---

## 7. Key takeaways

- Floats are 32-bit IEEE-754; learn the common hex patterns.
- `fadd`/`fsub`/`fmul`/`fdiv` operate on registers.
- `fmadd`/`fmsub` fuse multiply with add/subtract.
- `Vector2` often lives in a `d` register and is processed as `vN.2s`.
- `fcmp` + `b.hi` is the usual “greater than” pattern.
- `fmul.2s` and `fadd.2s` do `.x` and `.y` simultaneously.

---

## Exercises

1. What is `0x42c80000` as a float?
2. Why does returning a `Vector2` use `s0` and `s1`?
3. What does `fmsub s1, s3, s0, s1` compute?
4. If `fcmp s0, #0.0` then `b.hi target`, when is the branch taken?
5. What is the difference between `fadd s0, s1, s2` and `fadd.2s v0, v1, v2`?

---

**Next:** [Preamble 8 — The Stack and Calling Convention](preamble-08-stack-and-calling-convention.md)
