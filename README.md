# Vibe: A Java-like Compiled Language & Self-Hosting Ecosystem

> **Vibe** is a statically-typed, object-oriented compiled programming language designed to teach compiler construction and language design from first principles. It compiles `.vibe` source code to optimized C, which compiles to native binaries.
>
> Most importantly: **Vibe is fully self-hosting** — the Vibe compiler is written in Vibe and compiles itself with a verified bit-for-bit fixed point!

---

## Quick Start

### 1. Build and Test Everything
```bash
make clean && make test
```
This single command:
1. Compiles the bootstrap compiler (`bootstrap/vibec-boot`) from C.
2. Compiles the self-hosting compiler (`self/Compiler.vibe`) to native binary (`build/vibec`).
3. Re-compiles itself through Stage 2 and Stage 3, proving bit-for-bit self-hosting.
4. Executes the automated test suite on all example programs with green passes.

### 2. Run Hello World
```bash
./vibec examples/hello.vibe --run
```
Output:
```
Hello, Vibe!
```

### 3. Compile Any Vibe Program to a Native Binary
```bash
# Compile fibonacci.vibe into native executable ./fibonacci
./vibec examples/fibonacci.vibe -o ./fibonacci

# Run it
./fibonacci
```

---

## Language Features at a Glance

### Classes, Constructors, Fields, and Methods
```java
class Point {
    int x;
    int y;

    Point(int x, int y) {
        this.x = x;
        this.y = y;
    }

    string toString() {
        return "(" + intToString(this.x) + ", " + intToString(this.y) + ")";
    }

    int distanceSquared(Point other) {
        int dx = this.x - other.x;
        int dy = this.y - other.y;
        return dx * dx + dy * dy;
    }
}
```

### Dynamic-Length Typed Arrays
```java
int[] numbers = new int[5];
int i = 0;
while (i < numbers.length) {
    numbers[i] = (i + 1) * 10;
    i = i + 1;
}
```

### Built-in Standard Library
- `print(s)`, `println(s)`: Standard output
- `readLine()`: Read line from stdin
- `intToString(n)`, `stringToInt(s)`: Conversions
- `strlen(s)`, `charAt(s, i)`, `substring(s, start, end)`, `concat(a, b)`: String operations
- `readFile(path)`, `writeFile(path, content)`, `appendFile(path, content)`, `fileExists(path)`: File I/O
- `exit(code)`: Terminate process

---

## Self-Hosting Architecture

Vibe implements the complete classic compiler pipeline both in C (bootstrap) and in Vibe (self-hosting):

```
Source (.vibe) ──► Lexer ──► Token Stream ──► Parser ──► AST ──► CodeGen ──► C Source (.c) ──► GCC ──► Native Binary
```

### The 3-Stage Fixed-Point Proof
```bash
make self-host
```
1. **Stage 1**: Bootstrap compiler (`vibec-boot`, C) compiles `self/Compiler.vibe` $\to$ `build/vibec` (Native)
2. **Stage 2**: Native `build/vibec` compiles `self/Compiler.vibe` $\to$ `build/vibec2` (Native)
3. **Stage 3**: Native `build/vibec2` compiles `self/Compiler.vibe` $\to$ `build/vibec_stage3.c`
4. **Verification**: `cmp build/vibec_stage2.c build/vibec_stage3.c` confirms **bit-for-bit identical output**!

---

## Project Structure

```
language/
├── SPEC.md                  # Complete formal language specification
├── README.md                # Quickstart and overview (this file)
├── Makefile                 # Top-level build and test automation
├── vibec                    # User-facing compiler driver script
├── bootstrap/               # Stage 0 Bootstrap Compiler (written in C11)
│   ├── lexer.h / lexer.c    # Tokenizer & scanner
│   ├── ast.h / ast.c        # Abstract Syntax Tree nodes
│   ├── parser.h / parser.c  # Recursive descent parser
│   ├── codegen.h / codegen.c# C code generator & runtime preamble
│   ├── main.c               # Compiler CLI entry point
│   └── Makefile             # Bootstrap build
├── self/                    # Stage 1+ Self-Hosting Compiler (written in Vibe!)
│   └── Compiler.vibe        # Complete self-hosting compiler in Vibe
├── examples/                # Example programs
│   ├── hello.vibe           # Hello World
│   ├── fibonacci.vibe       # Recursion and iteration
│   ├── factorial.vibe       # Factorial table
│   ├── classes.vibe         # OOP, constructors, instance methods
│   ├── arrays.vibe          # Arrays and bounds
│   ├── fizzbuzz.vibe        # Classic interview problem
│   ├── string_ops.vibe      # String manipulation and slicing
│   └── guessing_game.vibe   # Interactive console game with readLine()
├── tests/                   # Automated test suite
│   ├── run_tests.sh         # Test runner comparing actual vs expected output
│   └── expected/            # Golden expected outputs
└── docs/                    # Educational Documentation & Compiler Course
    ├── 01-language-design.md# Chapter 1: Language Design & Philosophy
    ├── 02-lexer.md          # Chapter 2: Lexical Analysis (Scanning)
    ├── 03-parser.md         # Chapter 3: Syntax Analysis & The AST
    ├── 04-codegen.md        # Chapter 4: Code Generation & Runtime System
    └── 05-self-hosting.md   # Chapter 5: Self-Hosting & The Fixed-Point Proof
```

---

## Educational Documentation

For a step-by-step masterclass on how each compiler phase works, explore the `docs/` folder:

1. [01. Language Design & Philosophy](docs/01-language-design.md) - Design trade-offs, type systems, and C transpilation.
2. [02. Lexical Analysis (The Lexer)](docs/02-lexer.md) - State machines, lookahead, and tokenization.
3. [03. Syntax Analysis & The AST (The Parser)](docs/03-parser.md) - Recursive descent, operator precedence climbing, and ASTs.
4. [04. Code Generation (The CodeGen)](docs/04-codegen.md) - Translating OOP to C structs, static dispatch, and inline runtime.
5. [05. Self-Hosting & The Fixed-Point Proof](docs/05-self-hosting.md) - Bootstrapping, T-diagrams, and proving correctness.
