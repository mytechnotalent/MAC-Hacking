# Preamble 10 — System Calls and Mach-O

> **Learning objectives**
> - Understand what a system call is.
> - Use the macOS ARM64 `svc #0` convention.
> - Know the syscall number table.
> - Read the Mach-O segment/section layout.
> - Convert virtual addresses to file offsets.
> - Understand why patched binaries must be re-signed.

This chapter covers the boundary between your program and the operating system,
then the file format that contains the program.

---

## 1. What is a system call?

A **system call** is how a user program asks the kernel to do something
privileged:

- write to a file or terminal
- open/read a file
- allocate memory
- exit the process
- create a thread

In C, you usually call wrappers (`write`, `open`, `exit`). Under the hood, those
wrappers execute a special instruction that traps into the kernel.

On ARM64, that instruction is:

```asm
svc #0
```

(`svc` = Supervisor Call.)

---

## 2. macOS ARM64 syscall convention

macOS uses a convention different from Linux:

1. Put the syscall number in **`x16`**.
2. For BSD syscalls, OR the number with **`0x2000000`** (the BSD class).
3. Put arguments 1–6 in **`x0`–`x5`**.
4. Execute `svc #0`.
5. The result comes back in **`x0`** (negative errno on failure).

### Common syscall numbers

| Call | Number | `x16` value |
|------|--------|-------------|
| `exit` | 1 | `0x2000001` |
| `fork` | 2 | `0x2000002` |
| `read` | 3 | `0x2000003` |
| `write` | 4 | `0x2000004` |
| `open` | 5 | `0x2000005` |
| `close` | 6 | `0x2000006` |

Check the exact numbers on your system:

```sh
grep -E "SYS_(write|exit|read)" /usr/include/sys/syscall.h
```

---

## 3. A complete `write` + `exit` program

```asm
.section __TEXT,__text
.globl _main
.align 2

_main:
    // write(1, msg, 14)
    mov  x0, #1                       // fd = stdout
    adrp x1, msg@PAGE
    add  x1, x1, msg@PAGEOFF          // buf
    mov  x2, #14                      // count
    mov  x16, #4                      // SYS_write
    orr  x16, x16, #0x2000000         // BSD class
    svc  #0

    // exit(0)
    mov  x0, #0                       // status
    mov  x16, #1                      // SYS_exit
    orr  x16, x16, #0x2000000
    svc  #0

.section __TEXT,__cstring
msg:
    .ascii "Hello, world!\n"
```

Build and run:

```sh
clang -o hello hello.s
./hello
```

You should see `Hello, world!`.

Why no `ret`? Because `exit` never returns. If you returned from `_main`, the C
runtime startup code would call `exit` for you.

---

## 4. Mach-O: the macOS executable format

A Mach-O file is organized into **segments**, and each segment contains
**sections**.

| Segment | Section | Contents |
|---|---|---|
| `__TEXT` | `__text` | executable code |
| `__TEXT` | `__cstring` | C string literals |
| `__TEXT` | `__const` | read-only constants |
| `__TEXT` | `__stubs` | dynamic linker trampolines |
| `__DATA_CONST` | `__const` | C++ vtables and type info |
| `__DATA` | `__data` | initialized writable data |
| `__DATA` | `__bss` | zero-initialized data |
| `__LINKEDIT` | — | symbol tables and code signature |

Inspect with:

```sh
otool -l hello
```

Look for `segname __TEXT`, `sectname __cstring`, `addr`, `size`, and `offset`.

---

## 5. Virtual address vs. file offset

For the `__TEXT` segment, which starts at file offset `0` and virtual address
`0x100000000`:

```
virtual address = file offset + 0x100000000
file offset     = virtual address - 0x100000000
```

Example: the string at file offset `0x10a4` has virtual address
`0x1000010a4`.

`strings -t x` prints file offsets. Ghidra and lldb print virtual addresses.
Always check which one a tool is giving you.

---

## 6. Code signing on Apple Silicon

Apple Silicon requires every executable to be signed. The signature lives in
`__LINKEDIT` and contains SHA-256 hashes of executable pages.

Modify one byte of `__TEXT,__text` and the hashes no longer match. The kernel
then kills the process with `SIGKILL`; the shell reports exit status `137`.

Fix it by replacing the signature with an ad-hoc signature:

```sh
codesign --remove-signature mybinary
codesign -s - mybinary
```

For downloaded files, also clear the quarantine attribute:

```sh
xattr -d com.apple.quarantine mybinary 2>/dev/null
```

This is required for every patch you make in this book.

---

## 7. Why this matters for reverse engineering

- `svc #0` sites are syscalls; you can identify what a program does by the
  syscall number in `x16`.
- The Mach-O section table tells you where code, strings, constants, vtables,
  and the signature live.
- File offset ↔ virtual address conversion is essential for hex editing.
- Code signing is not optional on Apple Silicon; every patch needs re-signing.

---

## 8. Key takeaways

- `svc #0` traps to the macOS kernel.
- Syscall number goes in `x16`, ORed with `0x2000000` for BSD calls.
- Arguments go in `x0`–`x5`; result in `x0`.
- Mach-O segments organize code, strings, constants, data, and signatures.
- `VA = file offset + 0x100000000` for `__TEXT`.
- Patched binaries must be ad-hoc signed.

---

## Exercises

1. What is the `x16` value for `write` on macOS arm64?
2. Why does `strings -t x` show `0x10a4` while lldb shows `0x1000010a4`?
3. In which segment/section does a C++ vtable live?
4. What happens if you run a patched binary without re-signing it?

---

**Next:** [Preamble 11 — Instruction Dictionary](preamble-11-instruction-dictionary.md)
