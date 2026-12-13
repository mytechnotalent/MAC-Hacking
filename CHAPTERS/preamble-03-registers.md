# Preamble 3 — Registers

> **Learning objectives**
> - Know every general-purpose register (`x0`–`x30`, `w0`–`w30`).
> - Understand `sp`, `xzr`/`wzr`, and `pc`.
> - Know the floating-point/SIMD register bank (`v0`–`v31`).
> - Understand caller-saved vs. callee-saved registers.

Registers are the CPU’s working storage. ARM64 is a **load/store
architecture**: arithmetic happens on registers, and memory is accessed only
with explicit load and store instructions.

---

## 1. The 31 general-purpose registers

ARM64 has 31 general-purpose integer registers, numbered `0` to `30`. Each is
**64 bits (8 bytes)** wide. Every register can be viewed two ways:

- **`x0`–`x30`**: the full 64 bits.
- **`w0`–`w30`**: the lower 32 bits only.

```
|<---------------------------- x0 (64 bits) ---------------------------->|
+-----------------------------------+------------------------------------+
|         Upper 32 bits [63:32]     |        w0: Lower 32 bits [31:0]    |
+-----------------------------------+------------------------------------+
```

**Hardware rule:** writing to a `wN` register automatically zeroes the upper
32 bits of `xN`. Reading `wN` ignores the upper 32 bits.

Use `xN` for:

- pointers (`Character*`, `char*`, `void*`)
- 64-bit integers (`long`, `size_t`)
- addresses

Use `wN` for:

- 32-bit integers (`int`, `unsigned`)
- characters
- booleans
- flags

---

## 2. What each register is for

| Register (64-bit) | 32-bit view | Conventional name | Typical role |
|---|---|---|---|
| `x0`–`x7` | `w0`–`w7` | Argument / return | Function arguments 1–8, return value in `x0`/`x1`. In C++ methods, `x0` is `this`. |
| `x8` | `w8` | Indirect result | Address where a function writes a large returned struct. Also a scratch register. |
| `x9`–`x15` | `w9`–`w15` | Temporaries | Scratch values. May be destroyed by any function call. |
| `x16`, `x17` | `w16`, `w17` | `IP0`, `IP1` | Linker scratch. `x16` also holds the syscall number for `svc #0`. |
| `x18` | `w18` | Platform register | Reserved by macOS. Do not use in your own code. |
| `x19`–`x28` | `w19`–`w28` | Callee-saved | Must be preserved across calls. Compilers store `this` in `x19` across calls. |
| `x29` | `w29` | Frame pointer (`fp`) | Points to the current stack frame record. |
| `x30` | `w30` | Link register (`lr`) | Holds the return address after a `bl` call. `ret` jumps to it. |

`sp` (stack pointer), `xzr`/`wzr` (zero register), and `pc` (program counter)
are special and are described below.

---

## 3. Special registers

### `sp` — Stack Pointer
Points to the top of the current stack frame. It must be **16-byte aligned**
whenever memory is accessed through it or a function is called.

```asm
sub sp, sp, #0x30   ; allocate 48 bytes of stack
add sp, sp, #0x30   ; deallocate
```

### `xzr` / `wzr` — Zero Register
Always reads as `0`. Writes are discarded.

```asm
mov  w0, wzr        ; w0 = 0
strb wzr, [x0, #0x80] ; store byte 0 to memory at x0 + 0x80
cmp  x0, x1         ; this is really subs xzr, x0, x1: result discarded, flags set
```

Storing `wzr` is the standard way to write a zero byte or zero word to memory.

### `pc` — Program Counter
Holds the address of the currently executing instruction. You cannot move a
value directly into `pc`; only branch instructions modify it:

```asm
b    label
bl   label
br   x8
blr  x8
ret
cbz  w0, label
tbz  w8, #0, label
```

---

## 4. The floating-point / SIMD registers

There is a second bank of 32 registers, `v0`–`v31`. Each is **128 bits (16
bytes)** wide. Like `w0` is the lower half of `x0`, the names `b`, `h`, `s`,
`d`, and `q` are different views of the same physical register:

```
|<-------------------------------------- v0 / q0 (128 bits) --------------------------------------------->|
+-----------------------------------------------------+--------------------------------------------------+
|                Upper 64 bits [127:64]               |          d0 (64 bits: double / Vector2)          |
+-----------------------------------------------------+--------------------------+-----------------------+
                                                      |     Bits [63:32]         | s0 (32 bits: float)   |
                                                      +--------------------------+-----------+-----------+
                                                                                             | h0 (16b)  |
                                                                                             +-----+-----+
                                                                                                   |b0(8b)|
                                                                                                   +-----+
```

| View | Width | Typical use |
|---|---|---|
| `bN` | 8 bits | byte lanes |
| `hN` | 16 bits | half-precision float |
| `sN` | 32 bits | `float` |
| `dN` | 64 bits | `double`, or a packed `Vector2` (two floats) |
| `qN` | 128 bits | 16-byte block copy, or four packed floats |
| `vN.2s` | 2 × 32-bit lanes | simultaneous `.x` and `.y` float math |
| `vN.16b` | 16 × 8-bit lanes | raw 128-bit copy |

Examples:

```asm
fadd  s0, s1, s2        ; float add
ldr   d0, [x19, #0x78]  ; load 8 bytes (a Vector2) into d0
ldr   q0, [x0, #0x30]   ; load 16 bytes
fsub.2s v0, v0, v1      ; subtract two Vector2s lane-wise
mov.16b v8, v0          ; copy 128 bits
```

---

## 5. Caller-saved vs. callee-saved

This is one of the most important ideas in assembly.

### Caller-saved (volatile)
- `x0`–`x18`, `v0`–`v7`, `v16`–`v31`
- A function may freely overwrite these.
- If **you** are the caller and you need a value across a `bl`, you must save it
  yourself (usually on the stack).

### Callee-saved (non-volatile)
- `x19`–`x28`, `x29` (fp), `x30` (lr), `v8`–`v15` (lower 64 bits)
- A function that uses these must save the old values in its prologue and
  restore them before returning.
- If **you** are the callee, you must preserve them.

This is why you see prologues like:

```asm
stp x29, x30, [sp, #-0x20]!
stp x19, x20, [sp, #0x10]
```

and matching epilogues:

```asm
ldp x19, x20, [sp, #0x10]
ldp x29, x30, [sp], #0x20
ret
```

---

## 6. A concrete example

Consider this C++ method:

```cpp
class Character {
public:
    void takeDamage(float damage);
private:
    float health;
    bool alive;
};
```

At the machine level, `takeDamage` is really:

```
takeDamage(Character* this, float damage)
```

- `this` is the first pointer argument → **`x0`**
- `damage` is the first float argument → **`s0`**

The function loads `this->health`, subtracts `damage`, stores the result, and
checks whether the result is `<= 0`. The assembly is:

```asm
ldr   s1, [x0, #0xb0]   ; s1 = this->health
fsub  s0, s1, s0        ; s0 = health - damage
str   s0, [x0, #0xb0]   ; this->health = s0
fcmp  s0, #0.0
b.hi  1f
strb  wzr, [x0, #0x80]  ; this->alive = false
1:
ret
```

Here `0xb0` and `0x80` are byte offsets inside the object. You will learn how
those offsets are discovered in **Preamble 9**.

---

## 7. Key takeaways

- `x0`–`x30` are 64-bit; `w0`–`w30` are their lower 32 bits.
- Function arguments go in `x0`–`x7` and `s0`–`s7`; return values in `x0`/`s0`.
- `x0` is `this` in C++ methods.
- `sp` must stay 16-byte aligned.
- `wzr`/`xzr` always read as zero.
- `pc` changes only through branches.
- `v0`–`v31` are the float/SIMD registers.
- Caller-saved registers can be clobbered by calls; callee-saved registers must
  be preserved.

---

## Exercises

1. If a function receives an `int` and a `float` as arguments, which registers
   hold them?
2. Why does `strb wzr, [x0, #0x80]` write a zero byte?
3. Which registers must a function preserve if it uses them?
4. What is the difference between `x19` and `x9` from the callee’s point of
   view?

---

**Next:** [Preamble 4 — Flags and Instruction Encoding](preamble-04-flags-and-instruction-encoding.md)
