# Chapter 2: Lexical Analysis (The Lexer)

The first phase of any compiler is **lexical analysis**, commonly called **scanning** or **tokenization**.

The lexer takes raw source text (a string of bytes) and turns it into a stream of meaningful, atomic units called **Tokens**.

---

## 1. Characters vs. Tokens

Imagine the human eye reading this English sentence:
> *"The quick brown fox jumps."*

Your brain doesn't see isolated pixels or letters: `T-h-e- -q-u-i-c-k`. It groups letters into **words** and identifies punctuation.

The compiler does the exact same thing:

```
Source code text:
"int count = 42;"

Lexer output (Tokens):
[TOKEN_INT, "int"]
[TOKEN_IDENT, "count"]
[TOKEN_ASSIGN, "="]
[TOKEN_INT_LIT, "42"]
[TOKEN_SEMICOLON, ";"]
[TOKEN_EOF, ""]
```

---

## 2. Token Anatomy

Every token in Vibe carries three pieces of information:
1. **Type**: An enum/integer indicating what grammatical category it belongs to (`TOKEN_CLASS`, `TOKEN_PLUS`, `TOKEN_STRING_LIT`, etc.).
2. **Lexeme/Value**: The literal string of characters from the source (e.g. `"myVariable"`, `"123"`).
3. **Location (Line & Column)**: Crucial for printing helpful syntax errors when parsing fails!

In C:
```c
typedef struct {
    TokenType type;
    char* value;
    int line;
    int col;
} Token;
```

In Vibe (`self/Compiler.vibe`):
```java
class Token {
    int type;
    string value;
    int line;
    int col;
}
```

---

## 3. How the Lexer Works: The State Machine

A lexer works by maintaining a cursor `pos` in the source string. At each step, it inspects the character at `pos`:

```
source: "class Point { ... }"
         ^
        pos = 0 ('c')
```

### 3.1 Skipping Whitespace and Comments
Before matching any token, the lexer skips spaces, tabs, and newlines. It also discards comments:
- **Single-line comments**: `// ...` advances until `\n`.
- **Multi-line comments**: `/* ... */` advances until `*/`.

```c
static void skip_whitespace_and_comments(Lexer* lexer) {
    while (lexer->pos < lexer->length) {
        char c = peek_char(lexer);
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            advance_char(lexer);
        } else if (c == '/' && peek_next_char(lexer) == '/') {
            // Skip until newline
        } else if (c == '/' && peek_next_char(lexer) == '*') {
            // Skip until */
        } else {
            break;
        }
    }
}
```

### 3.2 Identifying Words: Keywords vs. Identifiers
When the lexer sees an alphabetical character (`[a-zA-Z_]`), it accumulates characters until a non-alphanumeric character is reached.

Then it asks: **"Is this word a reserved keyword?"**
- If the word is in the keyword table (`class`, `static`, `if`, `while`, `int`), it emits a keyword token.
- Otherwise, it emits an identifier token (`TOKEN_IDENT`).

```c
static TokenType check_keyword(const char* ident) {
    if (strcmp(ident, "class") == 0) return TOKEN_CLASS;
    if (strcmp(ident, "if") == 0) return TOKEN_IF;
    if (strcmp(ident, "while") == 0) return TOKEN_WHILE;
    if (strcmp(ident, "return") == 0) return TOKEN_RETURN;
    ...
    return TOKEN_IDENT; // Not a keyword, so it's a variable or class name!
}
```

### 3.3 Two-Character Operators: Lookahead (Peeking)
Some symbols share initial characters:
- `=` (assignment) vs. `==` (equality)
- `!` (not) vs. `!=` (not equal)
- `<` (less than) vs. `<=` (less than or equal)

To distinguish them, the lexer looks at the **next character** without consuming it:
```c
case '=':
    if (peek_char(lexer) == '=') {
        advance_char(lexer);
        return make_token(TOKEN_EQ, "==");
    }
    return make_token(TOKEN_ASSIGN, "=");
```

### 3.4 String and Character Escapes
When scanning `"Hello\nWorld"`, the literal characters `\` and `n` must be converted to an actual newline byte (ASCII 10). The lexer handles escape sequences:
- `\n` -> Newline
- `\t` -> Tab
- `\r` -> Carriage return
- `\\` -> Backslash
- `\"` -> Quotation mark
- `\0` -> Null byte

---

## 4. Peeking Ahead in the Token Stream

A recursive descent parser often needs to know what the *next* token is before deciding what grammar rule to apply.

Our lexer supports **token peeking** (`lexer_peek`):
```c
Token lexer_peek(Lexer* lexer) {
    if (!lexer->has_peek) {
        lexer->peek_token = scan_token(lexer);
        lexer->has_peek = 1;
    }
    return lexer->peek_token;
}
```
When `lexer_next()` is called, it returns the cached token and resets the flag. This gives the parser 1-token lookahead (LL(1)) without any complex backtracking!

---

## 5. What's Next?
Now that we have a stream of tokens, how do we understand the structure and meaning of the program?
Proceed to **[Chapter 3: Syntax Analysis & The AST](03-parser.md)**!
