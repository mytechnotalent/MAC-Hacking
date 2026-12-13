# Preamble 6 — Integer Logic and Branches

> **Learning objectives**
> - Use integer arithmetic and division.
> - Use shifts and bitwise operations.
> - Read `if`, `else`, `while`, `for`, and `switch` in assembly.
> - Use conditional select (`csel`, `fcsel`) for branchless code.

This chapter is about control flow: how C++ decisions and loops become branches.

---

## 1. Arithmetic

```asm
add   w11, w9, #0x1      ; w11 = w9 + 1
add   x0, sp, #0x190     ; x0 = sp + 0x190
sub   x8, x29, #0xe0     ; x8 = x29 - 0xe0
mul   w0, w1, w2         ; w0 = w1 * w2
madd  w0, w1, w2, w3     ; w0 = (w1 * w2) + w3
msub  w0, w1, w2, w3     ; w0 = w3 - (w1 * w2)
sdiv  w9, w9, w10        ; signed division
udiv  w9, w9, w10        ; unsigned division
```

`madd`/`msub` are fused multiply-add/subtract: one instruction, one rounding
step. They appear constantly in float math too.

---

## 2. Shifts and bitwise logic

```asm
lsl  x0, x1, #3      ; x0 = x1 << 3  (multiply by 8)
lsr  x0, x1, #3      ; logical right shift (unsigned divide by 8)
asr  x0, x1, #3      ; arithmetic right shift (preserve sign)
ror  x0, x1, #3      ; rotate right

and  x0, x1, x2      ; x0 = x1 & x2
orr  x0, x1, x2      ; x0 = x1 | x2
eor  x0, x1, x2      ; x0 = x1 ^ x2
bic  x0, x1, x2      ; x0 = x1 & ~x2
mvn  x0, x1          ; x0 = ~x1
```

Bitwise operations are used for flags, masks, and packed data.

---

## 3. Compare and branch

```asm
cmp  w8, #0x1        ; flags = w8 - 1
b.eq equal           ; if w8 == 1
b.ne not_equal       ; if w8 != 1
b.lt less            ; signed w8 < 1
b.gt greater         ; signed w8 > 1
b.hi above           ; unsigned w8 > 1
```

`cmp` does not change any register; it only sets flags.

---

## 4. Zero and bit tests

```asm
cbz  w0, zero        ; branch if w0 == 0
cbnz w0, nonzero     ; branch if w0 != 0
tbz  w8, #0, bit0clr ; branch if bit 0 of w8 is 0
tbnz w8, #0, bit0set ; branch if bit 0 of w8 is 1
```

These do not touch `NZCV`, which makes them convenient and fast.

Common pattern after a boolean function:

```asm
bl   IsMouseButtonPressed
cbz  w0, skip        ; if not pressed, skip
```

Common pattern after loading a `bool` field:

```asm
ldrb w8, [x0, #0x80] ; alive
tbz  w8, #0, dead    ; if false, go to death handling
```

---

## 5. `if` / `else`

C++:

```cpp
if (x == 0) {
    a();
} else {
    b();
}
```

Assembly:

```asm
cmp  w0, #0
b.ne else
bl   a
b    end
else:
bl   b
end:
```

The compiler often inverts the condition and branches over one block.

---

## 6. `while` loop

C++:

```cpp
while (x != 0) {
    body();
}
```

Assembly:

```asm
loop:
cbz  w0, end
bl   body
b    loop
end:
```

---

## 7. `for` loop

C++:

```cpp
for (int i = 0; i < n; i++) {
    body(i);
}
```

Assembly:

```asm
mov  w19, #0          ; i = 0
loop:
cmp  w19, w20         ; i < n?
b.ge end
; body uses w19 as i
add  w19, w19, #1     ; i++
b    loop
end:
```

---

## 8. `switch` statement

A dense `switch` becomes a **jump table**:

```asm
adrp x8, table@PAGE
add  x8, x8, table@PAGEOFF
ldr  x8, [x8, x0, lsl #3]  ; table[value]
br   x8                    ; jump to the selected case
```

In Ghidra, this appears as an indirect branch. The table usually lives in
read-only data near the function.

If the cases are sparse, the compiler may instead emit a chain of `cmp`/`b.eq`
instructions.

---

## 9. Branchless selection: `csel` and `fcsel`

Simple ternaries are often compiled without branches:

```cpp
rightLeft = velocity.x < 0.f ? -1.f : 1.f;
```

```asm
fcmp  s0, #0.0          ; compare velocity.x with 0
fmov  s0, #1.0
fmov  s1, #-1.0
fcsel s0, s1, s0, mi    ; if velocity.x < 0, s0 = -1, else +1
str   s0, [x19, #0x54]
```

`csel` is the integer version:

```asm
cmp  w8, w9
csel w0, w1, w2, eq     ; w0 = (w8 == w9) ? w1 : w2
```

`cset` materializes a boolean:

```asm
cmp  w0, #0
cset w0, eq             ; w0 = (w0 == 0) ? 1 : 0
```

---

## 10. Reading a real function

`Character::takeDamage`:

```asm
ldr   s1, [x0, #0xb0]   ; health
fsub  s0, s1, s0        ; health - damage
str   s0, [x0, #0xb0]   ; store new health
fcmp  s0, #0.0          ; compare with 0
b.hi  done              ; if > 0, skip
strb  wzr, [x0, #0x80]  ; alive = false
done:
ret
```

This is the assembly form of:

```cpp
health -= damage;
if (health <= 0.0f) {
    alive = false;
}
```

Once you can map branches to source structure, decompiled output becomes much
easier to trust.

---

## 11. Key takeaways

- `cmp` sets flags; `cbz`/`tbz` test registers directly.
- `if`/`else`, loops, and `switch` all become branches or jump tables.
- `csel`/`fcsel` implement ternaries without branching.
- `madd`/`msub` fuse multiply with add/subtract.

---

## Exercises

1. Write the assembly for `if (w0 == 5) { w1 = 1; } else { w1 = 2; }`.
2. How does a compiler typically implement a `while (x != 0)` loop?
3. What does `csel w0, w1, w2, eq` do after `cmp w8, w9`?
4. Why might the compiler use `b.hi` after `fcmp` instead of `b.gt`?

---

**Next:** [Preamble 7 — Floating Point and NEON](preamble-07-floating-point-and-neon.md)
