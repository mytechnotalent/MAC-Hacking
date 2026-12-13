# Preamble 1 — How a CPU Runs Your Code

> **Learning objectives**
> - Understand the fetch–decode–execute cycle.
> - Know what the program counter (`pc`) is.
> - Understand why ARM64 instructions are fixed at 4 bytes.
> - See where registers, the stack, and memory fit together.

Before we reverse a single binary, we need a mental model of what the CPU is
actually doing. Everything else in this book builds on this chapter.

---

## 1. The CPU is a very fast, very literal machine

A CPU does only a few things, but it does them billions of times per second:

1. **Fetch** the next instruction from memory.
2. **Decode** the 32 bits of that instruction.
3. **Execute** the operation.
4. **Advance** to the next instruction, or jump somewhere else.

This is called the **fetch–decode–execute cycle**.

The CPU keeps the address of the next instruction in a special register called
the **program counter** (`pc`).

```
             +-------------------+
             |   Program Counter |  pc = 0x100000500
             +---------+---------+
                       |
                       v
             +-------------------+
             |  Instruction      |  4 bytes: 20 28 20 1e
             |  (in memory)      |  = fadd s0, s1, s0
             +---------+---------+
                       |
                       v
             +-------------------+
             |  Decode + Execute |
             +---------+---------+
                       |
                       v
             pc = pc + 4   (unless this was a branch)
```

If the instruction is not a branch, `pc` simply moves forward by 4 bytes. If
it is a branch (`b`, `bl`, `cbz`, `ret`, …), `pc` is set to the target address
instead.

---

## 2. Instructions are data too

To the CPU, code and data are both just bytes in memory. The difference is
that the CPU *interprets* the bytes at `pc` as an instruction.

Consider the 4 bytes `1f 20 03 d5`. In memory, from lowest address to highest,
they are:

```
address     byte
0x1000      1f
0x1001      20
0x1002      03
0x1003      d5
```

Read as a little-endian 32-bit integer, that is `0xd503201f`, which ARM64
decodes as:

```asm
nop
```

Change one byte and it becomes a different instruction. This is exactly why
binary patching works: you are changing the bytes the CPU will decode.

---

## 3. Why every ARM64 instruction is 4 bytes

On x86-64, instructions can be 1 to 15 bytes long, and the CPU has to work out
where each one ends. ARM64 (AArch64) is different:

- **Every instruction is exactly 32 bits (4 bytes).**
- **Every instruction must start at an address divisible by 4.**

That makes decoding simpler and faster, and it makes patching easier: you can
always replace one instruction with another 4-byte instruction without shifting
the rest of the program.

This is why a patch like “replace `str s0, [x0, #0xb0]` with `nop`” is a clean
4-byte change: both instructions are 32 bits.

---

## 4. Registers vs. memory

The CPU cannot do arithmetic directly on values in RAM. It uses **registers**,
which are tiny storage slots inside the CPU.

A load/store architecture like ARM64 works like this:

```asm
ldr   s1, [x0, #0xb0]   ; 1. load a value from memory into register s1
fsub  s0, s1, s0        ; 2. do arithmetic on registers
str   s0, [x0, #0xb0]   ; 3. store the result back to memory
```

- `ldr` = **load** from memory into a register.
- `str` = **store** from a register into memory.
- `fsub` = floating-point subtract, operating only on registers.

Registers are covered in detail in **Preamble 3**.

---

## 5. The stack and the heap

Two regions of memory matter constantly in reverse engineering:

### The stack
- Used for local variables, function arguments that do not fit in registers,
  and saved registers.
- Grows **downward** (toward lower addresses) on ARM64.
- Each function typically reserves a **stack frame** by subtracting from the
  stack pointer (`sp`).

```
high addresses
   ...
   | caller's frame |
   | return address |
   | saved registers|
   | local variables|  <- sp points here
   | callee's frame |
   ...
low addresses
```

### The heap
- Used for dynamically allocated memory (`new`, `malloc`).
- Grows **upward** (toward higher addresses) in most implementations.
- Not tied to function calls; lives until explicitly freed.

When you see `[sp, #0x10]` in disassembly, that is a stack access. When you see
a pointer loaded from a register and then dereferenced, that may be heap or
global memory.

---

## 6. What “running a program” looks like

When the operating system starts your program:

1. It maps the executable into memory.
2. It sets up a stack.
3. It sets `pc` to the program’s entry point.
4. The CPU starts fetching instructions.

For a C/C++ program, the entry point eventually calls `main`. The `main`
function receives its arguments in registers (`argc` in `w0`, `argv` in `x1`)
and returns an `int` in `w0`.

---

## 7. Key takeaways

- The CPU repeatedly fetches 4-byte instructions at `pc`.
- `pc` advances by 4 unless a branch changes it.
- Instructions and data are both bytes; interpretation is everything.
- Registers are the CPU’s working storage; memory is accessed with loads and
  stores.
- The stack grows downward and holds local state and return addresses.

---

## Exercises

1. In your own words, explain why patching one instruction does not shift the
   addresses of the instructions after it on ARM64.
2. Look at the bytes `c0 03 5f d6`. What 32-bit value do they form when read
   little-endian? (You will meet this instruction again in Preamble 4.)
3. Draw the stack after a function subtracts `0x30` from `sp`. Which direction
   did `sp` move?

---

**Next:** [Preamble 2 — Bytes, Hexadecimal, and Little-Endian Memory](preamble-02-bytes-and-little-endian.md)
