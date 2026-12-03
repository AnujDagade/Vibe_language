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
    Token peek_token;
    int has_peek;
} Lexer;

void lexer_init(Lexer* lexer, char* source);
Token lexer_next(Lexer* lexer);
Token lexer_peek(Lexer* lexer);
const char* token_type_name(TokenType type);
void token_free(Token* token);

#endif
