# macOS ARM64 (AArch64) Assembly — Complete Student Tutorial & Reference

This document teaches Apple Silicon (ARM64 / AArch64) assembly from absolute scratch. Nothing is abstracted or skipped. Every concept, register, instruction, memory mode, floating-point encoding, C++ object layout, and system call is explained at the bit and byte level, using real instructions from `bin/game-stripped`.

---

## Table of Contents

1. [How the ARM64 CPU Executes Code](#1-how-the-arm64-cpu-executes-code)
2. [Bytes, Hexadecimal, and Little-Endian Memory](#2-bytes-hexadecimal-and-little-endian-memory)
3. [Complete Register Architecture](#3-complete-register-architecture)
4. [The Processor State Flags (`NZCV`)](#4-the-processor-state-flags-nzcv)
5. [Instruction Encoding: Why Every Instruction Is 4 Bytes](#5-instruction-encoding-why-every-instruction-is-4-bytes)
6. [Moving Constants and Immediates (`mov`, `movz`, `movk`, `movn`)](#6-moving-constants-and-immediates-mov-movz-movk-movn)
7. [Memory Addressing Modes and PC-Relative Loads (`ldr`, `str`, `ldur`, `stur`, `ldp`, `stp`, `adrp`)](#7-memory-addressing-modes-and-pc-relative-loads-ldr-str-ldur-stur-ldp-stp-adrp)
8. [Integer Arithmetic, Shifts, and Bitwise Logic](#8-integer-arithmetic-shifts-and-bitwise-logic)
9. [Comparisons, Conditional Branches, and Bit-Test Branches (`cmp`, `b.cond`, `cbz`, `tbz`, `csel`)](#9-comparisons-conditional-branches-and-bit-test-branches-cmp-bcond-cbz-tbz-csel)
10. [IEEE-754 Floating-Point & NEON Vector Instructions](#10-ieee-754-floating-point--neon-vector-instructions)
11. [The Stack, Function Prologues, Epilogues, and Stack Canaries](#11-the-stack-function-prologues-epilogues-and-stack-canaries)
12. [The macOS ARM64 Calling Convention (AAPCS64)](#12-the-macos-arm64-calling-convention-aapcs64)
13. [How C++ Compiles to ARM64 Assembly (`this`, Struct Offsets, Vtables, RTTI, SSO Strings)](#13-how-c-compiles-to-arm64-assembly-this-struct-offsets-vtables-rtti-sso-strings)
14. [macOS ARM64 System Calls (`svc #0`)](#14-macos-arm64-system-calls-svc-0)
15. [Mach-O Binary Structure & Code Signing on Apple Silicon](#15-mach-o-binary-structure--code-signing-on-apple-silicon)
16. [Complete Instruction Dictionary for `game-stripped`](#16-complete-instruction-dictionary-for-game-stripped)

---

## 1. How the ARM64 CPU Executes Code

An Apple Silicon CPU (M1, M2, M3, M4) runs the **AArch64** execution state of the ARMv8-A / ARMv9-A architecture.

At the hardware level, the CPU only does three things in an endless cycle:

1. **Fetch:** Read the 4-byte (32-bit) machine instruction located at the memory address held in the **Program Counter (`pc`)** register.
2. **Decode:** Interpret the 32 bits of that instruction to determine the operation (opcode), source registers, destination register, and immediate constants.
3. **Execute:** Perform the calculation in the Arithmetic Logic Unit (ALU) or Floating-Point/SIMD Unit, read/write RAM if it is a load/store instruction, and advance `pc` by `4` bytes (`pc = pc + 4`), or set `pc` to a branch target address.

 unlike x86-64 (where instructions vary from 1 to 15 bytes), **every single AArch64 instruction is fixed at exactly 4 bytes (32 bits) and must be aligned to a 4-byte memory address** (an address ending in `0`, `4`, `8`, or `c` in hexadecimal).

---

## 2. Bytes, Hexadecimal, and Little-Endian Memory

### Bits, Nibbles, and Bytes
- **1 bit** = `0` or `1`
- **4 bits (1 nibble)** = 1 hexadecimal digit (`0`–`f`, where `a`=10, `b`=11, `c`=12, `d`=13, `e`=14, `f`=15)
- **8 bits (1 byte)** = 2 hex digits (`0x00` to `0xff`, unsigned `0` to `255`, signed `-128` to `127`)
- **16 bits (halfword)** = 2 bytes = 4 hex digits
- **32 bits (word / single-precision `float` / `int`)** = 4 bytes = 8 hex digits
- **64 bits (doubleword / pointer / `long` / `double`)** = 8 bytes = 16 hex digits
- **128 bits (quadword / SIMD vector)** = 16 bytes = 32 hex digits

### Little-Endian Byte Order
Apple Silicon stores multi-byte values in **Little-Endian** order: **the Least Significant Byte (LSB) is stored at the lowest memory address**.

For example, consider the 32-bit ARM64 `nop` (No Operation) instruction:
- Its 32-bit architectural value is **`0xd503201f`**.
- Broken into 4 bytes from Most Significant to Least Significant: `d5` `03` `20` `1f`.
- In memory (and in Ghidra's Listing view or `xxd`), the lowest byte `1f` comes first:
  ```
  Address       Bytes in File     32-bit Value    Disassembly
  0x100001658   1f 20 03 d5       0xd503201f      nop
  ```
**Crucial Rule for Binary Patching:** Whenever you read bytes in a hex editor or Ghidra's byte column, the 4 bytes of an instruction are reversed relative to its 32-bit hexadecimal integer representation.

---

## 3. Complete Register Architecture

Registers are ultra-fast storage locations wired directly inside the CPU core. ARM64 is a **Load/Store Architecture**: you cannot add or compare values directly in RAM. You must first **load** values from RAM into registers (`ldr`), operate on the registers (`add`, `sub`, `fcmp`), and **store** the result back to RAM (`str`).

### 3.1 General-Purpose Integer Registers (`x0`–`x30`, `w0`–`w30`)

There are 31 general-purpose integer registers, numbered `0` to `30`. Each register is **64 bits (8 bytes)** wide, and can be accessed in two ways:

- **`x0` through `x30`**: All **64 bits** (bits `[63:0]`). Used for 64-bit integers (`long`, `size_t`) and **all memory pointers** (`Character*`, `Enemy*`, `const char*`).
- **`w0` through `w30`**: The **lower 32 bits** (bits `[31:0]`) of the exact same physical register `x0`–`x30`. Used for 32-bit integers (`int`, `unsigned int`) and smaller integer/boolean operations.

```
|<---------------------------- x0 (64 bits) ---------------------------->|
+-----------------------------------+------------------------------------+
|         Upper 32 bits [63:32]     |        w0: Lower 32 bits [31:0]    |
+-----------------------------------+------------------------------------+
```

**Hardware Rule:** Writing to a 32-bit `wN` register **automatically zeros the upper 32 bits** of `xN`! Reading `wN` ignores the upper 32 bits.

| Register (64-bit) | Register (32-bit) | Architectural Name | Role in macOS ARM64 ABI | Saved By |
|---|---|---|---|---|
| `x0`–`x7` | `w0`–`w7` | Argument / Return | Integer/pointer arguments 1–8 passed into functions. `x0` (and `x1`) hold the return value. In C++ methods, **`x0` is always the `this` pointer**. | Caller |
| `x8` | `w8` | Indirect Result (XR) | Holds the memory address where a function should write a large returned `struct` (like raylib's 20-byte `Texture2D` or 24-byte `Image`). Also used as a scratch register. | Caller |
| `x9`–`x15` | `w9`–`w15` | Temporaries | Scratch registers for temporary calculations inside a function. Calling any function (`bl`) may overwrite them. | Caller |
| `x16`, `x17` | `w16`, `w17` | `IP0`, `IP1` | Intra-Procedure-call scratch registers. Used by the dynamic linker for symbol stubs (`dyld`) and **`x16` holds the syscall number for `svc #0`**. | Caller |
| `x18` | `w18` | Platform Register | **Strictly reserved by macOS kernel/TLS.** User code must never modify `x18`. | Reserved |
| `x19`–`x28` | `w19`–`w28` | Callee-Saved | Preserved across function calls. If a function wants to use `x19`, it must save the old `x19` on the stack in its prologue and restore it before `ret`. Compilers store `this` in `x19` across `bl` calls! | Callee |
| `x29` | `w29` | Frame Pointer (`fp`) | Points to the saved frame record (`[x29]` = previous `fp`, `[x29, #8]` = saved `lr`) on the stack. | Callee |
| `x30` | `w30` | Link Register (`lr`) | Holds the **return address** (the instruction after `bl`). The `ret` instruction jumps to `x30`. | Callee |

### 3.2 Dedicated Special Registers (`sp`, `xzr`/`wzr`, `pc`)

In ARM64 instruction encodings, the 5-bit register field (`0`–`31`) has value `31` (`0b11111`) overloaded depending on the instruction:

- **`sp` (Stack Pointer):** Points to the current top (lowest address) of the active stack frame. Must be **16-byte aligned** (divisible by `0x10`) whenever memory is accessed via `sp` or a function is called.
- **`xzr` (64-bit Zero Register) / `wzr` (32-bit Zero Register):**
  - When used as a **source** register, it always supplies the value **`0`** (`0x0000000000000000` for `xzr`, `0x00000000` for `wzr`).
  - When used as a **destination** register (like in `cmp x0, x1`, which is really `subs xzr, x0, x1`), the result is discarded into the void and only the CPU flags are updated.
  - Example from `game-stripped` at `0x100001658`:
    ```asm
    strb wzr, [x0, #0x80]
    ```
    This takes the lowest byte of `wzr` (which is `0x00`) and stores that 1 byte to memory at `x0 + 0x80`.
- **`pc` (Program Counter):** Holds the address of the currently executing instruction. You cannot directly `mov` into `pc`; only branches (`b`, `bl`, `br`, `blr`, `ret`, `cbz`, `tbz`) modify `pc`.

### 3.3 Floating-Point and NEON SIMD Registers (`v0`–`v31`)

ARM64 has a separate bank of **32 vector/floating-point registers**, numbered `0` to `31`. Each register is **128 bits (16 bytes)** wide. Just like `w0` is the lower half of `x0`, `b0`, `h0`, `s0`, `d0`, and `q0` are different width views of the **same physical register `v0`**:

```
|<-------------------------------------- v0 / q0 (128 bits / 16 bytes) ------------------------------------->|
+-----------------------------------------------------+------------------------------------------------------+
|                Upper 64 bits [127:64]               |            d0 (64 bits / 8 bytes: double)            |
+-----------------------------------------------------+--------------------------+---------------------------+
                                                      |     Bits [63:32]         | s0 (32 bits / 4B: float)  |
                                                      +--------------------------+-------------+-------------+
                                                                                               | h0 (16-bit) |
                                                                                               +------+------+
                                                                                                      |b0(8b)|
                                                                                                      +------+
```

| Register View | Width | C/C++ Type | Usage in `game-stripped` |
|---|---|---|---|
| `b0`–`b31` | 8 bits (1 byte) | `uint8_t` | Byte lane operations |
| `h0`–`h31` | 16 bits (2 bytes) | `__fp16` | Half-precision float |
| `s0`–`s31` | 32 bits (4 bytes) | `float` | Single-precision floats (`health`, `speed`, `deltaTime`, `scale`, `width`, `height`) |
| `d0`–`d31` | 64 bits (8 bytes) | `double` or `Vector2` (`float x, y`) | Packed 2D vectors! Raylib's `Vector2` is two 32-bit floats (`8` bytes total), so the compiler often loads/stores an entire `Vector2` at once using a single 64-bit `d` register (`ldr d0, [x19, #0x78]`)! |
| `q0`–`q31` | 128 bits (16 bytes) | `Rectangle` (`4 floats`) or 16-byte struct chunk | Bulk memory copies! When copying a 20-byte `Texture2D`, the compiler copies the first 16 bytes with `ldr q0` / `str q0` and the last 4 bytes with `ldr w8` / `str w8`. |
| `v0.2s` | 64 bits (2 × 32-bit lanes) | `Vector2` SIMD math | Simultaneous X and Y float math! E.g. `fsub.2s v0, v0, v1` subtracts both `.x` and `.y` of two `Vector2` structs in a single instruction! |
| `v0.16b` | 128 bits (16 × 8-bit lanes) | Register copy | `mov.16b v8, v0` copies all 128 bits of `v0` into `v8`. |

**Preservation Rule for `v0`–`v31`:**
- `v0`–`v7`: Pass floating-point and vector arguments (`s0` = 1st float arg, `s1` = 2nd float arg, etc.) and return float/vector values (`Rectangle` of 4 floats is returned in `s0, s1, s2, s3`!). Caller-saved.
- `v8`–`v15`: **Callee-saved**, but **only the lower 64 bits (`d8`–`d15`)** must be preserved across calls (`stp d9, d8, [sp, ...]`).
- `v16`–`v31`: Caller-saved temporary registers.

---

## 4. The Processor State Flags (`NZCV`)

Inside the CPU's `PSTATE` register are 4 condition code bits called **`NZCV`**. Comparison instructions (`cmp`, `cmn`, `tst`, `fcmp`) and flag-setting math instructions (`adds`, `subs`, `ands`) update these 4 bits:

- **`N` (Negative, bit 31):** Set to `1` if the result of the operation had its most significant bit (sign bit) set (i.e., the result is negative when viewed as a signed number).
- **`Z` (Zero, bit 30):** Set to `1` if the result was **exact zero** (`0`). (If `cmp a, b` computes `a - b == 0`, then `a == b`, so `Z = 1`).
- **`C` (Carry / Unsigned Borrow, bit 29):**
  - For addition (`adds`): Set to `1` if unsigned overflow occurred.
  - For subtraction/comparison (`subs`/`cmp a, b`): In ARM64, **`C = 1` means NO borrow occurred** (i.e. `a >= b` unsigned), and **`C = 0` means borrow occurred** (i.e. `a < b` unsigned).
  - For floating-point comparison (`fcmp a, b`):
    - If `a == b`: `N=0, Z=1, C=1, V=0`
    - If `a < b`: `N=1, Z=0, C=0, V=0`
    - If `a > b`: `N=0, Z=0, C=1, V=0`
    - If either is `NaN` (unordered): `N=0, Z=0, C=1, V=1`
- **`V` (oVerflow, bit 28):** Set to `1` if signed two's-complement overflow occurred (e.g., subtracting a positive number from a large negative number wrapped around).

---

## 5. Instruction Encoding: Why Every Instruction Is 4 Bytes

Understanding how instructions are encoded into 32 bits lets you craft binary patches by hand. Let's look at the exact 32-bit binary layout of the instructions you will patch in `game-stripped`:

### 5.1 `nop` (No Operation)
- **32-bit Hex:** `0xd503201f`
- **Little-Endian Bytes in File:** `1f 20 03 d5`
- **Effect:** Does nothing except advance `pc` by 4 bytes. Replacing any 4-byte instruction with `1f 20 03 d5` deletes that instruction's behavior without shifting any addresses in the binary.

### 5.2 `ret` (Return from Subroutine)
- **32-bit Hex:** `0xd65f03c0` (returns to `x30` / `lr`)
- **Little-Endian Bytes in File:** `c0 03 5f d6`
- **Bit Layout:**
  ```
  1101011 0 0 10 11111 0000 0 0 11110 00000
  |       |   |  |              |     +-- 00000 (unused)
  |       |   |  |              +-------- Rn = 11110 (30 = x30 / lr)
  |       |   +--+----------------------- Opcode for RET
  +-------+------------------------------ Unconditional branch (register)
  ```
- **Patching Trick:** Putting `c0 03 5f d6` (`ret`) at the very first instruction of any void function (provided it hasn't modified `sp` yet) turns the entire function into an instant no-op!

### 5.3 `strb wzr, [x0, #0x80]` (Store Byte Unsigned Offset)
- **Location in `game-stripped`:** `0x100001658`
- **Little-Endian Bytes in File:** `1f 00 02 39`
- **32-bit Hex:** `0x3902001f`
- **Bit Layout:**
  ```
  00 111 0 01 00 000010000000 00000 11111
  |  |     |  |  |            |     +-- Rt = 11111 (31 = wzr, value 0)
  |  |     |  |  |            +-------- Rn = 00000 (0 = x0, base pointer)
  |  |     |  |  +--------------------- imm12 = 0x080 (128 = 0x80 byte offset)
  |  +-----+--+------------------------ Opcode for STRB (unsigned offset)
  +------------------------------------ Size = 00 (8-bit byte)
  ```

### 5.4 `fsub s0, s1, s0` vs `fadd s0, s1, s0`
- **Location in `game-stripped`:** `0x100001648`
- **`fsub s0, s1, s0`:**
  - **32-bit Hex:** `0x1e203820` -> **Bytes in File:** `20 38 20 1e`
- **`fadd s0, s1, s0`:**
  - **32-bit Hex:** `0x1e202820` -> **Bytes in File:** `20 28 20 1e`
- Notice that `fsub` and `fadd` differ by **only a single bit** (`0x38` vs `0x28` in the second byte)! Changing byte `0x1649` from `38` to `28` turns `health - damage` into `health + damage`!

---

## 6. Moving Constants and Immediates (`mov`, `movz`, `movk`, `movn`)

Because every ARM64 instruction is only 32 bits long, it is mathematically impossible to fit both an opcode and an arbitrary 64-bit (or even 32-bit) constant inside a single instruction.

ARM64 solves this with 16-bit chunk instructions:
- **`movz xD, #imm16, lsl #shift`** (*Move Wide with Zero*): Writes a 16-bit constant into bits `[15:0]`, `[31:16]`, `[47:32]`, or `[63:48]` of `xD`, and **zeros all other bits**. (Disassemblers often write `mov` as an alias for `movz`).
- **`movk xD, #imm16, lsl #shift`** (*Move Wide with Keep*): Writes a 16-bit constant into the specified 16-bit slot of `xD` while **keeping all other bits unchanged**.
- **`movn xD, #imm16, lsl #shift`** (*Move Wide with NOT*): Writes the bitwise inverse (`~`) of the shifted 16-bit constant into `xD`. Used for negative numbers (e.g., `mov w1, #-1` is encoded as `movn w1, #0`).

### Real Example from `game-stripped` (`_main` at `0x100001cb4`):
How did the compiler load the 8-byte ASCII string `"Health: "` without storing it in the string table? It built the 8 ASCII bytes directly into the 64-bit register `x25` using one `mov` (`movz`) and three `movk` instructions!

```asm
0000000100001cb4: mov  x25, #0x6548            ; bits [15:0]  = 0x6548 ('H'=0x48, 'e'=0x65)
0000000100001cb8: movk x25, #0x6c61, lsl #16   ; bits [31:16] = 0x6c61 ('a'=0x61, 'l'=0x6c)
0000000100001cbc: movk x25, #0x6874, lsl #32   ; bits [47:32] = 0x6874 ('t'=0x74, 'h'=0x68)
0000000100001cc0: movk x25, #0x203a, lsl #48   ; bits [63:48] = 0x203a (':'=0x3a, ' '=0x20)
```
After `0x100001cc0`, `x25` holds `0x203a68746c616548`. When stored to memory in Little-Endian order (`str x25, [sp]` at `0x100001d5c`), the bytes in memory are:
`48 65 61 6c 74 68 3a 20` = `"Health: "`!

---

## 7. Memory Addressing Modes and PC-Relative Loads (`ldr`, `str`, `ldur`, `stur`, `ldp`, `stp`, `adrp`)

### 7.1 Width Suffixes for Load (`ldr`) and Store (`str`)
| Load | Store | Size | Extension |
|---|---|---|---|
| `ldrb wD, [xN, #off]` | `strb wD, [xN, #off]` | 1 byte (8 bits) | Zero-extends into `wD` |
| `ldrsb wD, [xN, #off]` | — | 1 byte (8 bits) | Sign-extends bit 7 into bits `[31:8]` of `wD` |
| `ldrh wD, [xN, #off]` | `strh wD, [xN, #off]` | 2 bytes (16 bits) | Zero-extends into `wD` |
| `ldrsh wD, [xN, #off]` | — | 2 bytes (16 bits) | Sign-extends bit 15 into `wD` (or `xD`) |
| `ldr wD, [xN, #off]` | `str wD, [xN, #off]` | 4 bytes (32 bits) | Zero-extends into `xD` |
| `ldr xD, [xN, #off]` | `str xD, [xN, #off]` | 8 bytes (64 bits) | Full 64-bit integer/pointer |
| `ldr sD, [xN, #off]` | `str sD, [xN, #off]` | 4 bytes (32 bits) | Single-precision `float` |
| `ldr dD, [xN, #off]` | `str dD, [xN, #off]` | 8 bytes (64 bits) | `double` or 2 × `float` (`Vector2`) |
| `ldr qD, [xN, #off]` | `str qD, [xN, #off]` | 16 bytes (128 bits) | 16-byte struct chunk |

### 7.2 Why You See Both `ldr`/`str` and `ldur`/`stur`
- **`ldr` / `str` (Scaled Unsigned Offset):** Encodes a 12-bit unsigned offset multiplied by the access size (`4` for 32-bit, `8` for 64-bit, `16` for 128-bit `q` registers). What if the compiler wants to store a 16-byte `q0` register at offset `#0x8` or `#0x44` (which is **not** a multiple of 16), or access a **negative** offset from the frame pointer like `[x29, #-0xe0]`?
- **`ldur` / `stur` (Unscaled Offset):** Encodes a signed 9-bit byte offset (`-256` to `+255`) with **no alignment multiplier required**. That is why `BaseCharacter::BaseCharacter` uses `stur q0, [x0, #0x8]` (since `0x8` is not divisible by 16) and `_main` uses `ldur x0, [x29, #-0xe0]` (since `-0xe0` is negative).

### 7.3 Addressing Modes (`[base]`, Pre-Index `!`, Post-Index)
1. **Base + Offset (No writeback):**
   ```asm
   ldr s1, [x0, #0xb0]          ; s1 = *(float*)(x0 + 0xb0). x0 is unchanged.
   ```
2. **Pre-Index (`[base, #off]!` — Update pointer FIRST, then access memory):**
   Used in function prologues to allocate stack space and push registers in one instruction:
   ```asm
   stp d9, d8, [sp, #-0x30]!    ; 1) sp = sp - 0x30
                                ; 2) *(double*)(sp + 0) = d9; *(double*)(sp + 8) = d8
   ```
3. **Post-Index (`[base], #off` — Access memory FIRST, then update pointer):**
   Used in function epilogues to pop registers and deallocate stack space in one instruction:
   ```asm
   ldp d9, d8, [sp], #0x30      ; 1) d9 = *(double*)(sp + 0); d8 = *(double*)(sp + 8)
                                ; 2) sp = sp + 0x30
   ```

### 7.4 Load/Store Pair (`ldp` / `stp`)
`ldp` and `stp` read or write **two adjacent registers** to two consecutive memory slots:
- `stp w21, w20, [x0, #0x84]` stores 4-byte `w21` at `x0 + 0x84` and 4-byte `w20` at `x0 + 0x88`! (In `Character::Character` at `0x10000123c`, this initializes both `windowWidth` and `windowHeight` in a single instruction!).
- `ldp s2, s3, [x0, #0x14]` loads 4-byte float `s2` from `x0 + 0x14` (`worldPos.x`) and 4-byte float `s3` from `x0 + 0x18` (`worldPos.y`) in a single instruction!

### 7.5 PC-Relative Addressing (`adrp` + `add` / `ldr`)
How does code at `0x100001ccc` load the address of the `"Game Over!"` string at `0x1000765f0`?
1. **`adrp x19, 117` (Address of 4KB Page):**
   Takes the current `pc` page (`0x100001000`, clearing the lower 12 bits), adds `117 * 0x1000` (`0x75000`), and puts the 4KB page base `0x100076000` into `x19`.
2. **`add x19, x19, #0x5f0` (Add 12-bit Page Offset):**
   Adds the lower 12 bits (`0x5f0`) to `x19`, producing the exact address `0x1000765f0` (`"Game Over!"`).

---

## 8. Integer Arithmetic, Shifts, and Bitwise Logic

```asm
add   w11, w9, #0x1            ; w11 = w9 + 1 (used for frame++ in BaseCharacter::tick)
sub   x8, x29, #0xe0           ; x8 = x29 - 0xe0 (address of local variable on stack)
sdiv  w9, w9, w10              ; signed integer division: w9 = w9 / w10
                               ; (used for width = texture.width / maxFrames at 0x100001384)
orr   x16, x16, #0x2000000     ; bitwise OR
and   x0, x1, x2               ; bitwise AND
eor   x0, x1, x2               ; bitwise XOR
lsl   x0, x1, #3               ; logical shift left by 3 bits (multiply by 8)
lsr   x0, x1, #3               ; logical shift right by 3 bits (unsigned divide by 8)
asr   x0, x1, #3               ; arithmetic shift right (preserves sign bit)
```

---

## 9. Comparisons, Conditional Branches, and Bit-Test Branches (`cmp`, `b.cond`, `cbz`, `tbz`, `csel`)

### 9.1 `cmp` and Conditional Branches (`b.cond`)
`cmp a, b` computes `a - b`, discards the result, and sets `NZCV`. A following `b.cond` jumps if the condition holds:

| Mnemonic | Meaning | Condition Flags | When Used |
|---|---|---|---|
| `b.eq` | Equal (`==`) | `Z == 1` | Signed, unsigned, or float equality |
| `b.ne` | Not Equal (`!=`) | `Z == 0` | Signed, unsigned, or float inequality |
| `b.lt` | Less Than (`<`) | `N != V` | Signed integer or float `<` |
| `b.le` | Less or Equal (`<=`) | `Z == 1 \|\| N != V` | Signed integer or float `<=` |
| `b.gt` | Greater Than (`>`) | `Z == 0 && N == V` | Signed integer or float `>` |
| `b.ge` | Greater or Equal (`>=`) | `N == V` | Signed integer or float `>=` |
| `b.hi` | Unsigned Higher (`>`) | `C == 1 && Z == 0` | Unsigned `>` **OR float `>` after `fcmp`!** |
| `b.hs` / `b.cs` | Unsigned Higher/Same (`>=`) | `C == 1` | Unsigned `>=` |
| `b.lo` / `b.cc` | Unsigned Lower (`<`) | `C == 0` | Unsigned `<` |
| `b.ls` | Unsigned Lower/Same (`<=`) | `C == 0 \|\| Z == 1` | Unsigned `<=` |
| `b.mi` | Minus / Negative (`< 0`) | `N == 1` | Value `< 0` (used after `fcmp s0, #0.0`) |
| `b.pl` | Plus / Positive or Zero (`>= 0`) | `N == 0` | Value `>= 0` |

**Why does `takeDamage` at `0x100001654` use `b.hi` after `fcmp s0, #0.0`?**
In C++, the code is:
```cpp
if (health <= 0.f) {
    setAlive(false);
}
```
To skip the `if`-body when `health <= 0.f` is **false** (i.e. when `health > 0.f` and not `NaN`), the compiler emits `fcmp s0, #0.0` followed by `b.hi 0x10000165c` (`C == 1 && Z == 0`, which is true when `s0 > 0.0`)!

### 9.2 Zero Branches (`cbz`, `cbnz`) and Bit-Test Branches (`tbz`, `tbnz`)
ARM64 can test a register and branch **without modifying the `NZCV` flags**:

- **`cbz w0, label`** (*Compare and Branch on Zero*): If `w0 == 0`, jump to `label`.
  - Used constantly after boolean C functions like `IsKeyDown`, `IsMouseButtonPressed`, and `CheckCollisionRecs`:
    ```asm
    0000000100001870: bl  _CheckCollisionRecs   ; returns 1 (true) or 0 (false) in w0
    0000000100001874: cbz w0, 0x10000189c       ; if w0 == 0 (no collision), skip damage!
    ```
- **`cbnz w0, label`** (*Compare and Branch on Non-Zero*): If `w0 != 0`, jump to `label`.
- **`tbz w8, #bit, label`** (*Test Bit and Branch if Zero*): Tests bit `#bit` of `w8`. If that single bit is `0`, jump to `label`.
  - Used in `_main` at `0x100001d54` to check `knight.getAlive()`:
    ```asm
    0000000100001d50: ldrb w8, [sp, #0x210]         ; load knight.alive (1 byte: 0 or 1)
    0000000100001d54: tbz  w8, #0x0, 0x100001f78    ; if bit 0 is 0 (dead), jump to "Game Over!"
    ```
  - Also used in `_main` at `0x100001d88` and `0x100001dc0`: `tbz w8, #0x1f, label` tests bit 31 (the sign bit of a sign-extended byte `ldrsb`) to check if a `std::string` is in Short String Mode (bit 7 = `0`) or Heap Allocated Long String Mode (bit 7 = `1`) before calling `operator delete` (`__ZdlPv`)!
- **`tbnz w0, #bit, label`** (*Test Bit and Branch if Non-Zero*): If bit `#bit` is `1`, jump to `label`.

### 9.3 Conditional Select (`csel` and `fcsel`) — Branchless `if/else`
Instead of branching for simple ternary expressions (`cond ? a : b`), ARM64 selects between two registers in 1 cycle:
- **`fcsel sD, sN, sM, cond`**: If `cond` is true, `sD = sN`; otherwise `sD = sM`.
  - Example from `BaseCharacter::tick` (`0x100001130`–`0x10000113c`):
    C++ source: `velocity.x < 0.f ? rightLeft = -1.f : rightLeft = 1.f;`
    Assembly:
    ```asm
    0000000100001130: fcmp  s0, #0.0          ; compare velocity.x (s0) with 0.0
    0000000100001134: fmov  s0, #1.00000000   ; s0 = +1.0f
    0000000100001138: fmov  s1, #-1.00000000  ; s1 = -1.0f
    000000010000113c: fcsel s0, s1, s0, mi    ; if Minus (velocity.x < 0), s0 = -1.0f, else +1.0f
    0000000100001140: str   s0, [x19, #0x54]  ; store into this->rightLeft
    ```
  - Example from `Character::tick` (`0x100001588`–`0x100001594`):
    C++ source: `rotation = IsMouseButtonDown(MOUSE_LEFT_BUTTON) ? 35.f : 0.f;` (or `-35.f : 0.f`)
    Assembly:
    ```asm
    0000000100001584: mov     w0, #0x0                  ; MOUSE_LEFT_BUTTON = 0
    0000000100001588: bl      _IsMouseButtonDown        ; returns non-zero if held
    000000010000158c: cmp     w0, #0x0                  ; check if held
    0000000100001590: movi.2d v0, #0000000000000000     ; s0 = 0.0f
    0000000100001594: fcsel   s12, s12, s0, ne          ; if held (ne), keep ±35.0f in s12, else 0.0f
    ```

---

## 10. IEEE-754 Floating-Point & NEON Vector Instructions

### 10.1 How 32-Bit Floats Are Stored in Hex (IEEE-754)
Every `float` in our game is a 32-bit IEEE-754 number (`1` sign bit, `8` exponent bits biased by 127, `23` fraction bits). Because ARM64 often loads floats via integer registers (`mov w8, #0x42c80000` followed by `fmov s0, w8`), recognizing these hex values lets you read every game constant instantly:

| Float Value | 32-bit IEEE-754 Hex | Little-Endian Bytes | Where It Appears in `game-stripped` |
|---|---|---|---|
| `0.0f` | `0x00000000` | `00 00 00 00` | Zero velocity, zero runningTime |
| `0.5f` | `0x3f000000` | `00 00 00 3f` | `Character::getScreenPos` (`0x1000013c4`: `movi.2s v2, #0x3f, lsl #24`) |
| `1.0f / 12.0f` (`0.08333f`) | `0x3daaaaab` | `ab aa aa 3d` | `BaseCharacter::updateTime` (`0x1000715a0`) |
| `1.0f` | `0x3f800000` | `00 00 80 3f` | `rightLeft = 1.0f`, `velocity += 1.0f` |
| `-1.0f` | `0xbf800000` | `00 00 80 bf` | `rightLeft = -1.0f`, `velocity -= 1.0f` |
| `3.5f` | `0x40600000` | `00 00 60 40` | `Enemy::speed` (`0x1000016ec`, `0x100001790`) |
| `4.0f` | `0x40800000` | `00 00 80 40` | `BaseCharacter::speed`, `scale`, `Prop::scale`, `mapScale` |
| `10.0f` | `0x41200000` | `00 00 20 41` | `Enemy::damagePerSec` (`0x1000715d0`) |
| `25.0f` | `0x41c80000` | `00 00 c8 41` | `Enemy::radius` (`0x1000715d4`) & sword left offset (`0x10000151c`) |
| `35.0f` | `0x420c0000` | `00 00 0c 42` | Sword right offset X & right swing rotation (`0x1000014b0`) |
| `-35.0f` | `0xc20c0000` (`-0x3df40000`) | `00 00 0c c2` | Sword left swing rotation (`0x100001568`) |
| `55.0f` | `0x425c0000` | `00 00 5c 42` | Sword offset Y (`0x1000014cc`, `0x100001544`, `0x1000015d0`) |
| `100.0f` | `0x42c80000` | `00 00 c8 42` | `Character::health` (`0x10000124c`: `mov x8, #0x42c8000000000000`) |
| `300.0f` | `0x43960000` | `00 00 96 43` | Rock Y (`300.f`) & Goblin Y (`300.f`) in `_main` |
| `384.0f` | `0x43c00000` | `00 00 c0 43` | `windowWidth` / `windowHeight` float in `_main` (`0x100001cc4`) |
| `400.0f` | `0x43c80000` | `00 00 c8 43` | Log X (`400.f`) in `_main` (`0x100001ae8`) |
| `500.0f` | `0x43fa0000` | `00 00 fa 43` | Log Y (`500.f`) & Slime X (`500.f`) in `_main` |
| `600.0f` | `0x44160000` | `00 00 16 44` | Rock X (`600.f`) in `_main` (`0x100001a78`) |
| `700.0f` | `0x442f0000` | `00 00 2f 44` | Slime Y (`700.f`) in `_main` (`0x100001c6c`) |
| `800.0f` | `0x44480000` | `00 00 48 44` | Goblin X (`800.f`) in `_main` (`0x100001ba4`) |

### 10.2 Scalar and Fused Floating-Point Instructions in `game-stripped`
- **`fadd s0, s1, s2`**: `s0 = s1 + s2`
- **`fsub s0, s1, s2`**: `s0 = s1 - s2`
- **`fmul s0, s1, s2`**: `s0 = s1 * s2`
- **`fdiv s0, s1, s2`**: `s0 = s1 / s2`
- **`fneg s0, s0`**: `s0 = -s0` (used in `_main` at `0x100001ce8` for `mapPos = Vector2Scale(knight.getWorldPos(), -1.f)`)
- **`fsqrt s0, s0`**: `s0 = sqrtf(s0)` (used in `Vector2Length` at `0x100001110` and `0x100001810`!)
- **`fmadd sD, sN, sM, sA`** (*Fused Multiply-Add*): `sD = sA + (sN * sM)`!
  - Look at how `Vector2Length(v)` (`sqrt(v.x*v.x + v.y*v.y)`) compiles in `Enemy::tick` (`0x100001808`–`0x100001810`):
    ```asm
    0000000100001808: fmul  s1, s1, s1          ; s1 = v.y * v.y
    000000010000180c: fmadd s0, s0, s0, s1      ; s0 = s1 + (v.x * v.x)
    0000000100001810: fsqrt s0, s0              ; s0 = sqrt(v.x^2 + v.y^2)
    ```
- **`fmsub sD, sN, sM, sA`** (*Fused Multiply-Subtract*): `sD = sA - (sN * sM)`.
  - Used in `Character::tick` (`0x1000014ec`) for `getScreenPos().y + offset.y - weapon.height * scale`.
- **`scvtf sD, wN`** (*Signed Convert to Float*): Converts a 32-bit signed integer `int` into a `float`.

### 10.3 NEON 2-Lane SIMD Vector Instructions (`.2s`)
Because a raylib `Vector2` is two 32-bit floats (`{ float x; float y; }`), Clang packs an entire `Vector2` into a 64-bit `d` register (`vN.2s`, meaning 2 lanes of 32-bit single-precision floats) and operates on `x` and `y` simultaneously:
- **`fmul.2s v2, v3, v2[0]`**: Multiplies both `.x` and `.y` in `v3` by the scalar float in lane 0 of `v2` (`Vector2Scale`)!
- **`fadd.2s v1, v2, v1`**: Adds both `.x` and `.y` of two `Vector2`s simultaneously (`Vector2Add`)!
- **`fsub.2s v0, v0, v1`**: Subtracts both `.x` and `.y` simultaneously (`Vector2Subtract`, e.g. in `Enemy::getScreenPos` at `0x1000018c0`)!
- **`fmls.2s v0, v2, v1[0]`**: Vector Fused Multiply-Subtract (`v0.xy = v0.xy - (v2.xy * v1[0])`, used in `Character::getScreenPos` at `0x1000013d4`).
- **`mov s1, v0[1]`**: Extracts lane 1 (`.y`) of vector `v0` into `s1` so that returning a `Vector2` places `.x` in `s0` and `.y` in `s1` per the calling convention!

---

## 11. The Stack, Function Prologues, Epilogues, and Stack Canaries

### 11.1 How the Stack Grows
The stack is a region of RAM used for local variables and saved registers. On ARM64, **the stack grows downward (toward lower memory addresses)**:
- **Allocating stack space** means **subtracting** from `sp` (`sub sp, sp, #0x80`).
- **Deallocating stack space** means **adding** to `sp` (`add sp, sp, #0x80`).

### 11.2 Reading a Function Prologue and Epilogue (`Enemy::tick` at `0x1000017a8`)
```asm
__ZN5Enemy4tickEf:
00000001000017a8: stp d13, d12, [sp, #-0x50]!  ; 1. sp -= 0x50 (80 bytes); save d13, d12 at [sp + 0x00]
00000001000017ac: stp d11, d10, [sp, #0x10]    ; 2. save d11, d10 at [sp + 0x10]
00000001000017b0: stp d9, d8, [sp, #0x20]      ; 3. save d9, d8 at [sp + 0x20]
00000001000017b4: stp x20, x19, [sp, #0x30]    ; 4. save x20, x19 at [sp + 0x30]
00000001000017b8: stp x29, x30, [sp, #0x40]    ; 5. save fp (x29) and lr (x30) at [sp + 0x40]
00000001000017bc: add x29, sp, #0x40           ; 6. set frame pointer x29 = sp + 0x40
```
And the matching epilogue at `0x10000189c`:
```asm
000000010000189c: ldp x29, x30, [sp, #0x40]    ; 1. restore fp and lr
00000001000018a0: ldp x20, x19, [sp, #0x30]    ; 2. restore x20, x19
00000001000018a4: ldp d9, d8, [sp, #0x20]      ; 3. restore d9, d8
00000001000018a8: ldp d11, d10, [sp, #0x10]    ; 4. restore d11, d10
00000001000018ac: ldp d13, d12, [sp], #0x50    ; 5. restore d13, d12; sp += 0x50
00000001000018b0: ret                          ; 6. jump to lr (x30)
```

### 11.3 Stack Canary (`___stack_chk_guard`) in `_main`
Functions with arrays or buffers on the stack (like `_main`) include stack-smashing protection:
1. Near the top of `_main` (`0x1000019a4`–`0x1000019b0`), the CPU loads a random 64-bit secret value from `___stack_chk_guard` (`0x100095aa0`) and stores it on the stack at `[x29, #-0x88]`.
2. Right before `_main` returns (`0x100001fa4`–`0x100001fb8`), it loads `[x29, #-0x88]` and compares it against `___stack_chk_guard`. If they don't match (`b.ne 0x100001fec`), it calls `___stack_chk_fail` to abort the process.

---

## 12. The macOS ARM64 Calling Convention (AAPCS64)

When Function A calls Function B (`bl FunctionB`), how do they agree on where arguments and return values go?

1. **Integer and Pointer Arguments:** Placed left-to-right in `x0`, `x1`, `x2`, `x3`, `x4`, `x5`, `x6`, `x7`.
   - **Rule:**Integer/pointer arguments and floating-point arguments use **independent counters**!
   - Example: `Enemy::takeDamage` or `Character::takeDamage(float damage)` is really `takeDamage(Character* this, float damage)`.
     - 1st pointer arg (`this`) -> **`x0`**
     - 1st float arg (`damage`) -> **`s0`** (NOT `s1`!)
2. **Small Struct Arguments Passed in Registers (HFA — Homogeneous Floating-Point Aggregate):**
   - A struct of 1 to 4 floats (like `Vector2` = 2 floats, or `Rectangle` = 4 floats) is passed directly in consecutive `s0`–`s7` registers!
   - Example: `CheckCollisionRecs(Rectangle rec1, Rectangle rec2)` takes two `Rectangle`s (8 floats total):
     - `rec1.{x, y, width, height}` -> **`s0, s1, s2, s3`**
     - `rec2.{x, y, width, height}` -> **`s4, s5, s6, s7`**
     - Return value (`bool`) -> **`w0`**
3. **Composite Structs Larger than 16 Bytes (`Texture2D` = 20 bytes, `Image` = 24 bytes):**
   - Passed **by pointer**: the caller copies the struct to temporary stack space and passes the pointer in `x0`, `x1`, etc.
   - Returned **via Indirect Result Register `x8`**: When calling `LoadImageFromMemory` (returns 24-byte `Image`) or `LoadTextureFromImage` (returns 20-byte `Texture2D`), the caller puts the destination stack address in **`x8`** before `bl`! The callee writes the returned struct directly to `[x8]`.

---

## 13. How C++ Compiles to ARM64 Assembly (`this`, Struct Offsets, Vtables, RTTI, SSO Strings)

### 13.1 Classes Are Just Structs in Memory + Hidden `this` Pointer in `x0`
At the assembly level, `class` and `private:` do not exist. An object is just a contiguous block of bytes in memory, and every member variable sits at a fixed byte offset from `x0` (`this`).

### 13.2 Virtual Functions and the Vtable Pointer (`vptr` at Offset `0x00`)
Because `BaseCharacter` has `virtual void tick(float)` and `virtual Vector2 getScreenPos() = 0`, the compiler places an 8-byte **Virtual Table Pointer (`vptr`)** at **offset `0x00`** of every `BaseCharacter`, `Character`, and `Enemy` object.

Look at how a virtual call (`this->getScreenPos()`) compiles in `BaseCharacter::getCollisionRec` (`0x100001054`–`0x10000105c`):
```asm
0000000100001054: ldr x8, [x0]         ; x8 = this->vptr (load vtable address from offset 0x00)
0000000100001058: ldr x8, [x8, #0x8]   ; x8 = vptr[1] (slot 0 is tick, slot 1 at +0x8 is getScreenPos)
000000010000105c: blr x8               ; call getScreenPos(this) through function pointer in x8!
```
And look at `_main` calling `enemy->tick(GetFrameTime())` at `0x100001ef0`–`0x100001efc`:
```asm
0000000100001eec: bl  _GetFrameTime    ; returns deltaTime in s0
0000000100001ef0: ldr x8, [sp, #0xf0]  ; x8 = goblin.vptr (goblin starts at sp + 0xf0)
0000000100001ef4: ldr x8, [x8]         ; x8 = vptr[0] (slot 0 at +0x0 is Enemy::tick = 0x1000017a8)
0000000100001ef8: add x0, sp, #0xf0    ; x0 = &goblin (the 'this' pointer)
0000000100001efc: blr x8               ; call Enemy::tick(&goblin, deltaTime)!
```

### 13.3 Vtables and RTTI in `game-stripped` (`0x100094000`–`0x100094098`)
Even when `strip` removes the symbol table, **the vtables and C++ RTTI (Run-Time Type Information) type-name strings cannot be stripped** because the CPU and C++ runtime read them at runtime!
In `game-stripped`:
- At `0x1000715b0`: ASCII string `"13BaseCharacter"`
- At `0x1000715c0`: ASCII string `"9Character"`
- At `0x1000715d8`: ASCII string `"5Enemy"`
And in `__DATA_CONST,__const` at `0x100094000`:
- **`BaseCharacter` vtable (`0x100094000`, `vptr` = `0x100094010`):**
  - `[0x100094010]` (slot 0, `+0x0`): `0x100001098` (`BaseCharacter::tick`)
  - `[0x100094018]` (slot 1, `+0x8`): `___cxa_pure_virtual` (because `getScreenPos() = 0` is pure virtual!)
- **`Character` vtable (`0x100094030`, `vptr` = `0x100094040`):**
  - `[0x100094040]` (slot 0, `+0x0`): `0x1000013e0` (`Character::tick`)
  - `[0x100094048]` (slot 1, `+0x8`): `0x1000013b8` (`Character::getScreenPos`)
- **`Enemy` vtable (`0x100094068`, `vptr` = `0x100094078`):**
  - `[0x100094078]` (slot 0, `+0x0`): `0x1000017a8` (`Enemy::tick`)
  - `[0x100094080]` (slot 1, `+0x8`): `0x1000018b4` (`Enemy::getScreenPos`)

### 13.4 Why C++ Emits Two Constructors (`C1` and `C2`)
In the Itanium C++ ABI (used by macOS Clang), every class has two constructor entry points:
- **`C2` (Base Object Constructor):** Initializes the object when it is used as a base subobject (or the main implementation).
- **`C1` (Complete Object Constructor):** Initializes the complete most-derived object. For non-virtual inheritance, `C1` either jumps directly to `C2` (look at `0x1000013b4`: `b 0x10000120c`) or duplicates `C2` (`Enemy` has `C2` at `0x100001660` and `C1` at `0x100001704`).

### 13.5 `libc++` `std::string` Small String Optimization (SSO) on ARM64
Why did `std::string knightsHealth = "Health: ";` at `main.cpp:69` not produce a `"Health: "` string in `__TEXT,__cstring`?
On macOS ARM64, `std::string` (`24` bytes total) uses **Small String Optimization**:
- If a string is **22 bytes or shorter**, `std::string` stores the characters **directly inside the 24-byte `std::string` struct on the stack** (bytes `0..22`), and stores the **string length** in byte `23` (`[sp + 0x17]`) with bit 7 = `0`!
- If a string is **23 bytes or longer** (Long Mode), bit 7 of byte `23` (`[sp + 0x17]`) is `1` (making byte `23` negative when read as a signed byte via `ldrsb`), and `[sp + 0x0]` holds a 64-bit heap pointer!
Look at `_main` at `0x100001d58`–`0x100001dc8`:
1. `strb w24, [sp, #0x17]` writes `0x08` (length 8, bit 7 = 0 -> Short Mode!) into byte 23 of `knightsHealth`.
2. `str x25, [sp]` writes the 8 bytes `"Health: "` (`0x203a68746c616548`) into bytes `0..7` of `knightsHealth`.
3. `strb wzr, [sp, #0x8]` writes the null terminator `'\0'` into byte 8.
4. After appending the float string, `0x100001d94` checks if `knightsHealth` is in Short Mode (`w8 >= 0`) or Long Mode (`w8 < 0`):
   ```asm
   0000000100001d94: ldrsb w8, [sp, #0x17]       ; load signed byte 23 (negative if Long Mode)
   0000000100001d98: ldr   x9, [sp]              ; load heap pointer [sp + 0] (used if Long Mode)
   0000000100001d9c: cmp   w8, #0x0              ; is it negative (Long Mode)?
   0000000100001da0: csel  x0, x9, x23, lt       ; if lt (Long Mode), c_str() is x9; else x23 (sp)!
   ```
   And at cleanup (`0x100001dbc`–`0x100001dc8`):
   ```asm
   0000000100001dbc: ldrsb w8, [sp, #0x17]       ; load byte 23 sign-extended
   0000000100001dc0: tbz   w8, #0x1f, 0x100001dcc; if bit 31 is 0 (Short Mode), skip delete!
   0000000100001dc4: ldr   x0, [sp]              ; otherwise load heap pointer
   0000000100001dc8: bl    __ZdlPv               ; call operator delete(void*)
   ```
Now you understand every single instruction of C++ `std::string` in `_main`!

---

## 14. macOS ARM64 System Calls (`svc #0`)

When a program asks the macOS XNU kernel to perform a privileged operation (write to a file descriptor, open a file, exit the process) without using C library wrappers:

1. Put the **BSD syscall number** (from `/Library/Developer/CommandLineTools/SDKs/MacOSX.sdk/usr/include/sys/syscall.h`) ORed with class mask **`0x2000000`** into register **`x16`**.
2. Put arguments 1 through 6 into **`x0`–`x5`**.
3. Execute **`svc #0`** (Supervisor Call).
4. The kernel returns the result in **`x0`** (and sets the Carry flag `C=1` if an `errno` error occurred).

### Complete Standalone macOS ARM64 Assembly Program (`hello.s`)
```asm
.section __TEXT,__text
.globl _main
.align 2

_main:
    // ssize_t write(int fd = 1, const void *buf = msg, size_t count = 14)
    mov  x0, #1                       // x0 = 1 (stdout)
    adrp x1, msg@PAGE                 // x1 = 4KB page of msg
    add  x1, x1, msg@PAGEOFF          // x1 = exact address of msg
    mov  x2, #14                      // x2 = 14 bytes
    mov  x16, #4                      // SYS_write = 4
    orr  x16, x16, #0x2000000         // BSD syscall class (0x2000004)
    svc  #0                           // trap to XNU kernel

    // void exit(int status = 0)
    mov  x0, #0                       // x0 = exit code 0
    mov  x16, #1                      // SYS_exit = 1
    orr  x16, x16, #0x2000000         // BSD syscall class (0x2000001)
    svc  #0                           // trap to XNU kernel

.section __TEXT,__cstring
msg:
    .ascii "Hello, world!\n"
```

---

## 15. Mach-O Binary Structure & Code Signing on Apple Silicon

A macOS executable (`bin/game-stripped`) is a **Mach-O 64-bit arm64** file divided into **Segments** and **Sections**:

| Segment | Section | Virtual Address in `game-stripped` | File Offset | Contents |
|---|---|---|---|---|
| `__TEXT` | `__text` | `0x100000fd0` – `0x10006ecbc` | `0x00fd0` – `0x6ecbc` | All executable ARM64 machine code (your game code is at `0x100000fd0`–`0x100001fec`, followed by statically linked raylib). |
| `__TEXT` | `__stubs` | `0x10006ecbc` – `0x10006f5c8` | `0x6ecbc` – `0x6f5c8` | Dynamic linker trampolines for external calls (`_usleep`, `__ZNSt3__19to_stringEf`, `__ZdlPv`). |
| `__TEXT` | `__const` | `0x100071580` – `0x1000765d8` | `0x71580` – `0x765d8` | Constant pools (floats like `10.0f`, `25.0f`, `4.0f`, and RTTI strings `"13BaseCharacter"`, `"9Character"`, `"5Enemy"`). |
| `__TEXT` | `__cstring` | `0x1000765d8` – `0x100093ac6` | `0x765d8` – `0x93ac6` | Null-terminated C strings (`".png"`, `"Stephen's Top Down"`, `"Game Over!"`). |
| `__DATA_CONST` | `__const` | `0x100094000` – `0x100097de8` | `0x94000` – `0x97de8` | C++ Virtual Method Tables (`vtables`) and TypeInfo structures. |
| `__DATA` | `__data` | `0x1000995f0` – `0x1000aaed8` | `0x995f0` – `0xaaed8` | Embedded PNG byte arrays (`weapon_sword_png`, `knight_idle_spritesheet_png`, `OpenWorldMap24x24_png`, etc.). |

### Converting Virtual Address to File Offset
Because the `__TEXT` segment starts at virtual address `0x100000000` and file offset `0x0`:
$$\text{File Offset} = \text{Virtual Address} - \text{0x100000000}$$
For example, instruction `0x10000164c` is at byte offset **`0x164c`** (`5708` decimal) in the file `bin/game-stripped`.

### Why Patched Binaries Must Be Re-Signed on Apple Silicon
The `__LINKEDIT` segment at the end of every arm64 Mach-O binary contains a cryptographic **Code Directory (`LC_CODE_SIGNATURE`)** holding SHA-256 hashes of every 4KB page of `__TEXT`. When you modify even a single byte of code in Ghidra, the SHA-256 hash of page `0x100001000` no longer matches the signature in `__LINKEDIT`, and the macOS kernel immediately kills the process with `SIGKILL (Code Signature Invalid)`.
Re-signing with:
```sh
codesign --remove-signature bin/game-patched
codesign -s - bin/game-patched
```
recomputes the SHA-256 page hashes and writes a fresh ad-hoc signature so macOS runs the modified binary cleanly.

---

## 16. Complete Instruction Dictionary for `game-stripped`

Every single instruction mnemonic that appears in the game's functions (`0x100000fd0` – `0x100001fec`), in alphabetical order:

| Instruction | Syntax Example | Exact Meaning |
|---|---|---|
| `add` | `add x0, sp, #0x190` | Integer addition: `x0 = sp + 0x190` |
| `adrp` | `adrp x19, 117` | Compute 4KB page base address relative to `pc` |
| `b` | `b 0x100001644` | Unconditional jump (or tail-call) to target address |
| `b.eq` / `b.ne` | `b.ne 0x100001640` | Branch if Equal (`Z==1`) / Not Equal (`Z==0`) |
| `b.gt` / `b.le` / `b.lt` | `b.lt 0x1000010ec` | Branch on signed/float `>`, `<=`, `<` |
| `b.hi` | `b.hi 0x10000165c` | Branch if unsigned higher / float `>` (`C==1 && Z==0`) |
| `b.mi` / `b.pl` | `b.mi 0x100001e20` | Branch if negative (`N==1`) / positive-or-zero (`N==0`) |
| `bl` | `bl 0x100001098` | Branch with Link: save return address in `x30` (`lr`) and call function |
| `blr` | `blr x8` | Branch with Link to Register: call function pointer in `x8` (used for C++ virtual calls) |
| `cbz` / `cbnz` | `cbz w0, 0x10000189c` | Branch to label if register is `0` (`cbz`) or `!= 0` (`cbnz`) |
| `cmp` | `cmp w8, #0x1` | Compare integers (`w8 - 1`) and set `NZCV` flags |
| `csel` | `csel x0, x9, x23, lt` | Conditional select integer register (`lt ? x9 : x23`) |
| `fadd` / `fadd.2s` | `fadd s0, s0, s1` | Floating-point addition (scalar `s` or 2-lane vector `.2s`) |
| `fcmp` | `fcmp s0, #0.0` | Compare floats and set `NZCV` flags |
| `fcsel` | `fcsel s0, s1, s0, mi` | Conditional select float register (`mi ? s1 : s0`) |
| `fdiv` | `fdiv s2, s3, s2` | Floating-point division: `s2 = s3 / s2` |
| `fmadd` | `fmadd s0, s0, s0, s1` | Fused multiply-add: `s0 = s1 + (s0 * s0)` |
| `fmls.2s` | `fmls.2s v0, v2, v1[0]` | Vector fused multiply-subtract: `v0.xy -= v2.xy * v1.x` |
| `fmov` | `fmov s0, #1.00000000` | Load float constant or copy integer bits (`fmov s0, w8`) into float register |
| `fmsub` | `fmsub s1, s3, s0, s1` | Fused multiply-subtract: `s1 = s1 - (s3 * s0)` |
| `fmul` / `fmul.2s` | `fmul s0, s8, s0` | Floating-point multiplication (scalar or 2-lane vector) |
| `fneg` | `fneg s0, s0` | Negate float: `s0 = -s0` |
| `fsqrt` | `fsqrt s0, s0` | Floating-point square root: `s0 = sqrtf(s0)` |
| `fsub` / `fsub.2s` | `fsub s0, s1, s0` | Floating-point subtraction: `s0 = s1 - s0` |
| `ldp` | `ldp x29, x30, [sp, #0x40]` | Load Pair of registers from consecutive memory addresses |
| `ldr` | `ldr s1, [x0, #0xb0]` | Load 32/64/128-bit register from `[base + scaled_offset]` |
| `ldrb` | `ldrb w8, [x0, #0x80]` | Load 1 byte (zero-extended) from memory |
| `ldrsb` / `ldursb` | `ldrsb w8, [sp, #0x17]` | Load 1 signed byte (sign-extended to 32 bits) from memory |
| `ldur` | `ldur x8, [x0, #0x44]` | Load register from `[base + unscaled_signed_offset]` |
| `mov` | `mov x19, x0` | Copy register or load 16-bit immediate constant |
| `mov.16b` | `mov.16b v8, v0` | Copy 128-bit SIMD vector register `v0` to `v8` |
| `movi` / `movi.2d` | `movi.2d v0, #0` | Fill SIMD vector register with immediate bit pattern (usually `0`) |
| `movk` | `movk x25, #0x6c61, lsl #16` | Insert 16-bit immediate into register without clearing other bits |
| `nop` | `nop` | No Operation (`1f 20 03 d5`) |
| `ret` | `ret` | Return from function by jumping to `x30` (`lr`) (`c0 03 5f d6`) |
| `scvtf` / `scvtf.2s` | `scvtf s0, w9` | Convert signed 32-bit integer(s) to 32-bit float(s) |
| `sdiv` | `sdiv w9, w9, w10` | Signed 32-bit integer division |
| `stp` | `stp x29, x30, [sp, #0x40]` | Store Pair of registers to consecutive memory addresses |
| `str` | `str s0, [x0, #0xb0]` | Store 32/64/128-bit register to `[base + scaled_offset]` |
| `strb` | `strb wzr, [x0, #0x80]` | Store lowest 1 byte of register to memory |
| `stur` | `stur q0, [x0, #0x8]` | Store register to `[base + unscaled_signed_offset]` |
| `sub` | `sub sp, sp, #0x80` | Integer subtraction |
| `tbz` / `tbnz` | `tbz w8, #0x0, 0x100001f78` | Test bit `#N` of register and branch if `0` (`tbz`) or `1` (`tbnz`) |
