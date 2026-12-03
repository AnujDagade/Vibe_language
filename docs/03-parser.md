# Chapter 3: Syntax Analysis & The AST (The Parser)

Once the lexer provides a stream of tokens, the **parser** takes over.

The parser verifies that tokens follow the grammatical rules of the language and builds a tree data structure called an **Abstract Syntax Tree (AST)**.

---

## 1. What is an Abstract Syntax Tree (AST)?

A string of tokens is linear (1-dimensional), but programs are hierarchical (trees):
- A **Program** contains **Classes**.
- A **Class** contains **Fields** and **Methods**.
- A **Method** contains a block of **Statements**.
- A **Statement** (like an `if` condition) contains **Expressions**.
- An **Expression** (like `2 * (3 + 4)`) contains nested sub-expressions.

For example, the expression:
```java
result = a + b * 2;
```
becomes this tree in memory:

```
          [ASSIGN_STMT]
         /             \
     [IDENT: result]  [BINARY: +]
                     /          \
                [IDENT: a]    [BINARY: *]
                             /          \
                        [IDENT: b]   [INT_LIT: 2]
```

Notice how multiplication (`*`) is deeper in the tree than addition (`+`). When we evaluate or generate code for this tree from the bottom up, `b * 2` will automatically happen *before* adding `a`!

---

## 2. Recursive Descent Parsing

Vibe uses a **Recursive Descent Parser**, which is the most intuitive and widely used parsing technique (used by GCC, Clang, Rustc, and V8).

### The Core Idea
Every grammar rule becomes a function in the code:
- To parse a class: call `parse_class()`
- To parse a method: call `parse_method()`
- To parse a statement: call `parse_statement()`
- To parse an expression: call `parse_expression()`

These functions call each other recursively following the grammar rules.

### Helper Functions
The parser navigates tokens with 4 simple primitives:
1. `check(type)`: Returns true if the current token matches `type`.
2. `match(type)`: If the current token matches, advances and returns true; otherwise false.
3. `expect(type, "error message")`: If the current token matches, advances; if not, records a syntax error.
4. `advance()`: Consumes the current token and fetches the next.

---

## 3. Parsing Grammar: Formal Rules (EBNF)

Here is a simplified view of Vibe's grammar:

```ebnf
program        := classDecl* EOF
classDecl      := "class" IDENT "{" member* "}"
member         := methodDecl | fieldDecl
methodDecl     := "static"? type IDENT "(" paramList? ")" block
fieldDecl      := type IDENT ";"
statement      := varDecl | ifStmt | whileStmt | returnStmt | exprStmt
```

Look at how directly `parse_class()` mirrors the grammar:
```c
static ASTNode* parse_class(Parser* parser) {
    expect(parser, TOKEN_CLASS, "Expected 'class'");
    char* name = strdup(parser->current.value);
    advance(parser);

    ASTNode* class_node = ast_new(NODE_CLASS_DECL, line, col);
    class_node->string_value = name;

    expect(parser, TOKEN_LBRACE, "Expected '{'");
    while (!check(parser, TOKEN_RBRACE)) {
        ast_add_child(class_node, parse_member(parser));
    }
    expect(parser, TOKEN_RBRACE, "Expected '}'");
    return class_node;
}
```

---

## 4. Operator Precedence: The Precedence Climbing Pattern

How does a parser know that `2 + 3 * 4` means `2 + (3 * 4)` and NOT `(2 + 3) * 4`?

In recursive descent, this is solved by **stratifying the expression grammar** into a hierarchy of functions, where each function calls the one with the *next higher precedence*:

```
Lowest Precedence
  ▲   parse_assignment()        (=)
  │   parse_logic_or()          (||)
  │   parse_logic_and()         (&&)
  │   parse_equality()          (==, !=)
  │   parse_comparison()        (<, >, <=, >=)
  │   parse_addition()          (+, -)
  │   parse_multiplication()    (*, /, %)
  │   parse_unary()             (!, -)
  │   parse_postfix()           (., (), [])
  │   parse_primary()           (literals, identifiers, (expr))
Highest Precedence
```

Because `parse_addition` calls `parse_multiplication`, the multiplication nodes are created *first* (lower in the tree) and become children of the addition node!

---

## 5. Disambiguating Statements: LL(1) Lookahead

Consider these two statements:
1. `int count = 10;` -> Variable declaration
2. `count = 10;`     -> Assignment statement
3. `Point p = new Point();` -> Variable declaration (type is a class name!)

When the parser sees an identifier like `Point`, how does it know if `Point` is a **type** or a **variable**?

It looks ahead at the *next* token:
- If `Point` is followed by another identifier (`p`), it's a variable declaration: `Type var = ...`!
- If `count` is followed by `=`, it's an assignment statement!
- If `arr` is followed by `[`, it inspects whether it's an index access `arr[i] = ...` or array type `Point[] arr`.

This lookahead capability is what makes LL(1) parsers fast, deterministic, and free of guessing or backtracking.

---

## 6. What's Next?
Now that the program's structure is safely represented in the AST, how do we turn it into runnable code?
Read **[Chapter 4: Code Generation & The Runtime System](04-codegen.md)**!
