# PL/0 Compiler & Virtual Machine

A small PL/0-style compiler and stack-based virtual machine written in C.

The pipeline is:

1. `lex.c` – lexical analyzer  
2. `parser_code_generator.c` – recursive-descent parser + code generator  
3. `vm.c` – PM/0-style virtual machine  

The project reads a PL/0-like source program and executes it end-to-end.

---

## Features

### Lexer (`lex.c`)

Hand-written lexical analyzer (no tools like flex).

**Recognizes:**

- Identifiers and integers
- Reserved words:  
  `begin end if then else fi while do call const var procedure read write even`
- Symbols / operators:  
  `+ - * / = <> <= >= ( ) , ; . :=`

**Language constraints:**

- Identifiers up to **11** characters  
- Numbers up to **5** digits  

**Handles:**

- Whitespace and newlines  
- C-style comments: `/* ... */`  

**Output:**

- Writes a compact token stream to `tokens.txt`, e.g.:
  - `2 name` for identifiers (`identsym`)
  - `3 123` for numbers (`numbersym`)
  - Single integers for punctuation / keywords (e.g., `20` = `beginsym`)

**Lexical errors:**

- On invalid symbols, identifier-too-long, or number-too-long, emits a `skipsym` token
- The parser treats that as:  
  `Error: Scanning error detected by lexer (skipsym present)`

---

### Parser + Code Generator (`parser_code_generator.c`)

Recursive-descent parser implementing a PL/0-style grammar:

- `program`, `block`
- `const` / `var` / `procedure` declarations
- `statement`, `condition`, `expression`, `term`, `factor`

**Symbol table:**

Each entry stores:

- `kind` – `1 = const`, `2 = var`, `3 = proc`
- `name`
- `val`
- lexical `level`
- `addr`
- `mark` (for scope / availability)

**Supported constructs:**

- Assignment: `x := expr`
- Block: `begin ... end`
- Conditionals: `if ... then ... else ... fi`
- Loops: `while ... do`
- I/O: `read x;`, `write expr;`
- Procedure call: `call procName;`

**Lexical scoping:**

- Tracks `current_lex_level`
- Computes static link depth as  
  `L = current_lex_level - symbol.level`

**Code generation:**

- Generates PM/0-style instructions into an internal `code[]` array
- Writes final code to `elf.txt`
- Uses instructions:  
  `LIT, OPR, LOD, STO, CAL, INC, JMP, JPC, SYS`

**Control flow:**

- `if / then / else / fi`:
  - Uses `JPC` and `JMP` with backpatching of `M`
- `while / do`:
  - Labels loop start
  - Uses `JPC` to exit and a backward `JMP` to repeat

**Procedures:**

- At the top level, `program` emits a global `JMP 0 main_start_addr` so the VM starts in `main` and skips procedure bodies.
- Each `procedure` block:
  - Starts with a local `JMP 0 0` placeholder
  - Is patched to jump to the first executable statement after its declarations

**Error handling:**

- Detects:
  - Undeclared identifiers
  - Wrong symbol kind (e.g., assigning to a const)
  - Missing `;`, `then`, `else`, `fi`, etc.
- Integrates with `skipsym`: if a `1` token appears where a token type is expected, it reports  
  `Error: Scanning error detected by lexer (skipsym present)`  
  and writes the message to `elf.txt`.

---

### Virtual Machine (`vm.c`)

PM/0-style stack machine:

- **Process Address Space (PAS):** fixed size, code at the top, stack grows downward
- **Registers:** `PC`, `BP`, `SP`, and instruction register `IR`

**Static links:**

- Uses `base(L)` helper to follow static links for nested lexical scopes.

**Implemented instructions:**

- `LIT` – push literal
- `OPR` – arithmetic / logical / return:
  - `RTN, ADD, SUB, MUL, DIV`
  - `EQL, NEQ, LSS, LEQ, GTR, GEQ`
  - `EVEN`
- `LOD`, `STO` – load/store variables using static links
- `CAL`, `RTN` – procedure calls & returns (static/dynamic link + return address)
- `INC` – allocate locals on the stack
- `JMP`, `JPC` – unconditional and conditional jumps
- `SYS` – simple system ops:
  - `M = 1`: output integer at top of stack
  - `M = 2`: read integer from stdin
  - `M = 3`: halt program

**Tracing:**

- After each instruction, prints:  
  `OP L M PC BP SP` and the current stack contents.
- Uses `|` markers (via `DIV_LOCATION[]`) to show activation record boundaries.

---

## Build

From the project root:

```bash
# Linux / macOS (gcc)
gcc lex.c -o lex
gcc parser_code_generator.c -o parser_code_generator
gcc vm.c -o vm
```

On Windows (MinGW / similar):

```bash
gcc lex.c -o lex.exe
gcc parser_code_generator.c -o parser_code_generator.exe
gcc vm.c -o vm.exe
```

---

## Usage

### 1. Lexical analysis

Run the lexer on a source file:

```bash
./lex input.txt
```

This reads `input.txt` and produces a token stream in:

```text
tokens.txt
```

---

### 2. Parse + code generation

Run the parser / code generator:

```bash
./parser_code_generator
```

This:

- Reads `tokens.txt`
- Prints the assembly code and symbol table to the terminal
- Writes the final PM/0 code to:

```text
elf.txt
```

---

### 3. Execute on the VM

Run the virtual machine on the generated code:

```bash
./vm elf.txt
```

The VM will:

- Execute instructions from `elf.txt`
- Print each instruction, registers, and stack state
- Stop when it hits `SYS 0 3` (HALT)

---

## Example Program

Here’s a small PL/0-style example program you can use to test the full pipeline:

```pl0
const five = 5;
var x, y;

begin
  x := five;
  y := x + 3;
  write y;
end.
```

Save this as:

```text
input.txt
```

Then run:

```bash
./lex input.txt
./parser_code_generator
./vm elf.txt
```

You should see:

```text
Assembly Code:
  Line     OP      L      M
     0    JMP      0      3
     1    INC      0      5
     2    LIT      0      5
     3    STO      0      3
     4    LOD      0      3
     5    LIT      0      3
     6    OPR      0      1
     7    STO      0      4
     8    LOD      0      4
     9    SYS      0      1
    10    SYS      0      3

Symbol Table:

  Kind |       Name |    Val |  Level | Address |   Mark
--------------------------------------------------------
     1 |       five |      5 |      0 |      0 |      1
     2 |          x |      0 |      0 |      3 |      1
     2 |          y |      0 |      0 |      4 |      1
```

---

## Notes

- `.exe` and `.txt` build artifacts (like `tokens.txt`, `elf.txt`) are ignored via `.gitignore`; only the C source and core project files are tracked.
- This project was implemented as a course assignment, but the structure is clean enough to extend with more language features (arrays, parameters, booleans, etc.) or optimizations in the future.
