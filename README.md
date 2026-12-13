![image](MAC-Hacking.png)

<br>

## FREE Reverse Engineering Self-Study Course [HERE](https://github.com/mytechnotalent/Reverse-Engineering)

<br>

# MAC Hacking
A FREE comprehensive step-by-step macOS ARM64 reverse engineering course covering C++ fundamentals, ARM64 assembly, LLDB, Ghidra, and game hacking.

<br>

# FREE Book [Read Online](CHAPTERS/README.md)

<br>

# Required Skills
Students must have a working understanding of the following items:

- **C++ Basics:** variables, types, functions, classes, and pointers.
  - Training Link [HERE](https://www.w3schools.com/cpp/)
- **Command Line Interface (CLI):** navigating directories and running `clang++`, `lldb`, `codesign`, and `make`.
  - Training Link [HERE](https://www.freecodecamp.org/news/command-line-commands-cli-tutorial)
- **Computer Architecture Basics (Registers & Stack):** a working mental model of how a CPU uses registers, memory, and the stack.
  - Training Link [HERE](https://www.geeksforgeeks.org/computer-science-fundamentals/what-is-register-memory)
  - Training Link [HERE](https://www.geeksforgeeks.org/computer-organization-architecture/memory-stack-organization-in-computer-architecture)
- **Apple Silicon macOS Basics:** installing Homebrew packages and running signed binaries.

<br>

# Hardware
No breadboard or external hardware is required.

### Required
- **Apple Silicon Mac** (M1, M2, M3, or M4)
- **macOS 13 or newer**
- **Xcode Command Line Tools** (`clang++`, `lldb`, `otool`, `codesign`)
- **Homebrew** and **raylib** (`brew install raylib`)
- **Ghidra** and **JDK 21**
- **VS Code** with the C/C++, CodeLLDB, and Hex Editor extensions

<br>

# Development Environment Setup
Everything installs natively on Apple Silicon. No VM is required.

### macOS Apple Silicon
```bash
xcode-select --install
brew install raylib openjdk@21
```

1. Install [VS Code](https://code.visualstudio.com/) and the **C/C++**, **CodeLLDB**, and **Hex Editor** extensions.
2. Install [Ghidra](https://github.com/NationalSecurityAgency/ghidra/releases) and JDK 21.
3. Verify the tools:

```bash
clang++ --version
lldb --version
java -version
brew --prefix raylib
```

Full setup instructions: [Preamble 0 — Setup](CHAPTERS/preamble-00-setup.md).

<br>

# Datasheets & References

This repository includes the core references needed for macOS ARM64 reverse engineering:

### [ARM64 Assembly Reference](MAC-ARM-ASSEMBLER.md)
A complete AArch64 reference covering registers, calling convention, memory addressing, floating point, NEON, system calls, Mach-O, pointer authentication, and C++ object layout.

### [ARM64 Instruction Dictionary](CHAPTERS/preamble-11-instruction-dictionary.md)
Every instruction used in the book, with exact meanings and common byte encodings.

### [Top-Down Game Reverse-Engineering Walkthrough](RE.md)
The full `game-stripped` walkthrough: function discovery, memory map, LLDB patching, Ghidra patching, and bonus hacks.

### [Apple Mach-O Documentation](https://developer.apple.com/documentation/xcode/mach-o-executables)
Apple’s reference for the Mach-O executable format.

### [Arm Architecture Reference Manual](https://developer.arm.com/documentation/ddi0487/latest/)
The authoritative AArch64 architecture reference.

### [Ghidra](https://ghidra-sre.org/)
The NSA’s software reverse engineering suite used throughout the book.

<br>

# Syllabus

## Preambles — ARM64 Foundations

### Setup — Build Your Reverse Engineering Lab
This preamble builds the ARM64 and macOS foundation used throughout the course.

-> Click [HERE](CHAPTERS/preamble-00-setup.md) to read the preamble.

### Preamble 1 — How a CPU Runs Your Code
This preamble builds the ARM64 and macOS foundation used throughout the course.

-> Click [HERE](CHAPTERS/preamble-01-how-cpus-run-code.md) to read the preamble.

### Preamble 2 — Bytes, Hexadecimal, and Little-Endian Memory
This preamble builds the ARM64 and macOS foundation used throughout the course.

-> Click [HERE](CHAPTERS/preamble-02-bytes-and-little-endian.md) to read the preamble.

### Preamble 3 — Registers
This preamble builds the ARM64 and macOS foundation used throughout the course.

-> Click [HERE](CHAPTERS/preamble-03-registers.md) to read the preamble.

### Preamble 4 — Flags and Instruction Encoding
This preamble builds the ARM64 and macOS foundation used throughout the course.

-> Click [HERE](CHAPTERS/preamble-04-flags-and-instruction-encoding.md) to read the preamble.

### Preamble 5 — Constants and Memory Addressing
This preamble builds the ARM64 and macOS foundation used throughout the course.

-> Click [HERE](CHAPTERS/preamble-05-constants-and-memory-addressing.md) to read the preamble.

### Preamble 6 — Integer Logic and Branches
This preamble builds the ARM64 and macOS foundation used throughout the course.

-> Click [HERE](CHAPTERS/preamble-06-integer-logic-and-branches.md) to read the preamble.

### Preamble 7 — Floating Point and NEON
This preamble builds the ARM64 and macOS foundation used throughout the course.

-> Click [HERE](CHAPTERS/preamble-07-floating-point-and-neon.md) to read the preamble.

### Preamble 8 — The Stack and Calling Convention
This preamble builds the ARM64 and macOS foundation used throughout the course.

-> Click [HERE](CHAPTERS/preamble-08-stack-and-calling-convention.md) to read the preamble.

### Preamble 9 — C++ to Assembly
This preamble builds the ARM64 and macOS foundation used throughout the course.

-> Click [HERE](CHAPTERS/preamble-09-cpp-to-assembly.md) to read the preamble.

### Preamble 10 — System Calls and Mach-O
This preamble builds the ARM64 and macOS foundation used throughout the course.

-> Click [HERE](CHAPTERS/preamble-10-syscalls-and-mach-o.md) to read the preamble.

### Preamble 11 — ARM64 Instruction Dictionary
This preamble builds the ARM64 and macOS foundation used throughout the course.

-> Click [HERE](CHAPTERS/preamble-11-instruction-dictionary.md) to read the preamble.

## C++ Fundamentals and Reverse Engineering

## Part 1 — Getting Started

### Chapter 1: Hello World: Your First Dynamic and Static Patch
This chapter teaches hello world: your first dynamic and static patch and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-01-hello-world.md) to read the chapter.

## Part 2 — Syntax and Output

### Chapter 2: C++ Syntax: Syntax
This chapter teaches c++ syntax: syntax and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-02-cpp-syntax-syntax.md) to read the chapter.

### Chapter 3: C++ Syntax: Statements
This chapter teaches c++ syntax: statements and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-03-cpp-syntax-statements.md) to read the chapter.

### Chapter 4: C++ Output: Print Text
This chapter teaches c++ output: print text and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-04-cpp-output-print-text.md) to read the chapter.

### Chapter 5: C++ Output: Print Numbers
This chapter teaches c++ output: print numbers and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-05-cpp-output-print-numbers.md) to read the chapter.

### Chapter 6: C++ Output: New Lines
This chapter teaches c++ output: new lines and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-06-cpp-output-new-lines.md) to read the chapter.

## Part 3 — Comments and Variables

### Chapter 7: C++ Comments (and Why They Leave No Trace)
This chapter teaches c++ comments (and why they leave no trace) and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-07-cpp-comments.md) to read the chapter.

### Chapter 8: C++ Variables: Declare Variables
This chapter teaches c++ variables: declare variables and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-08-cpp-variables-declare.md) to read the chapter.

### Chapter 9: C++ Variables: Multiple Variables
This chapter teaches c++ variables: multiple variables and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-09-cpp-variables-multiple.md) to read the chapter.

### Chapter 10: C++ Variables: Identifiers
This chapter teaches c++ variables: identifiers and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-10-cpp-variables-identifiers.md) to read the chapter.

### Chapter 11: C++ Variables: Constants
This chapter teaches c++ variables: constants and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-11-cpp-variables-constants.md) to read the chapter.

### Chapter 12: C++ Variables: Real-Life Examples
This chapter teaches c++ variables: real-life examples and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-12-cpp-variables-real-life.md) to read the chapter.

## Part 4 — User Input and Data Types

### Chapter 13: C++ User Input
This chapter teaches c++ user input and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-13-cpp-user-input.md) to read the chapter.

### Chapter 14: C++ Data Types: Basic Data Types
This chapter teaches c++ data types: basic data types and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-14-cpp-data-types-basic.md) to read the chapter.

### Chapter 15: C++ Data Types: Numbers
This chapter teaches c++ data types: numbers and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-15-cpp-data-types-numbers.md) to read the chapter.

### Chapter 16: C++ Data Types: Decimal Precision
This chapter teaches c++ data types: decimal precision and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-16-cpp-data-types-decimal-precision.md) to read the chapter.

### Chapter 17: C++ Data Types: Booleans
This chapter teaches c++ data types: booleans and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-17-cpp-data-types-booleans.md) to read the chapter.

### Chapter 18: C++ Data Types: Characters
This chapter teaches c++ data types: characters and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-18-cpp-data-types-characters.md) to read the chapter.

### Chapter 19: C++ Data Types: Strings
This chapter teaches c++ data types: strings and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-19-cpp-data-types-strings.md) to read the chapter.

### Chapter 20: C++ Data Types: The auto Keyword
This chapter teaches c++ data types: the auto keyword and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-20-cpp-data-types-auto.md) to read the chapter.

### Chapter 21: C++ Data Types: Real-Life Example
This chapter teaches c++ data types: real-life example and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-21-cpp-data-types-real-life.md) to read the chapter.

## Part 5 — Operators and Type Conversion

### Chapter 22: C++ Operators: Operators
This chapter teaches c++ operators: operators and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-22-cpp-operators-operators.md) to read the chapter.

### Chapter 23: C++ Operators: Arithmetic
This chapter teaches c++ operators: arithmetic and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-23-cpp-operators-arithmetic.md) to read the chapter.

### Chapter 24: C++ Operators: Assignment
This chapter teaches c++ operators: assignment and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-24-cpp-operators-assignment.md) to read the chapter.

### Chapter 25: C++ Operators: Comparison
This chapter teaches c++ operators: comparison and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-25-cpp-operators-comparison.md) to read the chapter.

### Chapter 26: C++ Operators: Logical
This chapter teaches c++ operators: logical and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-26-cpp-operators-logical.md) to read the chapter.

### Chapter 27: C++ Operators: Precedence
This chapter teaches c++ operators: precedence and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-27-cpp-operators-precedence.md) to read the chapter.

### Chapter 28: C++ Type Conversion
This chapter teaches c++ type conversion and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-28-cpp-type-conversion.md) to read the chapter.

## Part 6 — Strings and Math

### Chapter 29: C++ Strings: Strings Intro
This chapter teaches c++ strings: strings intro and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-29-cpp-strings-intro.md) to read the chapter.

### Chapter 30: C++ Strings: Concatenation
This chapter teaches c++ strings: concatenation and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-30-cpp-strings-concatenation.md) to read the chapter.

### Chapter 31: C++ Strings: Numbers and Strings
This chapter teaches c++ strings: numbers and strings and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-31-cpp-strings-numbers-and-strings.md) to read the chapter.

### Chapter 32: C++ Strings: String Length
This chapter teaches c++ strings: string length and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-32-cpp-strings-string-length.md) to read the chapter.

### Chapter 33: C++ Strings: Access Strings
This chapter teaches c++ strings: access strings and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-33-cpp-strings-access.md) to read the chapter.

### Chapter 34: C++ Strings: Special Characters
This chapter teaches c++ strings: special characters and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-34-cpp-strings-special-characters.md) to read the chapter.

### Chapter 35: C++ Strings: User Input Strings
This chapter teaches c++ strings: user input strings and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-35-cpp-strings-user-input.md) to read the chapter.

### Chapter 36: C++ Strings: Omitting Namespace
This chapter teaches c++ strings: omitting namespace and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-36-cpp-strings-omitting-namespace.md) to read the chapter.

### Chapter 37: C++ Strings: C-Style Strings
This chapter teaches c++ strings: c-style strings and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-37-cpp-strings-c-style-strings.md) to read the chapter.

### Chapter 38: C++ Strings: Convert Strings
This chapter teaches c++ strings: convert strings and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-38-cpp-strings-convert-strings.md) to read the chapter.

### Chapter 39: C++ Math
This chapter teaches c++ math and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-39-cpp-math.md) to read the chapter.

## Part 7 — Booleans and Control Flow

### Chapter 40: C++ Booleans: Boolean Values
This chapter teaches c++ booleans: boolean values and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-40-cpp-booleans-values.md) to read the chapter.

### Chapter 41: C++ Booleans: Boolean Expressions
This chapter teaches c++ booleans: boolean expressions and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-41-cpp-booleans-expressions.md) to read the chapter.

### Chapter 42: C++ Booleans: Real-Life Example
This chapter teaches c++ booleans: real-life example and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-42-cpp-booleans-real-life.md) to read the chapter.

### Chapter 43: C++ If...Else: if
This chapter teaches c++ if...else: if and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-43-cpp-if-else-if.md) to read the chapter.

### Chapter 44: C++ If...Else: else
This chapter teaches c++ if...else: else and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-44-cpp-if-else-else.md) to read the chapter.

### Chapter 45: C++ If...Else: else if
This chapter teaches c++ if...else: else if and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-45-cpp-if-else-else-if.md) to read the chapter.

### Chapter 46: C++ If...Else: Short hand if..else
This chapter teaches c++ if...else: short hand if..else and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-46-cpp-if-else-short-hand.md) to read the chapter.

### Chapter 47: C++ If...Else: Nested if
This chapter teaches c++ if...else: nested if and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-47-cpp-if-else-nested.md) to read the chapter.

### Chapter 48: C++ If...Else: Logical Operators
This chapter teaches c++ if...else: logical operators and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-48-cpp-if-else-logical.md) to read the chapter.

### Chapter 49: C++ If...Else: Real-Life Examples
This chapter teaches c++ if...else: real-life examples and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-49-cpp-if-else-real-life.md) to read the chapter.

### Chapter 50: C++ Switch
This chapter teaches c++ switch and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-50-cpp-switch.md) to read the chapter.

## Part 8 — Loops

### Chapter 51: C++ While Loop: While Loop
This chapter teaches c++ while loop: while loop and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-51-cpp-while-loop-while.md) to read the chapter.

### Chapter 52: C++ While Loop: Do/While Loop
This chapter teaches c++ while loop: do/while loop and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-52-cpp-while-loop-do-while.md) to read the chapter.

### Chapter 53: C++ While Loop: Real-Life Examples
This chapter teaches c++ while loop: real-life examples and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-53-cpp-while-loop-real-life.md) to read the chapter.

### Chapter 54: C++ For Loop: For Loop
This chapter teaches c++ for loop: for loop and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-54-cpp-for-loop-for.md) to read the chapter.

### Chapter 55: C++ For Loop: Nested Loops
This chapter teaches c++ for loop: nested loops and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-55-cpp-for-loop-nested.md) to read the chapter.

### Chapter 56: C++ For Loop: The foreach Loop
This chapter teaches c++ for loop: the foreach loop and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-56-cpp-for-loop-foreach.md) to read the chapter.

### Chapter 57: C++ For Loop: Real-Life Examples
This chapter teaches c++ for loop: real-life examples and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-57-cpp-for-loop-real-life.md) to read the chapter.

### Chapter 58: C++ Break/Continue
This chapter teaches c++ break/continue and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-58-cpp-break-continue.md) to read the chapter.

## Part 9 — Arrays, Structures, and Enums

### Chapter 59: C++ Arrays: Arrays
This chapter teaches c++ arrays: arrays and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-59-cpp-arrays-arrays.md) to read the chapter.

### Chapter 60: C++ Arrays: Arrays and Loops
This chapter teaches c++ arrays: arrays and loops and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-60-cpp-arrays-loops.md) to read the chapter.

### Chapter 61: C++ Arrays: Omit Array Size
This chapter teaches c++ arrays: omit array size and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-61-cpp-arrays-omit-size.md) to read the chapter.

### Chapter 62: C++ Arrays: Get Array Size
This chapter teaches c++ arrays: get array size and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-62-cpp-arrays-size.md) to read the chapter.

### Chapter 63: C++ Arrays: Real-Life Example
This chapter teaches c++ arrays: real-life example and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-63-cpp-arrays-real-life.md) to read the chapter.

### Chapter 64: C++ Arrays: Multidimensional Arrays
This chapter teaches c++ arrays: multidimensional arrays and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-64-cpp-arrays-multidimensional.md) to read the chapter.

### Chapter 65: C++ Structures
This chapter teaches c++ structures and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-65-cpp-structures.md) to read the chapter.

### Chapter 66: C++ Enums
This chapter teaches c++ enums and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-66-cpp-enums.md) to read the chapter.

## Part 10 — References, Pointers, and Memory

### Chapter 67: C++ References: Create References
This chapter teaches c++ references: create references and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-67-cpp-references-create.md) to read the chapter.

### Chapter 68: C++ References: Memory Address
This chapter teaches c++ references: memory address and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-68-cpp-references-memory-address.md) to read the chapter.

### Chapter 69: C++ Pointers: Create Pointers
This chapter teaches c++ pointers: create pointers and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-69-cpp-pointers-create.md) to read the chapter.

### Chapter 70: C++ Pointers: Dereferencing
This chapter teaches c++ pointers: dereferencing and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-70-cpp-pointers-dereferencing.md) to read the chapter.

### Chapter 71: C++ Pointers: Modify Pointers
This chapter teaches c++ pointers: modify pointers and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-71-cpp-pointers-modify.md) to read the chapter.

### Chapter 72: C++ Memory Management: Memory Management
This chapter teaches c++ memory management: memory management and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-72-cpp-memory-management.md) to read the chapter.

### Chapter 73: C++ Memory Management: new and delete
This chapter teaches c++ memory management: new and delete and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-73-cpp-memory-new-delete.md) to read the chapter.

### Chapter 74: C++ Memory Management: Smart Pointers
This chapter teaches c++ memory management: smart pointers and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-74-cpp-memory-smart-pointers.md) to read the chapter.

## Part 11 — Functions

### Chapter 75: C++ Functions
This chapter teaches c++ functions and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-75-cpp-functions.md) to read the chapter.

### Chapter 76: C++ Function Parameters: Parameters/Arguments
This chapter teaches c++ function parameters: parameters/arguments and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-76-cpp-function-parameters-arguments.md) to read the chapter.

### Chapter 77: C++ Function Parameters: Default Parameter
This chapter teaches c++ function parameters: default parameter and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-77-cpp-function-default-parameter.md) to read the chapter.

### Chapter 78: C++ Function Parameters: Multiple Parameters
This chapter teaches c++ function parameters: multiple parameters and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-78-cpp-function-multiple-parameters.md) to read the chapter.

### Chapter 79: C++ Function Parameters: Return Values
This chapter teaches c++ function parameters: return values and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-79-cpp-function-return-values.md) to read the chapter.

### Chapter 80: C++ Function Parameters: Pass By Reference
This chapter teaches c++ function parameters: pass by reference and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-80-cpp-function-pass-by-reference.md) to read the chapter.

### Chapter 81: C++ Function Parameters: Pass Arrays
This chapter teaches c++ function parameters: pass arrays and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-81-cpp-function-pass-arrays.md) to read the chapter.

### Chapter 82: C++ Function Parameters: Pass Structures
This chapter teaches c++ function parameters: pass structures and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-82-cpp-function-pass-structures.md) to read the chapter.

### Chapter 83: C++ Function Parameters: Real-Life Example
This chapter teaches c++ function parameters: real-life example and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-83-cpp-function-real-life.md) to read the chapter.

### Chapter 84: C++ Function Overloading
This chapter teaches c++ function overloading and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-84-cpp-function-overloading.md) to read the chapter.

### Chapter 85: C++ Scope
This chapter teaches c++ scope and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-85-cpp-scope.md) to read the chapter.

### Chapter 86: C++ Recursion
This chapter teaches c++ recursion and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-86-cpp-recursion.md) to read the chapter.

### Chapter 87: C++ Lambda
This chapter teaches c++ lambda and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-87-cpp-lambda.md) to read the chapter.

## Part 12 — OOP, Classes, Inheritance, and Polymorphism

### Chapter 88: C++ OOP
This chapter teaches c++ oop and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-88-cpp-oop.md) to read the chapter.

### Chapter 89: C++ Classes/Objects
This chapter teaches c++ classes/objects and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-89-cpp-classes-objects.md) to read the chapter.

### Chapter 90: C++ Class Methods
This chapter teaches c++ class methods and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-90-cpp-class-methods.md) to read the chapter.

### Chapter 91: C++ Constructors: Constructors
This chapter teaches c++ constructors: constructors and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-91-cpp-constructors.md) to read the chapter.

### Chapter 92: C++ Constructors: Constructor Overloading
This chapter teaches c++ constructors: constructor overloading and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-92-cpp-constructor-overloading.md) to read the chapter.

### Chapter 93: C++ Destructors
This chapter teaches c++ destructors and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-93-cpp-destructors.md) to read the chapter.

### Chapter 94: C++ The this Pointer
This chapter teaches c++ the this pointer and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-94-cpp-this-pointer.md) to read the chapter.

### Chapter 95: C++ Access Specifiers
This chapter teaches c++ access specifiers and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-95-cpp-access-specifiers.md) to read the chapter.

### Chapter 96: C++ Encapsulation
This chapter teaches c++ encapsulation and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-96-cpp-encapsulation.md) to read the chapter.

### Chapter 97: C++ Friend Functions
This chapter teaches c++ friend functions and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-97-cpp-friend-functions.md) to read the chapter.

### Chapter 98: C++ Inheritance: Inheritance
This chapter teaches c++ inheritance: inheritance and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-98-cpp-inheritance.md) to read the chapter.

### Chapter 99: C++ Inheritance: Multilevel Inheritance
This chapter teaches c++ inheritance: multilevel inheritance and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-99-cpp-multilevel-inheritance.md) to read the chapter.

### Chapter 100: C++ Inheritance: Multiple Inheritance
This chapter teaches c++ inheritance: multiple inheritance and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-100-cpp-multiple-inheritance.md) to read the chapter.

### Chapter 101: C++ Inheritance: Access Specifiers
This chapter teaches c++ inheritance: access specifiers and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-101-cpp-inheritance-access.md) to read the chapter.

### Chapter 102: C++ Polymorphism: Polymorphism
This chapter teaches c++ polymorphism: polymorphism and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-102-cpp-polymorphism.md) to read the chapter.

### Chapter 103: C++ Polymorphism: Virtual Functions
This chapter teaches c++ polymorphism: virtual functions and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-103-cpp-virtual-functions.md) to read the chapter.

### Chapter 104: C++ Polymorphism: Abstract Classes
This chapter teaches c++ polymorphism: abstract classes and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-104-cpp-abstract-classes.md) to read the chapter.

## Part 13 — Operator Overload

### Chapter 105: C++ Operator Overload
This chapter teaches c++ operator overload and shows how it compiles to ARM64, with LLDB and Ghidra hacking exercises.

-> Click [HERE](CHAPTERS/chapter-105-cpp-operator-overload.md) to read the chapter.

## Final Chapter

### Final Chapter: Reverse Engineering the Top-Down Game
Build the game, find `takeDamage`, patch health and the alive flag, and apply clean invincibility with LLDB and Ghidra.

-> Click [HERE](CHAPTERS/chapter-106-final-game.md) to read the final chapter.

<br>

# Credits

The final game chapter and the `CHAPTERS/final-game` source are based on:

- **C++ Fundamentals** — <https://www.udemy.com/course/cpp-fundamentals>
- **GameDev.tv top-down-section** — <https://gitlab.com/GameDevTV/CPPCourse/top-down-section>

All credit for the original game design and C++ code belongs to the course
authors. The copy in this repository is adapted for macOS ARM64 reverse
engineering and for the exercises in this book.

<br>

# License
[MIT](LICENSE)
