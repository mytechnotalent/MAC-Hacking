# Preamble 11 — ARM64 Instruction Dictionary

> **Purpose:** A single-page reference for every instruction you will meet in
> this book, with exact meanings and examples. Use this as a lookup table while
> reading disassembly.

---

## 1. Data movement

| Instruction | Example | Meaning |
|---|---|---|
| `mov` | `mov x19, x0` | Copy register, or load a 16-bit immediate |
| `movz` | `movz x0, #0x1234, lsl #16` | Write 16-bit immediate, zero other bits |
| `movk` | `movk x0, #0x5678` | Insert 16-bit immediate, keep other bits |
| `movn` | `movn w0, #0` | Write bitwise NOT of immediate |
| `fmov` | `fmov s0, #1.0` | Load float constant or move bits into float register |
| `mov.16b` | `mov.16b v8, v0` | Copy 128-bit SIMD register |
| `movi.2d` | `movi.2d v0, #0` | Fill SIMD register with immediate (usually zero) |
| `scvtf` | `scvtf s0, w1` | Signed integer → float |
| `fcvtzs` | `fcvtzs w0, s0` | Float → signed integer (truncate) |

---

## 2. Arithmetic and logic

| Instruction | Example | Meaning |
|---|---|---|
| `add` | `add x0, x1, x2` | x0 = x1 + x2 |
| `adds` | `adds w0, w1, w2` | Add and set flags |
| `sub` | `sub sp, sp, #0x80` | Subtract |
| `subs` | `subs w0, w1, w2` | Subtract and set flags |
| `mul` | `mul w0, w1, w2` | Multiply |
| `madd` | `madd w0, w1, w2, w3` | w0 = (w1 * w2) + w3 |
| `msub` | `msub w0, w1, w2, w3` | w0 = w3 - (w1 * w2) |
| `sdiv` | `sdiv w9, w9, w10` | Signed divide |
| `udiv` | `udiv w9, w9, w10` | Unsigned divide |
| `and` | `and x0, x1, x2` | Bitwise AND |
| `orr` | `orr x16, x16, #0x2000000` | Bitwise OR |
| `eor` | `eor x0, x1, x2` | Bitwise XOR |
| `bic` | `bic x0, x1, x2` | x1 & ~x2 |
| `mvn` | `mvn x0, x1` | Bitwise NOT |
| `lsl` | `lsl x0, x1, #3` | Shift left |
| `lsr` | `lsr x0, x1, #3` | Logical shift right |
| `asr` | `asr x0, x1, #3` | Arithmetic shift right |
| `ror` | `ror x0, x1, #3` | Rotate right |
| `clz` | `clz x0, x1` | Count leading zeros |
| `rbit` | `rbit x0, x1` | Reverse bits |
| `rev` | `rev x0, x1` | Reverse byte order |

---

## 3. Compare and branch

| Instruction | Example | Meaning |
|---|---|---|
| `cmp` | `cmp w8, #0x1` | Set flags from w8 - 1 |
| `cmn` | `cmn w0, w1` | Set flags from w0 + w1 |
| `tst` | `tst w0, w1` | Set flags from w0 & w1 |
| `csel` | `csel x0, x1, x2, eq` | Conditional select |
| `cset` | `cset w0, eq` | Boolean from condition |
| `fcsel` | `fcsel s0, s1, s2, mi` | Conditional select for floats |
| `b` | `b label` | Unconditional branch |
| `bl` | `bl func` | Call: save return address in x30 |
| `br` | `br x8` | Branch to register |
| `blr` | `blr x8` | Call through register |
| `ret` | `ret` | Return to x30 |
| `cbz` | `cbz w0, label` | Branch if w0 == 0 |
| `cbnz` | `cbnz w0, label` | Branch if w0 != 0 |
| `tbz` | `tbz w8, #0, label` | Branch if bit 0 == 0 |
| `tbnz` | `tbnz w8, #0, label` | Branch if bit 0 == 1 |

### Conditional branch suffixes

| Suffix | Meaning |
|---|---|
| `eq` | equal |
| `ne` | not equal |
| `lt` / `le` / `gt` / `ge` | signed comparisons |
| `hi` / `hs` / `lo` / `ls` | unsigned comparisons (and float `>` after `fcmp`) |
| `mi` / `pl` | negative / positive-or-zero |
| `vs` / `vc` | overflow / no overflow |

---

## 4. Loads and stores

| Instruction | Example | Meaning |
|---|---|---|
| `ldr` | `ldr s1, [x0, #0xb0]` | Load register from scaled offset |
| `str` | `str s0, [x0, #0xb0]` | Store register to scaled offset |
| `ldur` | `ldur x8, [x0, #0x44]` | Load from unscaled signed offset |
| `stur` | `stur q0, [x0, #0x8]` | Store to unscaled signed offset |
| `ldrb` | `ldrb w8, [x0, #0x80]` | Load byte, zero-extend |
| `ldrsb` | `ldrsb w8, [sp, #0x17]` | Load byte, sign-extend |
| `strb` | `strb wzr, [x0, #0x80]` | Store byte |
| `ldrh` | `ldrh w0, [x1]` | Load halfword |
| `strh` | `strh w0, [x1]` | Store halfword |
| `ldp` | `ldp x29, x30, [sp, #0x40]` | Load pair |
| `stp` | `stp x29, x30, [sp, #-0x20]!` | Store pair |
| `ld1` | `ld1 {v0.4s}, [x0]` | NEON load |
| `st1` | `st1 {v0.4s}, [x0]` | NEON store |
| `adrp` | `adrp x1, 1` | 4 KB page base of PC-relative target |
| `adr` | `adr x0, label` | PC-relative address (±1 MB) |

---

## 5. Floating point and NEON

| Instruction | Example | Meaning |
|---|---|---|
| `fadd` | `fadd s0, s1, s2` | Float add |
| `fsub` | `fsub s0, s1, s2` | Float subtract |
| `fmul` | `fmul s0, s1, s2` | Float multiply |
| `fdiv` | `fdiv s0, s1, s2` | Float divide |
| `fneg` | `fneg s0, s0` | Negate |
| `fsqrt` | `fsqrt s0, s0` | Square root |
| `fcmp` | `fcmp s0, #0.0` | Compare floats |
| `fmadd` | `fmadd s0, s1, s2, s3` | s0 = s3 + (s1 * s2) |
| `fmsub` | `fmsub s0, s1, s2, s3` | s0 = s3 - (s1 * s2) |
| `fadd.2s` | `fadd.2s v0, v1, v2` | Two-lane float add |
| `fsub.2s` | `fsub.2s v0, v0, v1` | Two-lane float subtract |
| `fmul.2s` | `fmul.2s v2, v3, v2[0]` | Two-lane multiply by scalar |
| `fmls.2s` | `fmls.2s v0, v2, v1[0]` | Two-lane fused multiply-subtract |

---

## 6. Atomics and barriers

| Instruction | Example | Meaning |
|---|---|---|
| `ldxr` | `ldxr x0, [x1]` | Exclusive load |
| `stxr` | `stxr w2, x0, [x1]` | Exclusive store |
| `ldadd` | `ldadd x0, x1, [x2]` | Atomic add |
| `swp` | `swp x0, x1, [x2]` | Atomic swap |
| `cas` | `cas x0, x1, [x2]` | Compare-and-swap |
| `ldar` | `ldar x0, [x1]` | Load-acquire |
| `stlr` | `stlr x0, [x1]` | Store-release |
| `dmb` | `dmb ish` | Data memory barrier |
| `dsb` | `dsb ish` | Data sync barrier |
| `isb` | `isb` | Instruction sync barrier |

---

## 7. System and special

| Instruction | Example | Meaning |
|---|---|---|
| `nop` | `nop` | No operation |
| `svc` | `svc #0` | System call |
| `hvc` | `hvc #0` | Hypervisor call |
| `smc` | `smc #0` | Secure monitor call |
| `brk` | `brk #0` | Breakpoint |
| `hlt` | `hlt #0` | Halt |
| `mrs` | `mrs x0, cntvct_el0` | Read system register |
| `msr` | `msr daifset, #0xf` | Write system register |
| `pacibsp` | `pacibsp` | Sign return address with SP |
| `autibsp` | `autibsp` | Authenticate return address |
| `pacib` | `pacib x0, x1` | Sign pointer |
| `autib` | `autib x0, x1` | Authenticate pointer |
| `xpacd` | `xpacd x0` | Strip PAC bits |
| `bti` | `bti c` | Branch target identification |

---

## 8. Common instruction byte encodings

| Instruction | 32-bit value | File bytes (LE) |
|---|---|---|
| `nop` | `0xd503201f` | `1f 20 03 d5` |
| `ret` | `0xd65f03c0` | `c0 03 5f d6` |
| `strb wzr, [x0, #0x80]` | `0x3902001f` | `1f 00 02 39` |
| `fsub s0, s1, s0` | `0x1e203820` | `20 38 20 1e` |
| `fadd s0, s1, s0` | `0x1e202820` | `20 28 20 1e` |

---

## 9. lldb cheat sheet

```sh
lldb ./binary
(lldb) settings set target.disable-aslr true
(lldb) breakpoint set --name main
(lldb) breakpoint set --address 0x100001644
(lldb) run
(lldb) register read x0 x1 s0
(lldb) memory read --format s --count 32 0x1000010a4
(lldb) memory write 0x1000010aa 0x43 0x6f 0x72 0x61 0x21 0x00
(lldb) disassemble --address 0x100001644
(lldb) thread step-inst
(lldb) continue
(lldb) bt
(lldb) image lookup --address 0x100001644
```

---

## 10. otool cheat sheet

```sh
otool -tv binary              # disassemble __text
otool -tv -p _main binary     # disassemble one function by symbol
otool -L binary               # linked libraries
otool -hv binary              # Mach-O header
otool -l binary               # load commands / segments / sections
strings -t x binary           # strings with file offsets
nm binary                     # symbol table
```

---

## 11. Key takeaways

- This dictionary covers every instruction used in the book.
- Learn the core set: `mov`, `ldr`, `str`, `add`, `sub`, `cmp`, `b.*`,
  `cbz`, `tbz`, `bl`, `ret`, `nop`.
- Floats use `s`/`d`/`v` registers and `f`-prefixed instructions.
- `nop` and `ret` are your most common patch tools.
- When in doubt, use lldb or Ghidra to confirm the exact bytes.

---

**Next:** [Chapter 1 — Hello World](chapter-01-hello-world.md)
