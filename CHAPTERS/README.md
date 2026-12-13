# The ARM64 Reverse Engineering Book

A hands-on course in reverse engineering compiled C/C++ programs on Apple
Silicon macOS, using real tools: **VS Code**, **clang++**, **lldb**, **Ghidra**,
and a hex editor.

The book starts with a set of **Preamble** chapters that build a strong AArch64
foundation. If you already know ARM64 assembly, you can skip to Chapter 1.
Otherwise, read the Preambles in order first.

Every chapter builds a program, inspects it, finds interesting bytes both at
runtime and on disk, and patches it. No step is skipped.

---

## Preamble — ARM64 Foundations

| # | Title | What you learn |
|---|-------|----------------|
| 0 | [Setup — Build Your Reverse Engineering Lab](preamble-00-setup.md) | Install and verify VS Code, C/C++, CodeLLDB, `clang++`, `lldb`, Java, Ghidra, and utilities |
| 1 | [How a CPU Runs Your Code](preamble-01-how-cpus-run-code.md) | Fetch–decode–execute, `pc`, fixed 4-byte instructions, stack vs. heap |
| 2 | [Bytes, Hexadecimal, and Little-Endian Memory](preamble-02-bytes-and-little-endian.md) | Hex, byte order, signed vs. unsigned, file offset vs. virtual address |
| 3 | [Registers](preamble-03-registers.md) | `x0`–`x30`, `w0`–`w30`, `sp`, `xzr`, `pc`, `v0`–`v31`, caller/callee saved |
| 4 | [Flags and Instruction Encoding](preamble-04-flags-and-instruction-encoding.md) | `NZCV`, condition codes, `cbz`/`tbz`, decoding `nop`/`ret`/`strb` |
| 5 | [Constants and Memory Addressing](preamble-05-constants-and-memory-addressing.md) | `movz`/`movk`, load/store widths, `ldur`/`stur`, pre/post-index, `adrp` |
| 6 | [Integer Logic and Branches](preamble-06-integer-logic-and-branches.md) | Arithmetic, shifts, `if`/loops/`switch`, `csel`/`fcsel` |
| 7 | [Floating Point and NEON](preamble-07-floating-point-and-neon.md) | IEEE-754, float instructions, `fmadd`, `Vector2` SIMD, float comparisons |
| 8 | [The Stack and Calling Convention](preamble-08-stack-and-calling-convention.md) | Prologues/epilogues, AAPCS64, `x8` return pointer, stack canaries |
| 9 | [C++ to Assembly](preamble-09-cpp-to-assembly.md) | `this`, member offsets, vtables, RTTI, `C1`/`C2`, `std::string` SSO |
| 10 | [System Calls and Mach-O](preamble-10-syscalls-and-mach-o.md) | `svc #0`, syscall table, Mach-O segments, code signing |
| 11 | [Instruction Dictionary](preamble-11-instruction-dictionary.md) | Every instruction used in the book, plus lldb/otool cheat sheets |

---

## Chapters

The chapter sequence follows the **W3Schools C++ tutorial** in order. See
[`cpp-syllabus.md`](cpp-syllabus.md) for the full mapping from W3Schools
lessons to chapters and reverse-engineering topics.

| Chapter | W3Schools lesson | Status |
|---------|------------------|--------|
| 1 | [C++ Get Started](chapter-01-hello-world.md) | ✅ Written |
| 2 | [C++ Syntax: Syntax](chapter-02-cpp-syntax-syntax.md) | ✅ Written |
| 3 | [C++ Syntax: Statements](chapter-03-cpp-syntax-statements.md) | ✅ Written |
| 4 | [C++ Output: Print Text](chapter-04-cpp-output-print-text.md) | ✅ Written |
| 5 | [C++ Output: Print Numbers](chapter-05-cpp-output-print-numbers.md) | ✅ Written |
| 6 | [C++ Output: New Lines](chapter-06-cpp-output-new-lines.md) | ✅ Written |
| 7 | [C++ Comments](chapter-07-cpp-comments.md) | ✅ Written |
| 8 | [C++ Variables: Declare Variables](chapter-08-cpp-variables-declare.md) | ✅ Written |
| 9 | [C++ Variables: Multiple Variables](chapter-09-cpp-variables-multiple.md) | ✅ Written |
| 10 | [C++ Variables: Identifiers](chapter-10-cpp-variables-identifiers.md) | ✅ Written |
| 11 | [C++ Variables: Constants](chapter-11-cpp-variables-constants.md) | ✅ Written |
| 12 | [C++ Variables: Real-Life Examples](chapter-12-cpp-variables-real-life.md) | ✅ Written |
| 13 | [C++ User Input](chapter-13-cpp-user-input.md) | ✅ Written |
| 14 | [C++ Data Types: Basic Data Types](chapter-14-cpp-data-types-basic.md) | ✅ Written |
| 15 | [C++ Data Types: Numbers](chapter-15-cpp-data-types-numbers.md) | ✅ Written |
| 16 | [C++ Data Types: Decimal Precision](chapter-16-cpp-data-types-decimal-precision.md) | ✅ Written |
| 17 | [C++ Data Types: Booleans](chapter-17-cpp-data-types-booleans.md) | ✅ Written |
| 18 | [C++ Data Types: Characters](chapter-18-cpp-data-types-characters.md) | ✅ Written |
| 19 | [C++ Data Types: Strings](chapter-19-cpp-data-types-strings.md) | ✅ Written |
| 20 | [C++ Data Types: The auto Keyword](chapter-20-cpp-data-types-auto.md) | ✅ Written |
| 21 | [C++ Data Types: Real-Life Example](chapter-21-cpp-data-types-real-life.md) | ✅ Written |
| 22 | [C++ Operators: Operators](chapter-22-cpp-operators-operators.md) | ✅ Written |
| 23 | [C++ Operators: Arithmetic](chapter-23-cpp-operators-arithmetic.md) | ✅ Written |
| 24 | [C++ Operators: Assignment](chapter-24-cpp-operators-assignment.md) | ✅ Written |
| 25 | [C++ Operators: Comparison](chapter-25-cpp-operators-comparison.md) | ✅ Written |
| 26 | [C++ Operators: Logical](chapter-26-cpp-operators-logical.md) | ✅ Written |
| 27 | [C++ Operators: Precedence](chapter-27-cpp-operators-precedence.md) | ✅ Written |
| 28 | [C++ Type Conversion](chapter-28-cpp-type-conversion.md) | ✅ Written |
| 29 | [C++ Strings: Strings Intro](chapter-29-cpp-strings-intro.md) | ✅ Written |
| 30 | [C++ Strings: Concatenation](chapter-30-cpp-strings-concatenation.md) | ✅ Written |
| 31 | [C++ Strings: Numbers and Strings](chapter-31-cpp-strings-numbers-and-strings.md) | ✅ Written |
| 32 | [C++ Strings: String Length](chapter-32-cpp-strings-string-length.md) | ✅ Written |
| 33 | [C++ Strings: Access Strings](chapter-33-cpp-strings-access.md) | ✅ Written |
| 34 | [C++ Strings: Special Characters](chapter-34-cpp-strings-special-characters.md) | ✅ Written |
| 35 | [C++ Strings: User Input Strings](chapter-35-cpp-strings-user-input.md) | ✅ Written |
| 36 | [C++ Strings: Omitting Namespace](chapter-36-cpp-strings-omitting-namespace.md) | ✅ Written |
| 37 | [C++ Strings: C-Style Strings](chapter-37-cpp-strings-c-style-strings.md) | ✅ Written |
| 38 | [C++ Strings: Convert Strings](chapter-38-cpp-strings-convert-strings.md) | ✅ Written |
| 39 | [C++ Math](chapter-39-cpp-math.md) | ✅ Written |
| 40 | [C++ Booleans: Boolean Values](chapter-40-cpp-booleans-values.md) | ✅ Written |
| 41 | [C++ Booleans: Boolean Expressions](chapter-41-cpp-booleans-expressions.md) | ✅ Written |
| 42 | [C++ Booleans: Real-Life Example](chapter-42-cpp-booleans-real-life.md) | ✅ Written |
| 43 | [C++ If...Else: if](chapter-43-cpp-if-else-if.md) | ✅ Written |
| 44 | [C++ If...Else: else](chapter-44-cpp-if-else-else.md) | ✅ Written |
| 45 | [C++ If...Else: else if](chapter-45-cpp-if-else-else-if.md) | ✅ Written |
| 46 | [C++ If...Else: Short hand if..else](chapter-46-cpp-if-else-short-hand.md) | ✅ Written |
| 47 | [C++ If...Else: Nested if](chapter-47-cpp-if-else-nested.md) | ✅ Written |
| 48 | [C++ If...Else: Logical Operators](chapter-48-cpp-if-else-logical.md) | ✅ Written |
| 49 | [C++ If...Else: Real-Life Examples](chapter-49-cpp-if-else-real-life.md) | ✅ Written |
| 50 | [C++ Switch](chapter-50-cpp-switch.md) | ✅ Written |
| 51 | [C++ While Loop: While Loop](chapter-51-cpp-while-loop-while.md) | ✅ Written |
| 52 | [C++ While Loop: Do/While Loop](chapter-52-cpp-while-loop-do-while.md) | ✅ Written |
| 53 | [C++ While Loop: Real-Life Examples](chapter-53-cpp-while-loop-real-life.md) | ✅ Written |
| 54 | [C++ For Loop: For Loop](chapter-54-cpp-for-loop-for.md) | ✅ Written |
| 55 | [C++ For Loop: Nested Loops](chapter-55-cpp-for-loop-nested.md) | ✅ Written |
| 56 | [C++ For Loop: The foreach Loop](chapter-56-cpp-for-loop-foreach.md) | ✅ Written |
| 57 | [C++ For Loop: Real-Life Examples](chapter-57-cpp-for-loop-real-life.md) | ✅ Written |
| 58 | [C++ Break/Continue](chapter-58-cpp-break-continue.md) | ✅ Written |
| 59 | [C++ Arrays: Arrays](chapter-59-cpp-arrays-arrays.md) | ✅ Written |
| 60 | [C++ Arrays: Arrays and Loops](chapter-60-cpp-arrays-loops.md) | ✅ Written |
| 61 | [C++ Arrays: Omit Array Size](chapter-61-cpp-arrays-omit-size.md) | ✅ Written |
| 62 | [C++ Arrays: Get Array Size](chapter-62-cpp-arrays-size.md) | ✅ Written |
| 63 | [C++ Arrays: Real-Life Example](chapter-63-cpp-arrays-real-life.md) | ✅ Written |
| 64 | [C++ Arrays: Multidimensional Arrays](chapter-64-cpp-arrays-multidimensional.md) | ✅ Written |
| 65 | [C++ Structures](chapter-65-cpp-structures.md) | ✅ Written |
| 66 | [C++ Enums](chapter-66-cpp-enums.md) | ✅ Written |
| 67 | [C++ References: Create References](chapter-67-cpp-references-create.md) | ✅ Written |
| 68 | [C++ References: Memory Address](chapter-68-cpp-references-memory-address.md) | ✅ Written |
| 69 | [C++ Pointers: Create Pointers](chapter-69-cpp-pointers-create.md) | ✅ Written |
| 70 | [C++ Pointers: Dereferencing](chapter-70-cpp-pointers-dereferencing.md) | ✅ Written |
| 71 | [C++ Pointers: Modify Pointers](chapter-71-cpp-pointers-modify.md) | ✅ Written |
| 72 | [C++ Memory Management: Memory Management](chapter-72-cpp-memory-management.md) | ✅ Written |
| 73 | [C++ Memory Management: new and delete](chapter-73-cpp-memory-new-delete.md) | ✅ Written |
| 74 | [C++ Memory Management: Smart Pointers](chapter-74-cpp-memory-smart-pointers.md) | ✅ Written |
| 75 | [C++ Functions](chapter-75-cpp-functions.md) | ✅ Written |
| 76 | [C++ Function Parameters: Parameters/Arguments](chapter-76-cpp-function-parameters-arguments.md) | ✅ Written |
| 77 | [C++ Function Parameters: Default Parameter](chapter-77-cpp-function-default-parameter.md) | ✅ Written |
| 78 | [C++ Function Parameters: Multiple Parameters](chapter-78-cpp-function-multiple-parameters.md) | ✅ Written |
| 79 | [C++ Function Parameters: Return Values](chapter-79-cpp-function-return-values.md) | ✅ Written |
| 80 | [C++ Function Parameters: Pass By Reference](chapter-80-cpp-function-pass-by-reference.md) | ✅ Written |
| 81 | [C++ Function Parameters: Pass Arrays](chapter-81-cpp-function-pass-arrays.md) | ✅ Written |
| 82 | [C++ Function Parameters: Pass Structures](chapter-82-cpp-function-pass-structures.md) | ✅ Written |
| 83 | [C++ Function Parameters: Real-Life Example](chapter-83-cpp-function-real-life.md) | ✅ Written |
| 84 | [C++ Function Overloading](chapter-84-cpp-function-overloading.md) | ✅ Written |
| 85 | [C++ Scope](chapter-85-cpp-scope.md) | ✅ Written |
| 86 | [C++ Recursion](chapter-86-cpp-recursion.md) | ✅ Written |
| 87 | [C++ Lambda](chapter-87-cpp-lambda.md) | ✅ Written |
| 88 | [C++ OOP](chapter-88-cpp-oop.md) | ✅ Written |
| 89 | [C++ Classes/Objects](chapter-89-cpp-classes-objects.md) | ✅ Written |
| 90 | [C++ Class Methods](chapter-90-cpp-class-methods.md) | ✅ Written |
| 91 | [C++ Constructors: Constructors](chapter-91-cpp-constructors.md) | ✅ Written |
| 92 | [C++ Constructors: Constructor Overloading](chapter-92-cpp-constructor-overloading.md) | ✅ Written |
| 93 | [C++ Destructors](chapter-93-cpp-destructors.md) | ✅ Written |
| 94 | [C++ The this Pointer](chapter-94-cpp-this-pointer.md) | ✅ Written |
| 95 | [C++ Access Specifiers](chapter-95-cpp-access-specifiers.md) | ✅ Written |
| 96 | [C++ Encapsulation](chapter-96-cpp-encapsulation.md) | ✅ Written |
| 97 | [C++ Friend Functions](chapter-97-cpp-friend-functions.md) | ✅ Written |
| 98 | [C++ Inheritance: Inheritance](chapter-98-cpp-inheritance.md) | ✅ Written |
| 99 | [C++ Inheritance: Multilevel Inheritance](chapter-99-cpp-multilevel-inheritance.md) | ✅ Written |
| 100 | [C++ Inheritance: Multiple Inheritance](chapter-100-cpp-multiple-inheritance.md) | ✅ Written |
| 101 | [C++ Inheritance: Access Specifiers](chapter-101-cpp-inheritance-access.md) | ✅ Written |
| 102 | [C++ Polymorphism: Polymorphism](chapter-102-cpp-polymorphism.md) | ✅ Written |
| 103 | [C++ Polymorphism: Virtual Functions](chapter-103-cpp-virtual-functions.md) | ✅ Written |
| 104 | [C++ Polymorphism: Abstract Classes](chapter-104-cpp-abstract-classes.md) | ✅ Written |
| 105 | [C++ Operator Overload](chapter-105-cpp-operator-overload.md) | ✅ Written |

## Final Chapter

| Chapter | Title | Status |
|---------|-------|--------|
| Final | [Reverse Engineering the Top-Down Game](chapter-106-final-game.md) | ✅ Written |

The final chapter applies everything in the book to the real top-down game:
building it, finding `takeDamage`, patching health and the alive flag, clean
invincibility, bonus hacks, and code signing. It credits the original course
and source at the top.

The full 105-lesson list is in [`cpp-syllabus.md`](cpp-syllabus.md).

---

## Companion material

- [`MAC-ARM-ASSEMBLER.md`](../MAC-ARM-ASSEMBLER.md) — the original, complete
  ARM64 assembly reference. The Preamble chapters break this material into
  lessons, but the original remains available as a single document.
- [`RE.md`](../RE.md) — the full reverse engineering walkthrough of the sample
  game (`game-stripped`).
- [`final-game/`](final-game/) — the complete source, assets, Makefile, and
  build/strip instructions for the final chapter’s game.
- `examples/` — source code and scripts for each chapter.

---

## Conventions

- Commands are shown in `sh` blocks.
- Addresses are hexadecimal virtual addresses unless labeled “file offset”.
- All examples target **macOS arm64**; Linux notes are included where useful.
- Every patch is verified by actually running the patched program.
