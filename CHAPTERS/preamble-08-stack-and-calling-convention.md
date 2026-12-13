# Preamble 8 — The Stack and Calling Convention

> **Learning objectives**
> - Understand how the stack grows and how frames are built.
> - Read function prologues and epilogues.
> - Know the AAPCS64 argument and return rules.
> - Understand the indirect result register `x8`.
> - Recognize stack canaries.

Function calls are where assembly gets interesting: arguments move into
registers, the return address is saved, and the stack frame is built and
destroyed. This chapter teaches you to read all of it.

---

## 1. The stack grows downward

The stack is a region of memory used for:

- local variables
- saved registers
- spilled arguments
- return addresses

On ARM64 it grows **toward lower addresses**. Allocating space means
subtracting from `sp`:

```asm
sub sp, sp, #0x30
```

Freeing space means adding:

```asm
add sp, sp, #0x30
```

`sp` must remain **16-byte aligned**.

---

## 2. A typical prologue

```asm
my_func:
    stp  x29, x30, [sp, #-0x20]!   ; sp -= 0x20; save fp and lr
    mov  x29, sp                    ; set frame pointer
    stp  x19, x20, [sp, #0x10]     ; save callee-saved registers
```

What happens:

1. `sp` is decremented by `0x20`.
2. `x29` (frame pointer) and `x30` (link register) are stored.
3. `x29` is set to the new `sp`.
4. Callee-saved registers used by the function are saved.

`x30` holds the return address, so it must be saved before calling any other
function (otherwise the nested call overwrites it).

---

## 3. A typical epilogue

```asm
    ldp  x19, x20, [sp, #0x10]
    ldp  x29, x30, [sp], #0x20
    ret
```

What happens:

1. Callee-saved registers are restored.
2. `x29` and `x30` are restored, and `sp` is incremented by `0x20`.
3. `ret` jumps to the address in `x30`.

The epilogue must exactly undo the prologue.

---

## 4. A real prologue/epilogue

`Enemy::tick` from the sample game:

```asm
stp d13, d12, [sp, #-0x50]!
stp d11, d10, [sp, #0x10]
stp d9, d8, [sp, #0x20]
stp x20, x19, [sp, #0x30]
stp x29, x30, [sp, #0x40]
add x29, sp, #0x40
```

and:

```asm
ldp x29, x30, [sp, #0x40]
ldp x20, x19, [sp, #0x30]
ldp d9, d8, [sp, #0x20]
ldp d11, d10, [sp, #0x10]
ldp d13, d12, [sp], #0x50
ret
```

The function saves five pairs and allocates `0x50` bytes. The epilogue reverses
the order.

---

## 5. AAPCS64 argument rules

AAPCS64 is the ARM 64-bit calling convention used by macOS. The rules:

### Integer and pointer arguments
- Argument 1 → `x0`
- Argument 2 → `x1`
- …
- Argument 8 → `x7`

### Floating-point arguments
- Argument 1 → `s0` (or `d0`)
- Argument 2 → `s1`
- …

Integer and float argument numbering are **independent**. A function with
`(int a, float b, int c)` receives:

- `a` → `w0`
- `b` → `s0`
- `c` → `w1`

### Return values
- Integer/pointer → `x0`
- Float → `s0`
- Small struct of floats → consecutive `s0`, `s1`, …

### C++ methods
The hidden `this` pointer is **argument 1**, so it is always in `x0`.

```cpp
void Character::takeDamage(float damage)
```

becomes:

```
takeDamage(Character* this, float damage)
```

so:

- `this` → `x0`
- `damage` → `s0`

---

## 6. Structs in registers and in memory

### Small homogeneous float structs (HFA)
A `Vector2` is two floats, so it is passed in `s0`, `s1`.
A `Rectangle` is four floats, so it is passed in `s0`–`s3`.

Example:

```cpp
CheckCollisionRecs(Rectangle a, Rectangle b);
```

- `a.x, a.y, a.width, a.height` → `s0, s1, s2, s3`
- `b.x, b.y, b.width, b.height` → `s4, s5, s6, s7`
- return (`bool`) → `w0`

### Large structs (bigger than 16 bytes)
A `Texture2D` is 20 bytes. It is passed **by pointer** and returned through a
hidden pointer.

When a function returns a large struct, the caller puts the destination
address into **`x8`** before the call. The callee writes the result to `[x8]`.

Example:

```asm
add  x8, sp, #0x38          ; x8 = destination for returned Image (24 bytes)
mov  x0, x20                ; fileType = ".png"
mov  x1, ...                ; data
mov  w2, #0xd3              ; size
bl   LoadImageFromMemory    ; writes Image to [x8]
```

If you see `x8` set right before a `bl`, it is usually the return-struct
pointer.

---

## 7. Stack canaries

Functions with arrays or buffers may include stack-smashing protection:

```asm
adrp x8, ___stack_chk_guard@PAGE
ldr  x8, [x8]
stur x8, [x29, #-0x88]      ; store canary on stack
...
ldur x8, [x29, #-0x88]      ; reload canary
cmp  x8, x9
b.ne __stack_chk_fail
```

If the canary changed, the program aborts. This is a defense against buffer
overflows. When patching, avoid corrupting the canary slot.

---

## 8. Why this matters for patching

- To replace a function with a no-op, you can often put `ret` at its first
  instruction **only if it has not altered `sp` yet**.
- To skip a call, replace `bl` with `nop`.
- To change a return value, patch the code that sets `x0`/`s0`.
- To find a function’s arguments, look at the AAPCS64 registers at entry.

---

## 9. Key takeaways

- The stack grows downward; `sp -= N` allocates, `sp += N` frees.
- Prologue saves `fp`, `lr`, and callee-saved registers.
- Epilogue restores them and `ret`s to `x30`.
- Arguments go in `x0`–`x7` and `s0`–`s7`; `x0` is `this`.
- Small float structs are passed in consecutive `s` registers.
- Large structs use `x8` as a hidden return pointer.
- Stack canaries protect against overflow.

---

## Exercises

1. What does `stp x29, x30, [sp, #-0x20]!` do, step by step?
2. Which register holds `this` in a C++ method?
3. A function takes `(float a, int b, float c, int d)`. Which registers hold
   each argument?
4. Why must a function save `x30` before calling another function?
5. What is `x8` used for when returning a `Texture2D`?

---

**Next:** [Preamble 9 — C++ to Assembly](preamble-09-cpp-to-assembly.md)
