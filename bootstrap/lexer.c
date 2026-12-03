#define _POSIX_C_SOURCE 200809L
#include "lexer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

void lexer_init(Lexer* lexer, char* source) {
    lexer->source = source;
    lexer->pos = 0;
    lexer->line = 1;
    lexer->col = 1;
    lexer->length = (int)strlen(source);
    lexer->has_peek = 0;
    lexer->peek_token.value = NULL;
}

static char peek_char(Lexer* lexer) {
    if (lexer->pos >= lexer->length) return '\0';
    return lexer->source[lexer->pos];
}

static char peek_next_char(Lexer* lexer) {
    if (lexer->pos + 1 >= lexer->length) return '\0';
    return lexer->source[lexer->pos + 1];
}

static char advance_char(Lexer* lexer) {
    if (lexer->pos >= lexer->length) return '\0';
    char c = lexer->source[lexer->pos++];
    if (c == '\n') {
        lexer->line++;
        lexer->col = 1;
    } else {
        lexer->col++;
    }
    return c;
}

static void skip_whitespace_and_comments(Lexer* lexer) {
    while (lexer->pos < lexer->length) {
        char c = peek_char(lexer);
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            advance_char(lexer);
        } else if (c == '/' && peek_next_char(lexer) == '/') {
            // Single-line comment
            advance_char(lexer);
            advance_char(lexer);
            while (peek_char(lexer) != '\0' && peek_char(lexer) != '\n') {
                advance_char(lexer);
            }
        } else if (c == '/' && peek_next_char(lexer) == '*') {
            // Multi-line comment
            advance_char(lexer);
            advance_char(lexer);
            while (peek_char(lexer) != '\0') {
                if (peek_char(lexer) == '*' && peek_next_char(lexer) == '/') {
                    advance_char(lexer);
                    advance_char(lexer);
                    break;
                }
                advance_char(lexer);
            }
        } else {
            break;
        }
    }
}

static Token make_token(TokenType type, const char* value, int line, int col) {
    Token token;
    token.type = type;
    token.value = value ? strdup(value) : NULL;
    token.line = line;
    token.col = col;
    return token;
}

static TokenType check_keyword(const char* ident) {
    if (strcmp(ident, "class") == 0) return TOKEN_CLASS;
    if (strcmp(ident, "extends") == 0) return TOKEN_EXTENDS;
    if (strcmp(ident, "static") == 0) return TOKEN_STATIC;
    if (strcmp(ident, "new") == 0) return TOKEN_NEW;
    if (strcmp(ident, "this") == 0) return TOKEN_THIS;
    if (strcmp(ident, "if") == 0) return TOKEN_IF;
    if (strcmp(ident, "else") == 0) return TOKEN_ELSE;
    if (strcmp(ident, "while") == 0) return TOKEN_WHILE;
    if (strcmp(ident, "for") == 0) return TOKEN_FOR;
    if (strcmp(ident, "return") == 0) return TOKEN_RETURN;
    if (strcmp(ident, "int") == 0) return TOKEN_INT;
    if (strcmp(ident, "bool") == 0) return TOKEN_BOOL;
    if (strcmp(ident, "string") == 0) return TOKEN_STRING;
    if (strcmp(ident, "char") == 0) return TOKEN_CHAR;
    if (strcmp(ident, "void") == 0) return TOKEN_VOID;
    if (strcmp(ident, "true") == 0) return TOKEN_TRUE;
    if (strcmp(ident, "false") == 0) return TOKEN_FALSE;
    if (strcmp(ident, "null") == 0) return TOKEN_NULL;
    return TOKEN_IDENT;
}

static Token scan_token(Lexer* lexer) {
    skip_whitespace_and_comments(lexer);

    int start_line = lexer->line;
    int start_col = lexer->col;

    if (lexer->pos >= lexer->length) {
        return make_token(TOKEN_EOF, "", start_line, start_col);
    }

    char c = advance_char(lexer);

    // Identifiers & Keywords
    if (isalpha((unsigned char)c) || c == '_') {
        int start_pos = lexer->pos - 1;
        while (isalnum((unsigned char)peek_char(lexer)) || peek_char(lexer) == '_') {
            advance_char(lexer);
        }
        int len = lexer->pos - start_pos;
        char* buf = (char*)malloc(len + 1);
        memcpy(buf, lexer->source + start_pos, len);
        buf[len] = '\0';
        TokenType type = check_keyword(buf);
        Token tok = make_token(type, buf, start_line, start_col);
        free(buf);
        return tok;
    }

    // Number literals
    if (isdigit((unsigned char)c)) {
        int start_pos = lexer->pos - 1;
        while (isdigit((unsigned char)peek_char(lexer))) {
            advance_char(lexer);
        }
        int len = lexer->pos - start_pos;
        char* buf = (char*)malloc(len + 1);
        memcpy(buf, lexer->source + start_pos, len);
        buf[len] = '\0';
        Token tok = make_token(TOKEN_INT_LIT, buf, start_line, start_col);
        free(buf);
        return tok;
    }

    // String literals
    if (c == '"') {
        int cap = 64;
        int len = 0;
        char* buf = (char*)malloc(cap);
        while (peek_char(lexer) != '"' && peek_char(lexer) != '\0') {
            char sc = advance_char(lexer);
            if (sc == '\\') {
                char esc = advance_char(lexer);
                if (esc == 'n') sc = '\n';
                else if (esc == 't') sc = '\t';
                else if (esc == 'r') sc = '\r';
                else if (esc == '\\') sc = '\\';
                else if (esc == '"') sc = '"';
                else if (esc == '0') sc = '\0';
                else sc = esc;
            }
            if (len + 2 >= cap) {
                cap *= 2;
                buf = (char*)realloc(buf, cap);
            }
            buf[len++] = sc;
        }
        if (peek_char(lexer) == '"') {
            advance_char(lexer); // consume closing quote
        }
        buf[len] = '\0';
        Token tok = make_token(TOKEN_STRING_LIT, buf, start_line, start_col);
        free(buf);
        return tok;
    }

    // Character literals
    if (c == '\'') {
        char ch = advance_char(lexer);
        if (ch == '\\') {
            char esc = advance_char(lexer);
            if (esc == 'n') ch = '\n';
            else if (esc == 't') ch = '\t';
            else if (esc == 'r') ch = '\r';
            else if (esc == '\\') ch = '\\';
            else if (esc == '\'') ch = '\'';
            else if (esc == '0') ch = '\0';
            else ch = esc;
        }
        if (peek_char(lexer) == '\'') {
            advance_char(lexer);
        }
        char buf[2] = { ch, '\0' };
        return make_token(TOKEN_CHAR_LIT, buf, start_line, start_col);
    }

    // Operators and Delimiters
    switch (c) {
        case '+': return make_token(TOKEN_PLUS, "+", start_line, start_col);
        case '-': return make_token(TOKEN_MINUS, "-", start_line, start_col);
        case '*': return make_token(TOKEN_STAR, "*", start_line, start_col);
        case '/': return make_token(TOKEN_SLASH, "/", start_line, start_col);
        case '%': return make_token(TOKEN_PERCENT, "%", start_line, start_col);
        case '.': return make_token(TOKEN_DOT, ".", start_line, start_col);
        case '(': return make_token(TOKEN_LPAREN, "(", start_line, start_col);
        case ')': return make_token(TOKEN_RPAREN, ")", start_line, start_col);
        case '{': return make_token(TOKEN_LBRACE, "{", start_line, start_col);
        case '}': return make_token(TOKEN_RBRACE, "}", start_line, start_col);
        case '[': return make_token(TOKEN_LBRACKET, "[", start_line, start_col);
        case ']': return make_token(TOKEN_RBRACKET, "]", start_line, start_col);
        case ';': return make_token(TOKEN_SEMICOLON, ";", start_line, start_col);
        case ',': return make_token(TOKEN_COMMA, ",", start_line, start_col);

        case '=':
            if (peek_char(lexer) == '=') {
                advance_char(lexer);
                return make_token(TOKEN_EQ, "==", start_line, start_col);
            }
            return make_token(TOKEN_ASSIGN, "=", start_line, start_col);

        case '!':
            if (peek_char(lexer) == '=') {
                advance_char(lexer);
                return make_token(TOKEN_NEQ, "!=", start_line, start_col);
            }
            return make_token(TOKEN_NOT, "!", start_line, start_col);

        case '<':
            if (peek_char(lexer) == '=') {
                advance_char(lexer);
                return make_token(TOKEN_LEQ, "<=", start_line, start_col);
            }
            return make_token(TOKEN_LT, "<", start_line, start_col);

        case '>':
            if (peek_char(lexer) == '=') {
                advance_char(lexer);
                return make_token(TOKEN_GEQ, ">=", start_line, start_col);
            }
            return make_token(TOKEN_GT, ">", start_line, start_col);

        case '&':
            if (peek_char(lexer) == '&') {
                advance_char(lexer);
                return make_token(TOKEN_AND, "&&", start_line, start_col);
            }
            break;

        case '|':
            if (peek_char(lexer) == '|') {
                advance_char(lexer);
                return make_token(TOKEN_OR, "||", start_line, start_col);
            }
            break;
    }

    char err_buf[32];
    snprintf(err_buf, sizeof(err_buf), "Unexpected char '%c'", c);
    return make_token(TOKEN_ERROR, err_buf, start_line, start_col);
}

Token lexer_next(Lexer* lexer) {
    if (lexer->has_peek) {
        lexer->has_peek = 0;
        return lexer->peek_token;
    }
    return scan_token(lexer);
}

Token lexer_peek(Lexer* lexer) {
    if (!lexer->has_peek) {
        lexer->peek_token = scan_token(lexer);
        lexer->has_peek = 1;
    }
    Token copy = lexer->peek_token;
    copy.value = copy.value ? strdup(copy.value) : NULL;
    return copy;
}

const char* token_type_name(TokenType type) {
    switch (type) {
        case TOKEN_INT_LIT: return "INT_LIT";
        case TOKEN_STRING_LIT: return "STRING_LIT";
        case TOKEN_CHAR_LIT: return "CHAR_LIT";
        case TOKEN_CLASS: return "class";
        case TOKEN_EXTENDS: return "extends";
        case TOKEN_STATIC: return "static";
        case TOKEN_NEW: return "new";
        case TOKEN_THIS: return "this";
        case TOKEN_IF: return "if";
        case TOKEN_ELSE: return "else";
        case TOKEN_WHILE: return "while";
        case TOKEN_FOR: return "for";
        case TOKEN_RETURN: return "return";
        case TOKEN_INT: return "int";
        case TOKEN_BOOL: return "bool";
        case TOKEN_STRING: return "string";
        case TOKEN_CHAR: return "char";
        case TOKEN_VOID: return "void";
        case TOKEN_TRUE: return "true";
        case TOKEN_FALSE: return "false";
        case TOKEN_NULL: return "null";
        case TOKEN_PLUS: return "+";
        case TOKEN_MINUS: return "-";
        case TOKEN_STAR: return "*";
        case TOKEN_SLASH: return "/";
        case TOKEN_PERCENT: return "%";
        case TOKEN_EQ: return "==";
        case TOKEN_NEQ: return "!=";
        case TOKEN_LT: return "<";
        case TOKEN_GT: return ">";
        case TOKEN_LEQ: return "<=";
        case TOKEN_GEQ: return ">=";
        case TOKEN_AND: return "&&";
        case TOKEN_OR: return "||";
        case TOKEN_NOT: return "!";
        case TOKEN_ASSIGN: return "=";
        case TOKEN_DOT: return ".";
        case TOKEN_LPAREN: return "(";
        case TOKEN_RPAREN: return ")";
        case TOKEN_LBRACE: return "{";
        case TOKEN_RBRACE: return "}";
        case TOKEN_LBRACKET: return "[";
        case TOKEN_RBRACKET: return "]";
        case TOKEN_SEMICOLON: return ";";
        case TOKEN_COMMA: return ",";
        case TOKEN_IDENT: return "IDENT";
        case TOKEN_EOF: return "EOF";
        case TOKEN_ERROR: return "ERROR";
        default: return "UNKNOWN";
    }
}

void token_free(Token* token) {
    if (token && token->value) {
        free(token->value);
        token->value = NULL;
    }
}
