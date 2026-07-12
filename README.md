# ARMv7-Expression-Compiler

Simple compiler for arithmetic expressions targeting **ARMv7 (A32, A1 encoding)**.

The compiler parses a mathematical expression, translates it into ARM machine code, and emits an executable function that computes the expression at runtime.

- Supports integer arithmetic:
  - addition (`+`)
  - subtraction (`-`)
  - multiplication (`*`)
- Parentheses and standard operator precedence
- Integer constants
- Variables
- Function calls with up to 4 arguments (ARM ABI)
- Direct generation of ARMv7 machine instructions
- Uses **A1 ARM instruction encoding** (ARM state)


Supported expression elements:

- integer literals
- variables
- function calls
- operators:
  - `+`
  - `-`
  - `*`
- parentheses

