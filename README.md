PL/0 Compiler & Virtual Machine

A small PL/0-style compiler and stack-based virtual machine written in C.

The pipeline is:

lex.c – lexical analyzer

parser_code_generator.c – recursive-descent parser + code generator

vm.c – PM/0-style virtual machine

The project reads a PL/0-like source program and executes it end-to-end.

Features
1. Lexer (lex.c)

Hand-written lexical analyzer (no tools like flex).

Recognizes:

Identifiers and integers

Reserved words:
begin end if then else fi while do call const var procedure read write even

Symbols/operators:
+ - * / = <> <= >= ( ) , ; . :=

Enforces language constraints:

Identifiers up to 11 characters

Numbers up to 5 digits

Handles:

Whitespace and newlines

C-style comments /* ... */

Outputs a compact token stream to tokens.txt in the form:

2 name for identifiers (identsym)

3 123 for numbers (numbersym)

Single integers for punctuation/keywords (e.g., 20 = beginsym)

On lexical errors (invalid symbol, identifier too long, number too long), emits a skipsym token and supports a unified parser error:

Error: Scanning error detected by lexer (skipsym present)

2. Parser + Code Generator (parser_code_generator.c)

Recursive-descent parser implementing a PL/0-style grammar:

program, block

const / var / procedure declarations

statement, condition, expression, term, factor

Builds a symbol table with:

kind (const = 1, var = 2, proc = 3)

name, val, lexical level, addr, and mark for scope handling

Supports:

Assignment: x := expr

begin ... end blocks

if ... then ... else ... fi

while ... do

read x;, write expr;

call procName;

Implements lexical scoping:

Tracks current_lex_level

Computes static link depth as L = current_lex_level - symbol.level

Generates PM/0 code into an internal code[] array and writes it to elf.txt using instructions:

LIT, OPR, LOD, STO, CAL, INC, JMP, JPC, SYS

Control-flow codegen:

if/then/else/fi using JPC + JMP with backpatching of M

while/do using a loop start label, JPC to exit, and a backward JMP to repeat

Procedure support:

At the top level, program emits a global JMP 0 main_start_addr so the VM starts in main and skips procedure bodies.

Each procedure block starts with a local JMP 0 0 placeholder, patched to the first executable statement after its declarations.

Error handling:

Detects grammar and semantic errors (undeclared identifier, wrong kind, missing ;, missing then/else/fi, etc.).

Integrates with the lexer’s skipsym: if a 1 token appears where a token type is expected, stops with
Error: Scanning error detected by lexer (skipsym present) and writes the message to elf.txt.

3. Virtual Machine (vm.c)

PM/0-style stack machine with:

Process Address Space (PAS) of fixed size (code at the top, stack grows downward).

Registers: PC, BP, SP, and an instruction register IR.

Uses a base(L) helper to follow static links for nested lexical scopes.

Implements:

LIT – push literal

OPR – arithmetic / logical / return operations:

RTN, ADD, SUB, MUL, DIV

EQL, NEQ, LSS, LEQ, GTR, GEQ

EVEN

LOD, STO – load/store variables using static links

CAL, RTN – procedure calls & returns with static/dynamic links and return address

INC – allocate locals on the stack

JMP, JPC – unconditional and conditional jumps

SYS – simple system operations:

M = 1: output integer at top of stack

M = 2: read integer from stdin

M = 3: halt program

Tracing:

After each instruction, prints: OP L M PC BP SP and the current stack contents.

Uses | markers to show activation record boundaries via DIV_LOCATION[].

Build

From the project root:

# Linux / macOS (gcc)
gcc lex.c -o lex
gcc parser_code_generator.c -o parser_code_generator
gcc vm.c -o vm


On Windows (MinGW / similar):

gcc lex.c -o lex.exe
gcc parser_code_generator.c -o parser_code_generator.exe
gcc vm.c -o vm.exe

Usage
1. Lexical analysis

Run the lexer on a source file:

./lex input.txt


This reads input.txt and produces a token stream in:

tokens.txt

2. Parse + code generation

Run the parser / code generator:

./parser_code_generator


This:

Reads tokens.txt

Prints the assembly code and symbol table to the terminal

Writes the final PM/0 code to:

elf.txt

3. Execute on the VM

Run the virtual machine on the generated code:

./vm elf.txt


The VM will:

Execute instructions from elf.txt

Print each instruction, registers, and stack state

Stop when it hits SYS 0 3 (HALT)

Example Program

Here’s a small PL/0-style example program you can use to test the full pipeline (different from the one used during development):

const five = 5;
var x, y;

begin
  x := five;
  y := x + 3;
  write y;
end.


Save this as:

input.txt


Then run:

./lex input.txt
./parser_code_generator
./vm elf.txt


You should see:

Assembly code printed from parser_code_generator

A symbol table with five, x, and y

The VM eventually printing something like:

Output result is: 8


(depending on the exact generated PM/0 instructions).

Notes

.exe and .txt build artifacts (like tokens.txt, elf.txt) are ignored via .gitignore; only the C source and core project files are tracked.

This project was implemented as a course assignment, but the structure is clean enough to extend with more language features (arrays, parameters, booleans, etc.) or optimizations in the future.