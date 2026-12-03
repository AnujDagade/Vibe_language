# Vibe Language Specification v1.0

## Overview
Vibe is a statically-typed, Java-like compiled language designed for learning compiler construction.
It compiles Vibe source (.vibe) → C source (.c) → native binary (via gcc/clang).

File extension: `.vibe`

## 1. Lexical Grammar

### 1.1 Keywords
```
class extends static new this
if else while for return
int bool string char void
true false null
```

### 1.2 Operators & Delimiters
```
+  -  *  /  %
== != <  >  <= >=
&& || !
=
.
(  )  {  }  [  ]
;  ,
```

### 1.3 Literals
- **Integer**: sequence of digits, e.g. `42`, `0`
- **String**: `"..."` with escapes: `\n`, `\t`, `\\`, `\"`
- **Char**: `'c'` with same escapes
- **Boolean**: `true`, `false`
- **Null**: `null`

### 1.4 Identifiers
Start with letter or `_`, followed by letters, digits, or `_`.

### 1.5 Comments
- Single-line: `// ...`
- Multi-line: `/* ... */`

### 1.6 Whitespace
Spaces, tabs, newlines, carriage returns are ignored (not inside strings).

## 2. Token Types (Enum Order)

```
TOKEN_INT_LIT, TOKEN_STRING_LIT, TOKEN_CHAR_LIT,
TOKEN_CLASS, TOKEN_EXTENDS, TOKEN_STATIC, TOKEN_NEW, TOKEN_THIS,
TOKEN_IF, TOKEN_ELSE, TOKEN_WHILE, TOKEN_FOR, TOKEN_RETURN,
TOKEN_INT, TOKEN_BOOL, TOKEN_STRING, TOKEN_CHAR, TOKEN_VOID,
TOKEN_TRUE, TOKEN_FALSE, TOKEN_NULL,
TOKEN_PLUS, TOKEN_MINUS, TOKEN_STAR, TOKEN_SLASH, TOKEN_PERCENT,
TOKEN_EQ, TOKEN_NEQ, TOKEN_LT, TOKEN_GT, TOKEN_LEQ, TOKEN_GEQ,
TOKEN_AND, TOKEN_OR, TOKEN_NOT,
TOKEN_ASSIGN,
TOKEN_DOT,
TOKEN_LPAREN, TOKEN_RPAREN, TOKEN_LBRACE, TOKEN_RBRACE,
TOKEN_LBRACKET, TOKEN_RBRACKET,
TOKEN_SEMICOLON, TOKEN_COMMA,
TOKEN_IDENT, TOKEN_EOF, TOKEN_ERROR
```

## 3. AST Node Types (Enum Order)

```
NODE_PROGRAM,
NODE_CLASS_DECL,
NODE_METHOD_DECL,
NODE_FIELD_DECL,
NODE_PARAM,
NODE_BLOCK,
NODE_VAR_DECL,
NODE_IF_STMT,
NODE_WHILE_STMT,
NODE_FOR_STMT,
NODE_RETURN_STMT,
NODE_EXPR_STMT,
NODE_ASSIGN_STMT,
NODE_INT_LIT,
NODE_STRING_LIT,
NODE_CHAR_LIT,
NODE_BOOL_LIT,
NODE_NULL_LIT,
NODE_IDENT,
NODE_BINARY,
NODE_UNARY,
NODE_CALL,
NODE_METHOD_CALL,
NODE_FIELD_ACCESS,
NODE_ARRAY_ACCESS,
NODE_NEW_EXPR,
NODE_NEW_ARRAY,
NODE_CAST,
NODE_TYPE
```

## 4. Grammar (EBNF)

```
program        = classDecl* EOF ;

classDecl      = "class" IDENT ( "extends" IDENT )? "{" member* "}" ;
member         = methodDecl | fieldDecl ;
methodDecl     = "static"? type IDENT "(" paramList? ")" block ;
fieldDecl      = type IDENT ";" ;
paramList      = param ( "," param )* ;
param          = type IDENT ;

type           = baseType ( "[]" )* ;
baseType       = "int" | "bool" | "string" | "char" | "void" | IDENT ;

block          = "{" statement* "}" ;

statement      = varDecl
               | ifStmt
               | whileStmt
               | forStmt
               | returnStmt
               | exprStmt ;

varDecl        = type IDENT "=" expression ";" ;
ifStmt         = "if" "(" expression ")" block ( "else" block )? ;
whileStmt      = "while" "(" expression ")" block ;
forStmt        = "for" "(" varDecl | assignment ";" expression ";" assignment ")" block ;
returnStmt     = "return" expression? ";" ;
exprStmt       = expression ";" ;

assignment     = ( expression "." )? IDENT "=" expression
               | expression "[" expression "]" "=" expression ;

expression     = logicOr ;
logicOr        = logicAnd ( "||" logicAnd )* ;
logicAnd       = equality ( "&&" equality )* ;
equality       = comparison ( ( "==" | "!=" ) comparison )* ;
comparison     = addition ( ( "<" | ">" | "<=" | ">=" ) addition )* ;
addition       = multiplication ( ( "+" | "-" ) multiplication )* ;
multiplication = unary ( ( "*" | "/" | "%" ) unary )* ;
unary          = ( "!" | "-" ) unary | postfix ;
postfix        = primary ( "." IDENT ( "(" argList? ")" )? | "(" argList? ")" | "[" expression "]" )* ;
primary        = INT_LIT | STRING_LIT | CHAR_LIT | "true" | "false" | "null"
               | IDENT
               | "new" IDENT "(" argList? ")"
               | "new" type "[" expression "]"
               | "this"
               | "(" expression ")" ;
argList        = expression ( "," expression )* ;
```

## 5. Type System

### 5.1 Primitive Types
- `int` → 64-bit signed integer (maps to `int64_t` in C)
- `bool` → boolean (maps to `int` in C, 0=false, 1=true)
- `char` → character (maps to `char` in C)
- `string` → immutable string (maps to `char*` in C, heap-allocated)
- `void` → no value

### 5.2 Reference Types
- Class instances → pointer to struct in C
- Arrays → pointer to struct { int length; Type* data; } in C

### 5.3 Type Rules
- `+` on strings performs concatenation
- `==` on strings performs value comparison (strcmp)
- `null` can be assigned to any reference type
- Arrays know their length via `.length` field

## 6. Built-in Functions

```
void print(string s)           // print without newline
void println(string s)         // print with newline
string intToString(int n)      // int → string
int stringToInt(string s)      // string → int
int strlen(string s)           // string length
char charAt(string s, int i)   // character at index
string substring(string s, int start, int end)  // substring [start, end)
string concat(string a, string b)              // concatenate
string charToString(char c)    // char → string
string readFile(string path)   // read entire file
void writeFile(string path, string content)    // write to file
void appendFile(string path, string content)   // append to file
void exit(int code)            // exit program
int arrayLength(any[] arr)     // array length (codegen handles all array types)
string readLine()              // read a line from stdin
bool fileExists(string path)   // check if file exists
```

## 7. Code Generation Rules (Vibe → C)

### 7.1 Program Structure
Each Vibe program generates one .c file:
```c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

// Runtime support functions
// Forward declarations of all classes as structs
// Struct definitions
// Method implementations
// main() calls the entry class's main method
```

### 7.2 Class Mapping
```
class Foo {              →    typedef struct Foo {
    int x;                        int64_t x;
    string name;                  char* name;
}                                } Foo;
```

### 7.3 Method Mapping
```
class Foo {
    int add(int a, int b) {   →   int64_t Foo_add(Foo* this, int64_t a, int64_t b) {
        return a + b;                   return a + b;
    }                              }
    static void main() {       →   void Foo_main() {
        // ...                         // ...
    }                              }
}
```

### 7.4 String Operations
- String concat with `+`: generates `vibe_concat(a, b)`
- String comparison with `==`: generates `strcmp(a, b) == 0`

### 7.5 Array Mapping
```
int[] arr = new int[10];   →   VibeArrayInt* arr = vibe_new_array_int(10);
arr[0] = 42;               →   arr->data[0] = 42;
int len = arr.length;      →   int64_t len = arr->length;
```

Array struct pattern:
```c
typedef struct {
    int64_t length;
    int64_t* data;
} VibeArrayInt;
```

### 7.6 Object Creation
```
Foo f = new Foo();         →   Foo* f = (Foo*)calloc(1, sizeof(Foo));
```

If the class has a constructor:
```
Foo f = new Foo(1, "hi");  →   Foo* f = Foo_new(1, "hi");
```

Where Foo_new allocates + calls the constructor body.

## 8. Entry Point

A valid Vibe program must have exactly one class with a `static void main(string[] args)` method.
The generated C code calls this method from `int main(int argc, char** argv)`.

## 9. Example Program

```java
// hello.vibe
class Hello {
    static void main(string[] args) {
        println("Hello, Vibe!");

        int n = 10;
        int result = fibonacci(n);
        println("fibonacci(" + intToString(n) + ") = " + intToString(result));
    }

    static int fibonacci(int n) {
        if (n <= 1) {
            return n;
        }
        return fibonacci(n - 1) + fibonacci(n - 2);
    }
}
```

## 10. Self-Hosting Architecture

The bootstrap compiler (in C) and the self-hosting compiler (in Vibe) both implement the same pipeline:

```
Source (.vibe) → Lexer → Tokens → Parser → AST → CodeGen → C Source (.c) → gcc → Binary
```

Bootstrap process:
1. `gcc bootstrap/*.c -o vibec-boot` — build bootstrap compiler from C
2. `./vibec-boot self/*.vibe -o vibec.c` — use bootstrap to compile self-hosting compiler
3. `gcc vibec.c -o vibec` — build native self-hosting compiler
4. `./vibec self/*.vibe -o vibec2.c` — self-hosting compiler compiles itself
5. `diff vibec.c vibec2.c` — verify outputs match (proves correctness)

## 11. C Header Interfaces

### 11.1 lexer.h
```c
#ifndef VIBE_LEXER_H
#define VIBE_LEXER_H

typedef enum {
    TOKEN_INT_LIT, TOKEN_STRING_LIT, TOKEN_CHAR_LIT,
    TOKEN_CLASS, TOKEN_EXTENDS, TOKEN_STATIC, TOKEN_NEW, TOKEN_THIS,
    TOKEN_IF, TOKEN_ELSE, TOKEN_WHILE, TOKEN_FOR, TOKEN_RETURN,
    TOKEN_INT, TOKEN_BOOL, TOKEN_STRING, TOKEN_CHAR, TOKEN_VOID,
    TOKEN_TRUE, TOKEN_FALSE, TOKEN_NULL,
    TOKEN_PLUS, TOKEN_MINUS, TOKEN_STAR, TOKEN_SLASH, TOKEN_PERCENT,
    TOKEN_EQ, TOKEN_NEQ, TOKEN_LT, TOKEN_GT, TOKEN_LEQ, TOKEN_GEQ,
    TOKEN_AND, TOKEN_OR, TOKEN_NOT,
    TOKEN_ASSIGN,
    TOKEN_DOT,
    TOKEN_LPAREN, TOKEN_RPAREN, TOKEN_LBRACE, TOKEN_RBRACE,
    TOKEN_LBRACKET, TOKEN_RBRACKET,
    TOKEN_SEMICOLON, TOKEN_COMMA,
    TOKEN_IDENT, TOKEN_EOF, TOKEN_ERROR
} TokenType;

typedef struct {
    TokenType type;
    char* value;
    int line;
    int col;
} Token;

typedef struct {
    char* source;
    int pos;
    int line;
    int col;
    int length;
} Lexer;

void lexer_init(Lexer* lexer, char* source);
Token lexer_next(Lexer* lexer);
Token lexer_peek(Lexer* lexer);
const char* token_type_name(TokenType type);
void token_free(Token* token);

#endif
```

### 11.2 ast.h
```c
#ifndef VIBE_AST_H
#define VIBE_AST_H

#include "lexer.h"

typedef enum {
    NODE_PROGRAM,
    NODE_CLASS_DECL,
    NODE_METHOD_DECL,
    NODE_FIELD_DECL,
    NODE_PARAM,
    NODE_BLOCK,
    NODE_VAR_DECL,
    NODE_IF_STMT,
    NODE_WHILE_STMT,
    NODE_FOR_STMT,
    NODE_RETURN_STMT,
    NODE_EXPR_STMT,
    NODE_ASSIGN_STMT,
    NODE_INT_LIT,
    NODE_STRING_LIT,
    NODE_CHAR_LIT,
    NODE_BOOL_LIT,
    NODE_NULL_LIT,
    NODE_IDENT,
    NODE_BINARY,
    NODE_UNARY,
    NODE_CALL,
    NODE_METHOD_CALL,
    NODE_FIELD_ACCESS,
    NODE_ARRAY_ACCESS,
    NODE_NEW_EXPR,
    NODE_NEW_ARRAY,
    NODE_CAST,
    NODE_TYPE
} NodeType;

// Generic AST node using a flexible structure
typedef struct ASTNode {
    NodeType type;

    // Common fields
    char* string_value;        // name, operator, string literal value
    int int_value;             // integer literal, bool value

    // Type info
    char* type_name;           // "int", "bool", "string", class name, etc.
    int is_array;              // 1 if array type (e.g., int[])
    int is_static;             // 1 if static method

    // Children
    struct ASTNode** children; // dynamic array of child nodes
    int child_count;
    int child_capacity;

    // Source location
    int line;
    int col;
} ASTNode;

// Construction
ASTNode* ast_new(NodeType type);
void ast_add_child(ASTNode* parent, ASTNode* child);
void ast_free(ASTNode* node);

// Helpers
ASTNode* ast_new_int_lit(int value, int line);
ASTNode* ast_new_string_lit(const char* value, int line);
ASTNode* ast_new_char_lit(const char* value, int line);
ASTNode* ast_new_bool_lit(int value, int line);
ASTNode* ast_new_null_lit(int line);
ASTNode* ast_new_ident(const char* name, int line);
ASTNode* ast_new_binary(const char* op, ASTNode* left, ASTNode* right, int line);
ASTNode* ast_new_unary(const char* op, ASTNode* operand, int line);
ASTNode* ast_new_type(const char* name, int is_array);

// Debug
void ast_print(ASTNode* node, int indent);

#endif
```

### 11.3 parser.h
```c
#ifndef VIBE_PARSER_H
#define VIBE_PARSER_H

#include "lexer.h"
#include "ast.h"

typedef struct {
    Lexer lexer;
    Token current;
    Token previous;
    int had_error;
    char error_msg[1024];
} Parser;

void parser_init(Parser* parser, char* source);
ASTNode* parser_parse(Parser* parser);  // Returns NODE_PROGRAM

#endif
```

### 11.4 codegen.h
```c
#ifndef VIBE_CODEGEN_H
#define VIBE_CODEGEN_H

#include "ast.h"
#include <stdio.h>

typedef struct {
    FILE* out;
    int indent;
    char* current_class;    // class being generated
    int temp_count;         // for unique temp variable names
    int string_count;       // for string literal pool
} CodeGen;

void codegen_init(CodeGen* gen, FILE* out);
void codegen_generate(CodeGen* gen, ASTNode* program);

#endif
```

## 12. Project Layout

```
language/
├── SPEC.md                  # This file
├── README.md                # Quick start guide
├── Makefile                 # Top-level build
├── bootstrap/               # Bootstrap compiler (C)
│   ├── lexer.h / lexer.c
│   ├── ast.h / ast.c
│   ├── parser.h / parser.c
│   ├── codegen.h / codegen.c
│   └── main.c
├── runtime/                 # Runtime library (C)
│   └── runtime.h / runtime.c
├── self/                    # Self-hosting compiler (Vibe)
│   ├── Lexer.vibe
│   ├── Token.vibe
│   ├── AST.vibe
│   ├── Parser.vibe
│   ├── CodeGen.vibe
│   └── Main.vibe
├── stdlib/                  # Standard library (Vibe)
├── examples/                # Example programs
│   ├── hello.vibe
│   ├── fibonacci.vibe
│   ├── factorial.vibe
│   ├── classes.vibe
│   ├── arrays.vibe
│   └── guessing_game.vibe
├── tests/                   # Test suite
│   ├── run_tests.sh
│   └── *.vibe
├── docs/                    # Educational documentation
│   ├── 01-language-design.md
│   ├── 02-lexer.md
│   ├── 03-parser.md
│   ├── 04-codegen.md
│   └── 05-self-hosting.md
└── vibec                    # Compiler driver script
```
