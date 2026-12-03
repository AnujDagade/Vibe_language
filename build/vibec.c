/* --- Vibe Runtime Preamble --- */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>

/* Array Definitions */
typedef struct { int64_t length; int64_t* data; } VibeArray_int;
typedef struct { int64_t length; char** data; } VibeArray_string;
typedef struct { int64_t length; int* data; } VibeArray_bool;
typedef struct { int64_t length; char* data; } VibeArray_char;
typedef struct { int64_t length; void** data; } VibeArray_ptr;

static inline VibeArray_int* vibe_new_array_int(int64_t len) {
    VibeArray_int* a = (VibeArray_int*)malloc(sizeof(VibeArray_int));
    a->length = len;
    a->data = (int64_t*)calloc(len > 0 ? len : 1, sizeof(int64_t));
    return a;
}
static inline VibeArray_string* vibe_new_array_string(int64_t len) {
    VibeArray_string* a = (VibeArray_string*)malloc(sizeof(VibeArray_string));
    a->length = len;
    a->data = (char**)calloc(len > 0 ? len : 1, sizeof(char*));
    return a;
}
static inline VibeArray_bool* vibe_new_array_bool(int64_t len) {
    VibeArray_bool* a = (VibeArray_bool*)malloc(sizeof(VibeArray_bool));
    a->length = len;
    a->data = (int*)calloc(len > 0 ? len : 1, sizeof(int));
    return a;
}
static inline VibeArray_char* vibe_new_array_char(int64_t len) {
    VibeArray_char* a = (VibeArray_char*)malloc(sizeof(VibeArray_char));
    a->length = len;
    a->data = (char*)calloc(len > 0 ? len : 1, sizeof(char));
    return a;
}
static inline VibeArray_ptr* vibe_new_array_ptr(int64_t len) {
    VibeArray_ptr* a = (VibeArray_ptr*)malloc(sizeof(VibeArray_ptr));
    a->length = len;
    a->data = (void**)calloc(len > 0 ? len : 1, sizeof(void*));
    return a;
}

/* Runtime Functions */
static inline void vibe_print(const char* s) {
    printf("%s", s ? s : "null");
    fflush(stdout);
}
static inline void vibe_println(const char* s) {
    printf("%s\n", s ? s : "null");
}
static inline char* vibe_concat(const char* a, const char* b) {
    const char* sa = a ? a : "null";
    const char* sb = b ? b : "null";
    size_t la = strlen(sa);
    size_t lb = strlen(sb);
    char* res = (char*)malloc(la + lb + 1);
    memcpy(res, sa, la);
    memcpy(res + la, sb, lb);
    res[la + lb] = '\0';
    return res;
}
static inline char* vibe_intToString(int64_t n) {
    char buf[64];
    snprintf(buf, sizeof(buf), "%lld", (long long)n);
    return strdup(buf);
}
static inline int64_t vibe_stringToInt(const char* s) {
    return s ? atoll(s) : 0;
}
static inline int64_t vibe_strlen(const char* s) {
    return s ? (int64_t)strlen(s) : 0;
}
static inline char vibe_charAt(const char* s, int64_t i) {
    if (!s) return '\0';
    int64_t len = (int64_t)strlen(s);
    if (i < 0 || i >= len) return '\0';
    return s[i];
}
static inline char* vibe_substring(const char* s, int64_t start, int64_t end) {
    if (!s) return strdup("");
    int64_t len = (int64_t)strlen(s);
    if (start < 0) start = 0;
    if (end > len) end = len;
    if (start >= end) return strdup("");
    int64_t sub_len = end - start;
    char* res = (char*)malloc(sub_len + 1);
    memcpy(res, s + start, sub_len);
    res[sub_len] = '\0';
    return res;
}
static inline char* vibe_charToString(char c) {
    char* res = (char*)malloc(2);
    res[0] = c;
    res[1] = '\0';
    return res;
}
static inline char* vibe_readFile(const char* path) {
    if (!path) return strdup("");
    FILE* f = fopen(path, "rb");
    if (!f) return strdup("");
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    char* buf = (char*)malloc(sz + 1);
    if (sz > 0) fread(buf, 1, sz, f);
    buf[sz] = '\0';
    fclose(f);
    return buf;
}
static inline void vibe_writeFile(const char* path, const char* content) {
    if (!path) return;
    FILE* f = fopen(path, "wb");
    if (!f) return;
    if (content) fputs(content, f);
    fclose(f);
}
static inline void vibe_appendFile(const char* path, const char* content) {
    if (!path) return;
    FILE* f = fopen(path, "ab");
    if (!f) return;
    if (content) fputs(content, f);
    fclose(f);
}
static inline char* vibe_readLine(void) {
    char buf[4096];
    if (!fgets(buf, sizeof(buf), stdin)) return strdup("");
    size_t l = strlen(buf);
    while (l > 0 && (buf[l - 1] == '\n' || buf[l - 1] == '\r')) {
        buf[--l] = '\0';
    }
    return strdup(buf);
}
static inline int vibe_fileExists(const char* path) {
    if (!path) return 0;
    FILE* f = fopen(path, "r");
    if (f) { fclose(f); return 1; }
    return 0;
}
static inline void vibe_exit(int64_t code) {
    exit((int)code);
}
/* --- End Runtime --- */

/* Forward Declarations of Classes */
typedef struct Token Token;
typedef struct Lexer Lexer;
typedef struct ASTNode ASTNode;
typedef struct Parser Parser;
typedef struct CodeGen CodeGen;
typedef struct Compiler Compiler;

/* Class Struct Definitions */
struct Token {
    int64_t type;
    char* value;
    int64_t line;
    int64_t col;
};

struct Lexer {
    char* source;
    int64_t pos;
    int64_t length;
    int64_t line;
    int64_t col;
};

struct ASTNode {
    int64_t type;
    char* strVal;
    int64_t intVal;
    char* typeName;
    int64_t isArray;
    int64_t isStatic;
    VibeArray_ptr* children;
    int64_t childCount;
    int64_t line;
};

struct Parser {
    Lexer* lexer;
    Token* current;
    Token* previous;
    int64_t hadError;
    char* errorMsg;
    char* currentClass;
};

struct CodeGen {
    char* out;
    int64_t indent;
    char* currentClass;
    char* mainClass;
};

struct Compiler {
    char _dummy;
};

/* Method Prototypes */
Token* Token_new(int64_t type, char* value, int64_t line, int64_t col);
Lexer* Lexer_new(char* src);
char Lexer_peek(Lexer* this_);
char Lexer_peekNext(Lexer* this_);
char Lexer_advance(Lexer* this_);
void Lexer_skipWhitespace(Lexer* this_);
int Lexer_isDigit(Lexer* this_, char c);
int Lexer_isAlpha(Lexer* this_, char c);
int64_t Lexer_checkKeyword(Lexer* this_, char* s);
Token* Lexer_nextToken(Lexer* this_);
ASTNode* ASTNode_new(int64_t type, int64_t line);
void ASTNode_addChild(ASTNode* this_, ASTNode* child);
Parser* Parser_new(char* src);
void Parser_advance(Parser* this_);
int Parser_check(Parser* this_, int64_t type);
int Parser_match(Parser* this_, int64_t type);
void Parser_expect(Parser* this_, int64_t type, char* msg);
int Parser_isTypeToken(Parser* this_, int64_t type);
ASTNode* Parser_parseType(Parser* this_);
ASTNode* Parser_parseClass(Parser* this_);
int Parser_isNextLparen(Parser* this_);
ASTNode* Parser_parseMember(Parser* this_);
ASTNode* Parser_parseBlock(Parser* this_);
ASTNode* Parser_parseStatement(Parser* this_);
int Parser_isNextIdent(Parser* this_);
ASTNode* Parser_parseExpression(Parser* this_);
ASTNode* Parser_parseAssignment(Parser* this_);
ASTNode* Parser_parseLogicalOr(Parser* this_);
ASTNode* Parser_parseLogicalAnd(Parser* this_);
ASTNode* Parser_parseEquality(Parser* this_);
ASTNode* Parser_parseComparison(Parser* this_);
ASTNode* Parser_parseAddition(Parser* this_);
ASTNode* Parser_parseMultiplication(Parser* this_);
ASTNode* Parser_parseUnary(Parser* this_);
ASTNode* Parser_parsePostfix(Parser* this_);
ASTNode* Parser_parsePrimary(Parser* this_);
ASTNode* Parser_parse(Parser* this_);
CodeGen* CodeGen_new(void);
void CodeGen_emit(CodeGen* this_, char* s);
void CodeGen_emitIndent(CodeGen* this_);
char* CodeGen_cType(CodeGen* this_, char* tname, int64_t isArr);
void CodeGen_emitPreamble(CodeGen* this_);
int CodeGen_isStringType(CodeGen* this_, ASTNode* node);
void CodeGen_emitStringEscaped(CodeGen* this_, char* s);
void CodeGen_emitCharEscaped(CodeGen* this_, char* val);
void CodeGen_emitExpr(CodeGen* this_, ASTNode* node);
void CodeGen_emitStmt(CodeGen* this_, ASTNode* node);
void CodeGen_generate(CodeGen* this_, ASTNode* prog);
void Compiler_main(VibeArray_string* args);

/* Method Implementations */
Token* Token_new(int64_t type, char* value, int64_t line, int64_t col) {
    Token* this_ = (Token*)calloc(1, sizeof(Token));
    this_->type = type;
    this_->value = value;
    this_->line = line;
    this_->col = col;
    return this_;
}

Lexer* Lexer_new(char* src) {
    Lexer* this_ = (Lexer*)calloc(1, sizeof(Lexer));
    this_->source = src;
    this_->pos = 0LL;
    this_->length = vibe_strlen(src);
    this_->line = 1LL;
    this_->col = 1LL;
    return this_;
}

char Lexer_peek(Lexer* this_) {
    if ((this_->pos >= this_->length))
    {
        return '\0';
    }
    return vibe_charAt(this_->source, this_->pos);
}

char Lexer_peekNext(Lexer* this_) {
    if (((this_->pos + 1LL) >= this_->length))
    {
        return '\0';
    }
    return vibe_charAt(this_->source, (this_->pos + 1LL));
}

char Lexer_advance(Lexer* this_) {
    if ((this_->pos >= this_->length))
    {
        return '\0';
    }
    char c = vibe_charAt(this_->source, this_->pos);
    this_->pos = (this_->pos + 1LL);
    if ((c == '\n'))
    {
        this_->line = (this_->line + 1LL);
        this_->col = 1LL;
    }
    else
    {
        this_->col = (this_->col + 1LL);
    }
    return c;
}

void Lexer_skipWhitespace(Lexer* this_) {
    while ((this_->pos < this_->length))
    {
        char c = Lexer_peek(this_);
        if (((((c == ' ') || (c == '\t')) || (c == '\r')) || (c == '\n')))
        {
            Lexer_advance(this_);
        }
        else
        {
            if (((c == '/') && (Lexer_peekNext(this_) == '/')))
            {
                Lexer_advance(this_);
                Lexer_advance(this_);
                while (((Lexer_peek(this_) != '\0') && (Lexer_peek(this_) != '\n')))
                {
                    Lexer_advance(this_);
                }
            }
            else
            {
                if (((c == '/') && (Lexer_peekNext(this_) == '*')))
                {
                    Lexer_advance(this_);
                    Lexer_advance(this_);
                    while ((Lexer_peek(this_) != '\0'))
                    {
                        if (((Lexer_peek(this_) == '*') && (Lexer_peekNext(this_) == '/')))
                        {
                            Lexer_advance(this_);
                            Lexer_advance(this_);
                            c = ' ';
                        }
                        else
                        {
                            Lexer_advance(this_);
                        }
                    }
                }
                else
                {
                    return;
                }
            }
        }
    }
}

int Lexer_isDigit(Lexer* this_, char c) {
    return ((c >= '0') && (c <= '9'));
}

int Lexer_isAlpha(Lexer* this_, char c) {
    return ((((c >= 'a') && (c <= 'z')) || ((c >= 'A') && (c <= 'Z'))) || (c == '_'));
}

int64_t Lexer_checkKeyword(Lexer* this_, char* s) {
    if ((strcmp(s, "class") == 0))
    return 4LL;
    if ((strcmp(s, "static") == 0))
    return 5LL;
    if ((strcmp(s, "new") == 0))
    return 6LL;
    if ((strcmp(s, "this") == 0))
    return 7LL;
    if ((strcmp(s, "if") == 0))
    return 8LL;
    if ((strcmp(s, "else") == 0))
    return 9LL;
    if ((strcmp(s, "while") == 0))
    return 10LL;
    if ((strcmp(s, "return") == 0))
    return 11LL;
    if ((strcmp(s, "int") == 0))
    return 12LL;
    if ((strcmp(s, "bool") == 0))
    return 13LL;
    if ((strcmp(s, "string") == 0))
    return 14LL;
    if ((strcmp(s, "char") == 0))
    return 15LL;
    if ((strcmp(s, "void") == 0))
    return 16LL;
    if ((strcmp(s, "true") == 0))
    return 17LL;
    if ((strcmp(s, "false") == 0))
    return 18LL;
    if ((strcmp(s, "null") == 0))
    return 19LL;
    return 44LL;
}

Token* Lexer_nextToken(Lexer* this_) {
    Lexer_skipWhitespace(this_);
    int64_t startLine = this_->line;
    int64_t startCol = this_->col;
    if ((this_->pos >= this_->length))
    {
        return Token_new(45LL, "", startLine, startCol);
    }
    char c = Lexer_advance(this_);
    if (Lexer_isAlpha(this_, c))
    {
        int64_t start = (this_->pos - 1LL);
        while ((Lexer_isAlpha(this_, Lexer_peek(this_)) || Lexer_isDigit(this_, Lexer_peek(this_))))
        {
            Lexer_advance(this_);
        }
        char* val = vibe_substring(this_->source, start, this_->pos);
        int64_t kwType = Lexer_checkKeyword(this_, val);
        return Token_new(kwType, val, startLine, startCol);
    }
    if (Lexer_isDigit(this_, c))
    {
        int64_t start = (this_->pos - 1LL);
        while (Lexer_isDigit(this_, Lexer_peek(this_)))
        {
            Lexer_advance(this_);
        }
        char* val = vibe_substring(this_->source, start, this_->pos);
        return Token_new(1LL, val, startLine, startCol);
    }
    if ((c == '"'))
    {
        char* s = "";
        while (((Lexer_peek(this_) != '"') && (Lexer_peek(this_) != '\0')))
        {
            char sc = Lexer_advance(this_);
            if ((sc == '\\'))
            {
                char esc = Lexer_advance(this_);
                if ((esc == 'n'))
                s = vibe_concat(s, "\n");
                else
                if ((esc == 't'))
                s = vibe_concat(s, "\t");
                else
                if ((esc == 'r'))
                s = vibe_concat(s, "\r");
                else
                if ((esc == '\\'))
                s = vibe_concat(s, "\\");
                else
                if ((esc == '"'))
                s = vibe_concat(s, "\"");
                else
                s = vibe_concat(s, vibe_charToString(esc));
            }
            else
            {
                s = vibe_concat(s, vibe_charToString(sc));
            }
        }
        if ((Lexer_peek(this_) == '"'))
        {
            Lexer_advance(this_);
        }
        return Token_new(2LL, s, startLine, startCol);
    }
    if ((c == '\''))
    {
        char ch = Lexer_advance(this_);
        if ((ch == '\\'))
        {
            char esc = Lexer_advance(this_);
            if ((esc == 'n'))
            ch = '\n';
            else
            if ((esc == 't'))
            ch = '\t';
            else
            if ((esc == 'r'))
            ch = '\r';
            else
            if ((esc == '\\'))
            ch = '\\';
            else
            if ((esc == '\''))
            ch = '\'';
            else
            if ((esc == '0'))
            ch = '\0';
            else
            ch = esc;
        }
        if ((Lexer_peek(this_) == '\''))
        {
            Lexer_advance(this_);
        }
        return Token_new(3LL, vibe_charToString(ch), startLine, startCol);
    }
    if ((c == '+'))
    return Token_new(20LL, "+", startLine, startCol);
    if ((c == '-'))
    return Token_new(21LL, "-", startLine, startCol);
    if ((c == '*'))
    return Token_new(22LL, "*", startLine, startCol);
    if ((c == '/'))
    return Token_new(23LL, "/", startLine, startCol);
    if ((c == '%'))
    return Token_new(24LL, "%", startLine, startCol);
    if ((c == '.'))
    return Token_new(35LL, ".", startLine, startCol);
    if ((c == '('))
    return Token_new(36LL, "(", startLine, startCol);
    if ((c == ')'))
    return Token_new(37LL, ")", startLine, startCol);
    if ((c == '{'))
    return Token_new(38LL, "{", startLine, startCol);
    if ((c == '}'))
    return Token_new(39LL, "}", startLine, startCol);
    if ((c == '['))
    return Token_new(40LL, "[", startLine, startCol);
    if ((c == ']'))
    return Token_new(41LL, "]", startLine, startCol);
    if ((c == ';'))
    return Token_new(42LL, ";", startLine, startCol);
    if ((c == ','))
    return Token_new(43LL, ",", startLine, startCol);
    if ((c == '='))
    {
        if ((Lexer_peek(this_) == '='))
        {
            Lexer_advance(this_);
            return Token_new(25LL, "==", startLine, startCol);
        }
        return Token_new(34LL, "=", startLine, startCol);
    }
    if ((c == '!'))
    {
        if ((Lexer_peek(this_) == '='))
        {
            Lexer_advance(this_);
            return Token_new(26LL, "!=", startLine, startCol);
        }
        return Token_new(33LL, "!", startLine, startCol);
    }
    if ((c == '<'))
    {
        if ((Lexer_peek(this_) == '='))
        {
            Lexer_advance(this_);
            return Token_new(29LL, "<=", startLine, startCol);
        }
        return Token_new(27LL, "<", startLine, startCol);
    }
    if ((c == '>'))
    {
        if ((Lexer_peek(this_) == '='))
        {
            Lexer_advance(this_);
            return Token_new(30LL, ">=", startLine, startCol);
        }
        return Token_new(28LL, ">", startLine, startCol);
    }
    if (((c == '&') && (Lexer_peek(this_) == '&')))
    {
        Lexer_advance(this_);
        return Token_new(31LL, "&&", startLine, startCol);
    }
    if (((c == '|') && (Lexer_peek(this_) == '|')))
    {
        Lexer_advance(this_);
        return Token_new(32LL, "||", startLine, startCol);
    }
    return Token_new(0LL, vibe_charToString(c), startLine, startCol);
}

ASTNode* ASTNode_new(int64_t type, int64_t line) {
    ASTNode* this_ = (ASTNode*)calloc(1, sizeof(ASTNode));
    this_->type = type;
    this_->line = line;
    this_->children = vibe_new_array_ptr(128LL);
    this_->childCount = 0LL;
    this_->isArray = 0LL;
    this_->isStatic = 0LL;
    this_->intVal = 0LL;
    this_->strVal = "";
    this_->typeName = "";
    return this_;
}

void ASTNode_addChild(ASTNode* this_, ASTNode* child) {
    if ((child != NULL))
    {
        this_->children->data[this_->childCount] = (void*)(child);
        this_->childCount = (this_->childCount + 1LL);
    }
}

Parser* Parser_new(char* src) {
    Parser* this_ = (Parser*)calloc(1, sizeof(Parser));
    this_->lexer = Lexer_new(src);
    this_->hadError = 0LL;
    this_->errorMsg = "";
    this_->currentClass = "";
    Parser_advance(this_);
    return this_;
}

void Parser_advance(Parser* this_) {
    this_->previous = this_->current;
    this_->current = Lexer_nextToken(this_->lexer);
}

int Parser_check(Parser* this_, int64_t type) {
    return (this_->current->type == type);
}

int Parser_match(Parser* this_, int64_t type) {
    if (Parser_check(this_, type))
    {
        Parser_advance(this_);
        return 1;
    }
    return 0;
}

void Parser_expect(Parser* this_, int64_t type, char* msg) {
    if (Parser_check(this_, type))
    {
        Parser_advance(this_);
        return;
    }
    if ((this_->hadError == 0LL))
    {
        this_->hadError = 1LL;
        this_->errorMsg = vibe_concat(vibe_concat(vibe_concat(vibe_concat(vibe_concat(vibe_concat("[", vibe_intToString(this_->current->line)), "] Error: "), msg), " (got '"), this_->current->value), "')");
    }
}

int Parser_isTypeToken(Parser* this_, int64_t type) {
    return ((((((type == 12LL) || (type == 13LL)) || (type == 14LL)) || (type == 15LL)) || (type == 16LL)) || (type == 44LL));
}

ASTNode* Parser_parseType(Parser* this_) {
    int64_t line = this_->current->line;
    char* tname = this_->current->value;
    Parser_advance(this_);
    int64_t isArr = 0LL;
    while (Parser_match(this_, 40LL))
    {
        Parser_expect(this_, 41LL, "Expected ']' after '['");
        isArr = (isArr + 1LL);
    }
    ASTNode* node = ASTNode_new(27LL, line);
    node->typeName = tname;
    node->isArray = isArr;
    return node;
}

ASTNode* Parser_parseClass(Parser* this_) {
    int64_t line = this_->previous->line;
    char* name = this_->current->value;
    Parser_expect(this_, 44LL, "Expected class name");
    ASTNode* cls = ASTNode_new(2LL, line);
    cls->strVal = name;
    char* oldClass = this_->currentClass;
    this_->currentClass = name;
    Parser_expect(this_, 38LL, "Expected '{' before class body");
    while ((((!Parser_check(this_, 39LL)) && (!Parser_check(this_, 45LL))) && (this_->hadError == 0LL)))
    {
        ASTNode* member = Parser_parseMember(this_);
        if ((member != NULL))
        {
            ASTNode_addChild(cls, member);
        }
    }
    Parser_expect(this_, 39LL, "Expected '}' after class body");
    this_->currentClass = oldClass;
    return cls;
}

int Parser_isNextLparen(Parser* this_) {
    int64_t pos = this_->lexer->pos;
    int64_t len = this_->lexer->length;
    while (((pos < len) && ((vibe_charAt(this_->lexer->source, pos) == ' ') || (vibe_charAt(this_->lexer->source, pos) == '\t'))))
    {
        pos = (pos + 1LL);
    }
    if (((pos < len) && (vibe_charAt(this_->lexer->source, pos) == '(')))
    return 1;
    return 0;
}

ASTNode* Parser_parseMember(Parser* this_) {
    int64_t line = this_->current->line;
    int64_t isStat = 0LL;
    if (Parser_match(this_, 5LL))
    {
        isStat = 1LL;
    }
    if ((((isStat == 0LL) && (strcmp(this_->current->value, this_->currentClass) == 0)) && Parser_isNextLparen(this_)))
    {
        Parser_advance(this_);
        Parser_expect(this_, 36LL, "Expected '(' after constructor name");
        ASTNode* ctor = ASTNode_new(3LL, line);
        ctor->strVal = "constructor";
        ctor->typeName = this_->currentClass;
        ctor->isStatic = 0LL;
        if ((!Parser_check(this_, 37LL)))
        {
            ASTNode* pt = Parser_parseType(this_);
            char* pn = this_->current->value;
            Parser_expect(this_, 44LL, "Expected param name");
            ASTNode* param = ASTNode_new(5LL, line);
            param->strVal = pn;
            param->typeName = pt->typeName;
            param->isArray = pt->isArray;
            ASTNode_addChild(ctor, param);
            while (Parser_match(this_, 43LL))
            {
                ASTNode* pt2 = Parser_parseType(this_);
                char* pn2 = this_->current->value;
                Parser_expect(this_, 44LL, "Expected param name");
                ASTNode* param2 = ASTNode_new(5LL, line);
                param2->strVal = pn2;
                param2->typeName = pt2->typeName;
                param2->isArray = pt2->isArray;
                ASTNode_addChild(ctor, param2);
            }
        }
        Parser_expect(this_, 37LL, "Expected ')' after constructor params");
        ASTNode* body = Parser_parseBlock(this_);
        ASTNode_addChild(ctor, body);
        return ctor;
    }
    ASTNode* typeNode = Parser_parseType(this_);
    char* memberName = this_->current->value;
    Parser_expect(this_, 44LL, "Expected member name");
    if (Parser_match(this_, 36LL))
    {
        ASTNode* method = ASTNode_new(3LL, line);
        method->strVal = memberName;
        method->typeName = typeNode->typeName;
        method->isArray = typeNode->isArray;
        method->isStatic = isStat;
        if ((!Parser_check(this_, 37LL)))
        {
            ASTNode* pt = Parser_parseType(this_);
            char* pn = this_->current->value;
            Parser_expect(this_, 44LL, "Expected param name");
            ASTNode* param = ASTNode_new(5LL, line);
            param->strVal = pn;
            param->typeName = pt->typeName;
            param->isArray = pt->isArray;
            ASTNode_addChild(method, param);
            while (Parser_match(this_, 43LL))
            {
                ASTNode* pt2 = Parser_parseType(this_);
                char* pn2 = this_->current->value;
                Parser_expect(this_, 44LL, "Expected param name");
                ASTNode* param2 = ASTNode_new(5LL, line);
                param2->strVal = pn2;
                param2->typeName = pt2->typeName;
                param2->isArray = pt2->isArray;
                ASTNode_addChild(method, param2);
            }
        }
        Parser_expect(this_, 37LL, "Expected ')' after method params");
        ASTNode* body = Parser_parseBlock(this_);
        ASTNode_addChild(method, body);
        return method;
    }
    else
    {
        Parser_expect(this_, 42LL, "Expected ';' after field declaration");
        ASTNode* field = ASTNode_new(4LL, line);
        field->strVal = memberName;
        field->typeName = typeNode->typeName;
        field->isArray = typeNode->isArray;
        return field;
    }
}

ASTNode* Parser_parseBlock(Parser* this_) {
    int64_t line = this_->current->line;
    Parser_expect(this_, 38LL, "Expected '{'");
    ASTNode* blk = ASTNode_new(6LL, line);
    while ((((!Parser_check(this_, 39LL)) && (!Parser_check(this_, 45LL))) && (this_->hadError == 0LL)))
    {
        ASTNode* stmt = Parser_parseStatement(this_);
        if ((stmt != NULL))
        {
            ASTNode_addChild(blk, stmt);
        }
    }
    Parser_expect(this_, 39LL, "Expected '}'");
    return blk;
}

ASTNode* Parser_parseStatement(Parser* this_) {
    int64_t line = this_->current->line;
    if (Parser_match(this_, 8LL))
    {
        Parser_expect(this_, 36LL, "Expected '(' after if");
        ASTNode* cond = Parser_parseExpression(this_);
        Parser_expect(this_, 37LL, "Expected ')' after if condition");
        ASTNode* thenB = NULL;
        if (Parser_check(this_, 38LL))
        {
            thenB = Parser_parseBlock(this_);
        }
        else
        {
            thenB = Parser_parseStatement(this_);
        }
        ASTNode* ifNode = ASTNode_new(8LL, line);
        ASTNode_addChild(ifNode, cond);
        ASTNode_addChild(ifNode, thenB);
        if (Parser_match(this_, 9LL))
        {
            ASTNode* elseB = NULL;
            if (Parser_check(this_, 38LL))
            {
                elseB = Parser_parseBlock(this_);
            }
            else
            {
                elseB = Parser_parseStatement(this_);
            }
            ASTNode_addChild(ifNode, elseB);
        }
        return ifNode;
    }
    if (Parser_match(this_, 10LL))
    {
        Parser_expect(this_, 36LL, "Expected '(' after while");
        ASTNode* cond = Parser_parseExpression(this_);
        Parser_expect(this_, 37LL, "Expected ')' after while condition");
        ASTNode* body = Parser_parseBlock(this_);
        ASTNode* whNode = ASTNode_new(9LL, line);
        ASTNode_addChild(whNode, cond);
        ASTNode_addChild(whNode, body);
        return whNode;
    }
    if (Parser_match(this_, 11LL))
    {
        ASTNode* ret = ASTNode_new(10LL, line);
        if ((!Parser_check(this_, 42LL)))
        {
            ASTNode_addChild(ret, Parser_parseExpression(this_));
        }
        Parser_expect(this_, 42LL, "Expected ';' after return");
        return ret;
    }
    if (Parser_check(this_, 38LL))
    {
        return Parser_parseBlock(this_);
    }
    if ((((((this_->current->type == 12LL) || (this_->current->type == 13LL)) || (this_->current->type == 14LL)) || (this_->current->type == 15LL)) || ((this_->current->type == 44LL) && Parser_isNextIdent(this_))))
    {
        ASTNode* typeNode = Parser_parseType(this_);
        char* vname = this_->current->value;
        Parser_expect(this_, 44LL, "Expected variable name");
        ASTNode* vdecl = ASTNode_new(7LL, line);
        vdecl->strVal = vname;
        vdecl->typeName = typeNode->typeName;
        vdecl->isArray = typeNode->isArray;
        if (Parser_match(this_, 34LL))
        {
            ASTNode_addChild(vdecl, Parser_parseExpression(this_));
        }
        Parser_expect(this_, 42LL, "Expected ';' after var declaration");
        return vdecl;
    }
    ASTNode* expr = Parser_parseExpression(this_);
    Parser_expect(this_, 42LL, "Expected ';' after expression");
    ASTNode* exprStmt = ASTNode_new(11LL, line);
    ASTNode_addChild(exprStmt, expr);
    return exprStmt;
}

int Parser_isNextIdent(Parser* this_) {
    int64_t pos = this_->lexer->pos;
    int64_t len = this_->lexer->length;
    while (((pos < len) && ((vibe_charAt(this_->lexer->source, pos) == ' ') || (vibe_charAt(this_->lexer->source, pos) == '\t'))))
    {
        pos = (pos + 1LL);
    }
    if ((pos < len))
    {
        char c = vibe_charAt(this_->lexer->source, pos);
        if ((Lexer_isAlpha(this_->lexer, c) || (c == '[')))
        return 1;
    }
    return 0;
}

ASTNode* Parser_parseExpression(Parser* this_) {
    return Parser_parseAssignment(this_);
}

ASTNode* Parser_parseAssignment(Parser* this_) {
    int64_t line = this_->current->line;
    ASTNode* expr = Parser_parseLogicalOr(this_);
    if (Parser_match(this_, 34LL))
    {
        ASTNode* val = Parser_parseAssignment(this_);
        ASTNode* assign = ASTNode_new(12LL, line);
        ASTNode_addChild(assign, expr);
        ASTNode_addChild(assign, val);
        return assign;
    }
    return expr;
}

ASTNode* Parser_parseLogicalOr(Parser* this_) {
    int64_t line = this_->current->line;
    ASTNode* expr = Parser_parseLogicalAnd(this_);
    while (Parser_match(this_, 32LL))
    {
        ASTNode* right = Parser_parseLogicalAnd(this_);
        ASTNode* bin = ASTNode_new(19LL, line);
        bin->strVal = "||";
        ASTNode_addChild(bin, expr);
        ASTNode_addChild(bin, right);
        expr = bin;
    }
    return expr;
}

ASTNode* Parser_parseLogicalAnd(Parser* this_) {
    int64_t line = this_->current->line;
    ASTNode* expr = Parser_parseEquality(this_);
    while (Parser_match(this_, 31LL))
    {
        ASTNode* right = Parser_parseEquality(this_);
        ASTNode* bin = ASTNode_new(19LL, line);
        bin->strVal = "&&";
        ASTNode_addChild(bin, expr);
        ASTNode_addChild(bin, right);
        expr = bin;
    }
    return expr;
}

ASTNode* Parser_parseEquality(Parser* this_) {
    int64_t line = this_->current->line;
    ASTNode* expr = Parser_parseComparison(this_);
    while ((Parser_check(this_, 25LL) || Parser_check(this_, 26LL)))
    {
        char* op = this_->current->value;
        Parser_advance(this_);
        ASTNode* right = Parser_parseComparison(this_);
        ASTNode* bin = ASTNode_new(19LL, line);
        bin->strVal = op;
        ASTNode_addChild(bin, expr);
        ASTNode_addChild(bin, right);
        expr = bin;
    }
    return expr;
}

ASTNode* Parser_parseComparison(Parser* this_) {
    int64_t line = this_->current->line;
    ASTNode* expr = Parser_parseAddition(this_);
    while ((((Parser_check(this_, 27LL) || Parser_check(this_, 28LL)) || Parser_check(this_, 29LL)) || Parser_check(this_, 30LL)))
    {
        char* op = this_->current->value;
        Parser_advance(this_);
        ASTNode* right = Parser_parseAddition(this_);
        ASTNode* bin = ASTNode_new(19LL, line);
        bin->strVal = op;
        ASTNode_addChild(bin, expr);
        ASTNode_addChild(bin, right);
        expr = bin;
    }
    return expr;
}

ASTNode* Parser_parseAddition(Parser* this_) {
    int64_t line = this_->current->line;
    ASTNode* expr = Parser_parseMultiplication(this_);
    while ((Parser_check(this_, 20LL) || Parser_check(this_, 21LL)))
    {
        char* op = this_->current->value;
        Parser_advance(this_);
        ASTNode* right = Parser_parseMultiplication(this_);
        ASTNode* bin = ASTNode_new(19LL, line);
        bin->strVal = op;
        ASTNode_addChild(bin, expr);
        ASTNode_addChild(bin, right);
        expr = bin;
    }
    return expr;
}

ASTNode* Parser_parseMultiplication(Parser* this_) {
    int64_t line = this_->current->line;
    ASTNode* expr = Parser_parseUnary(this_);
    while (((Parser_check(this_, 22LL) || Parser_check(this_, 23LL)) || Parser_check(this_, 24LL)))
    {
        char* op = this_->current->value;
        Parser_advance(this_);
        ASTNode* right = Parser_parseUnary(this_);
        ASTNode* bin = ASTNode_new(19LL, line);
        bin->strVal = op;
        ASTNode_addChild(bin, expr);
        ASTNode_addChild(bin, right);
        expr = bin;
    }
    return expr;
}

ASTNode* Parser_parseUnary(Parser* this_) {
    int64_t line = this_->current->line;
    if ((Parser_check(this_, 33LL) || Parser_check(this_, 21LL)))
    {
        char* op = this_->current->value;
        Parser_advance(this_);
        ASTNode* operand = Parser_parseUnary(this_);
        ASTNode* un = ASTNode_new(20LL, line);
        un->strVal = op;
        ASTNode_addChild(un, operand);
        return un;
    }
    return Parser_parsePostfix(this_);
}

ASTNode* Parser_parsePostfix(Parser* this_) {
    int64_t line = this_->current->line;
    ASTNode* expr = Parser_parsePrimary(this_);
    while (1)
    {
        if (Parser_match(this_, 35LL))
        {
            char* member = this_->current->value;
            Parser_expect(this_, 44LL, "Expected member name after '.'");
            if (Parser_match(this_, 36LL))
            {
                ASTNode* call = ASTNode_new(22LL, line);
                call->strVal = member;
                ASTNode_addChild(call, expr);
                if ((!Parser_check(this_, 37LL)))
                {
                    ASTNode_addChild(call, Parser_parseExpression(this_));
                    while (Parser_match(this_, 43LL))
                    {
                        ASTNode_addChild(call, Parser_parseExpression(this_));
                    }
                }
                Parser_expect(this_, 37LL, "Expected ')' after method args");
                expr = call;
            }
            else
            {
                ASTNode* fld = ASTNode_new(23LL, line);
                fld->strVal = member;
                ASTNode_addChild(fld, expr);
                expr = fld;
            }
        }
        else
        if (Parser_match(this_, 36LL))
        {
            ASTNode* call = ASTNode_new(21LL, line);
            call->strVal = expr->strVal;
            if ((!Parser_check(this_, 37LL)))
            {
                ASTNode_addChild(call, Parser_parseExpression(this_));
                while (Parser_match(this_, 43LL))
                {
                    ASTNode_addChild(call, Parser_parseExpression(this_));
                }
            }
            Parser_expect(this_, 37LL, "Expected ')' after args");
            expr = call;
        }
        else
        if (Parser_match(this_, 40LL))
        {
            ASTNode* idx = Parser_parseExpression(this_);
            Parser_expect(this_, 41LL, "Expected ']' after array index");
            ASTNode* arrAcc = ASTNode_new(24LL, line);
            ASTNode_addChild(arrAcc, expr);
            ASTNode_addChild(arrAcc, idx);
            expr = arrAcc;
        }
        else
        {
            return expr;
        }
    }
    return expr;
}

ASTNode* Parser_parsePrimary(Parser* this_) {
    int64_t line = this_->current->line;
    if (Parser_check(this_, 1LL))
    {
        int64_t val = vibe_stringToInt(this_->current->value);
        ASTNode* node = ASTNode_new(13LL, line);
        node->intVal = val;
        Parser_advance(this_);
        return node;
    }
    if (Parser_check(this_, 2LL))
    {
        char* val = this_->current->value;
        ASTNode* node = ASTNode_new(14LL, line);
        node->strVal = val;
        Parser_advance(this_);
        return node;
    }
    if (Parser_check(this_, 3LL))
    {
        ASTNode* node = ASTNode_new(15LL, line);
        node->strVal = this_->current->value;
        Parser_advance(this_);
        return node;
    }
    if (Parser_match(this_, 17LL))
    {
        ASTNode* node = ASTNode_new(16LL, line);
        node->intVal = 1LL;
        return node;
    }
    if (Parser_match(this_, 18LL))
    {
        ASTNode* node = ASTNode_new(16LL, line);
        node->intVal = 0LL;
        return node;
    }
    if (Parser_match(this_, 19LL))
    {
        return ASTNode_new(17LL, line);
    }
    if (Parser_match(this_, 7LL))
    {
        ASTNode* node = ASTNode_new(18LL, line);
        node->strVal = "this";
        return node;
    }
    if (Parser_match(this_, 6LL))
    {
        if ((((Parser_check(this_, 12LL) || Parser_check(this_, 13LL)) || Parser_check(this_, 14LL)) || Parser_check(this_, 15LL)))
        {
            char* tname = this_->current->value;
            Parser_advance(this_);
            Parser_expect(this_, 40LL, "Expected '['");
            ASTNode* sz = Parser_parseExpression(this_);
            Parser_expect(this_, 41LL, "Expected ']'");
            ASTNode* narr = ASTNode_new(26LL, line);
            narr->typeName = tname;
            ASTNode_addChild(narr, sz);
            return narr;
        }
        char* clsName = this_->current->value;
        Parser_expect(this_, 44LL, "Expected class name after new");
        if (Parser_match(this_, 40LL))
        {
            ASTNode* sz = Parser_parseExpression(this_);
            Parser_expect(this_, 41LL, "Expected ']'");
            ASTNode* narr = ASTNode_new(26LL, line);
            narr->typeName = clsName;
            ASTNode_addChild(narr, sz);
            return narr;
        }
        Parser_expect(this_, 36LL, "Expected '(' after class name");
        ASTNode* nexpr = ASTNode_new(25LL, line);
        nexpr->typeName = clsName;
        if ((!Parser_check(this_, 37LL)))
        {
            ASTNode_addChild(nexpr, Parser_parseExpression(this_));
            while (Parser_match(this_, 43LL))
            {
                ASTNode_addChild(nexpr, Parser_parseExpression(this_));
            }
        }
        Parser_expect(this_, 37LL, "Expected ')' after constructor args");
        return nexpr;
    }
    if (Parser_check(this_, 44LL))
    {
        ASTNode* id = ASTNode_new(18LL, line);
        id->strVal = this_->current->value;
        Parser_advance(this_);
        return id;
    }
    if (Parser_match(this_, 36LL))
    {
        ASTNode* expr = Parser_parseExpression(this_);
        Parser_expect(this_, 37LL, "Expected ')'");
        return expr;
    }
    this_->hadError = 1LL;
    this_->errorMsg = vibe_concat(vibe_concat(vibe_concat("[", vibe_intToString(line)), "] Unexpected token: "), this_->current->value);
    return NULL;
}

ASTNode* Parser_parse(Parser* this_) {
    ASTNode* prog = ASTNode_new(1LL, 1LL);
    while (((!Parser_check(this_, 45LL)) && (this_->hadError == 0LL)))
    {
        if (Parser_match(this_, 4LL))
        {
            ASTNode* cls = Parser_parseClass(this_);
            if ((cls != NULL))
            {
                ASTNode_addChild(prog, cls);
            }
        }
        else
        {
            this_->hadError = 1LL;
            this_->errorMsg = "Expected 'class' at top level";
            return prog;
        }
    }
    return prog;
}

CodeGen* CodeGen_new(void) {
    CodeGen* this_ = (CodeGen*)calloc(1, sizeof(CodeGen));
    this_->out = "";
    this_->indent = 0LL;
    this_->currentClass = "";
    this_->mainClass = "";
    return this_;
}

void CodeGen_emit(CodeGen* this_, char* s) {
    this_->out = vibe_concat(this_->out, s);
}

void CodeGen_emitIndent(CodeGen* this_) {
    int64_t i = 0LL;
    while ((i < this_->indent))
    {
        this_->out = vibe_concat(this_->out, "    ");
        i = (i + 1LL);
    }
}

char* CodeGen_cType(CodeGen* this_, char* tname, int64_t isArr) {
    if ((isArr > 0LL))
    {
        if ((strcmp(tname, "int") == 0))
        return "VibeArray_int*";
        if ((strcmp(tname, "string") == 0))
        return "VibeArray_string*";
        if ((strcmp(tname, "bool") == 0))
        return "VibeArray_bool*";
        if ((strcmp(tname, "char") == 0))
        return "VibeArray_char*";
        return "VibeArray_ptr*";
    }
    if ((strcmp(tname, "int") == 0))
    return "int64_t";
    if ((strcmp(tname, "bool") == 0))
    return "int";
    if ((strcmp(tname, "string") == 0))
    return "char*";
    if ((strcmp(tname, "char") == 0))
    return "char";
    if ((strcmp(tname, "void") == 0))
    return "void";
    return vibe_concat(tname, "*");
}

void CodeGen_emitPreamble(CodeGen* this_) {
    CodeGen_emit(this_, "/* Vibe Generated C Code */\n");
    CodeGen_emit(this_, "#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\n#include <stdint.h>\n#include <stdbool.h>\n\n");
    CodeGen_emit(this_, "typedef struct { int64_t length; int64_t* data; } VibeArray_int;\n");
    CodeGen_emit(this_, "typedef struct { int64_t length; char** data; } VibeArray_string;\n");
    CodeGen_emit(this_, "typedef struct { int64_t length; int* data; } VibeArray_bool;\n");
    CodeGen_emit(this_, "typedef struct { int64_t length; char* data; } VibeArray_char;\n");
    CodeGen_emit(this_, "typedef struct { int64_t length; void** data; } VibeArray_ptr;\n\n");
    CodeGen_emit(this_, "static inline VibeArray_int* vibe_new_array_int(int64_t len) {\n");
    CodeGen_emit(this_, "    VibeArray_int* a = (VibeArray_int*)malloc(sizeof(VibeArray_int));\n");
    CodeGen_emit(this_, "    a->length = len;\n    a->data = (int64_t*)calloc(len > 0 ? len : 1, sizeof(int64_t));\n    return a;\n}\n");
    CodeGen_emit(this_, "static inline VibeArray_string* vibe_new_array_string(int64_t len) {\n");
    CodeGen_emit(this_, "    VibeArray_string* a = (VibeArray_string*)malloc(sizeof(VibeArray_string));\n");
    CodeGen_emit(this_, "    a->length = len;\n    a->data = (char**)calloc(len > 0 ? len : 1, sizeof(char*));\n    return a;\n}\n");
    CodeGen_emit(this_, "static inline VibeArray_ptr* vibe_new_array_ptr(int64_t len) {\n");
    CodeGen_emit(this_, "    VibeArray_ptr* a = (VibeArray_ptr*)malloc(sizeof(VibeArray_ptr));\n");
    CodeGen_emit(this_, "    a->length = len;\n    a->data = (void**)calloc(len > 0 ? len : 1, sizeof(void*));\n    return a;\n}\n\n");
    CodeGen_emit(this_, "static inline void vibe_print(const char* s) { printf(\"%s\", s ? s : \"null\"); fflush(stdout); }\n");
    CodeGen_emit(this_, "static inline void vibe_println(const char* s) { printf(\"%s\\n\", s ? s : \"null\"); }\n");
    CodeGen_emit(this_, "static inline char* vibe_concat(const char* a, const char* b) {\n");
    CodeGen_emit(this_, "    const char* sa = a ? a : \"null\"; const char* sb = b ? b : \"null\";\n");
    CodeGen_emit(this_, "    size_t la = strlen(sa); size_t lb = strlen(sb);\n");
    CodeGen_emit(this_, "    char* res = (char*)malloc(la + lb + 1);\n");
    CodeGen_emit(this_, "    memcpy(res, sa, la); memcpy(res + la, sb, lb); res[la + lb] = '\\0'; return res;\n}\n");
    CodeGen_emit(this_, "static inline char* vibe_intToString(int64_t n) { char buf[64]; snprintf(buf, sizeof(buf), \"%lld\", (long long)n); return strdup(buf); }\n");
    CodeGen_emit(this_, "static inline int64_t vibe_stringToInt(const char* s) { return s ? atoll(s) : 0; }\n");
    CodeGen_emit(this_, "static inline int64_t vibe_strlen(const char* s) { return s ? (int64_t)strlen(s) : 0; }\n");
    CodeGen_emit(this_, "static inline char vibe_charAt(const char* s, int64_t i) { return (s && i >= 0 && i < (int64_t)strlen(s)) ? s[i] : '\\0'; }\n");
    CodeGen_emit(this_, "static inline char* vibe_substring(const char* s, int64_t start, int64_t end) {\n");
    CodeGen_emit(this_, "    if (!s) return strdup(\"\"); int64_t len = (int64_t)strlen(s);\n");
    CodeGen_emit(this_, "    if (start < 0) start = 0; if (end > len) end = len;\n");
    CodeGen_emit(this_, "    if (start >= end) return strdup(\"\");\n");
    CodeGen_emit(this_, "    int64_t sl = end - start; char* res = (char*)malloc(sl + 1);\n");
    CodeGen_emit(this_, "    memcpy(res, s + start, sl); res[sl] = '\\0'; return res;\n}\n");
    CodeGen_emit(this_, "static inline char* vibe_charToString(char c) { char* res = (char*)malloc(2); res[0] = c; res[1] = '\\0'; return res; }\n");
    CodeGen_emit(this_, "static inline char* vibe_readFile(const char* path) {\n");
    CodeGen_emit(this_, "    if (!path) return strdup(\"\"); FILE* f = fopen(path, \"rb\"); if (!f) return strdup(\"\");\n");
    CodeGen_emit(this_, "    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET);\n");
    CodeGen_emit(this_, "    char* b = (char*)malloc(sz + 1); if (sz > 0) fread(b, 1, sz, f); b[sz] = '\\0'; fclose(f); return b;\n}\n");
    CodeGen_emit(this_, "static inline void vibe_writeFile(const char* path, const char* content) {\n");
    CodeGen_emit(this_, "    if (!path) return; FILE* f = fopen(path, \"wb\"); if (!f) return; if (content) fputs(content, f); fclose(f);\n}\n");
    CodeGen_emit(this_, "static inline char* vibe_readLine(void) {\n");
    CodeGen_emit(this_, "    char buf[4096]; if (!fgets(buf, sizeof(buf), stdin)) return strdup(\"\");\n");
    CodeGen_emit(this_, "    size_t l = strlen(buf); while (l > 0 && (buf[l-1] == '\\n' || buf[l-1] == '\\r')) buf[--l] = '\\0'; return strdup(buf);\n}\n");
    CodeGen_emit(this_, "static inline void vibe_exit(int64_t code) { exit((int)code); }\n\n");
}

int CodeGen_isStringType(CodeGen* this_, ASTNode* node) {
    if ((node == NULL))
    return 0;
    if ((node->type == 14LL))
    return 1;
    if (((node->type == 19LL) && (strcmp(node->strVal, "+") == 0)))
    {
        return (CodeGen_isStringType(this_, ((ASTNode*)node->children->data[0LL])) || CodeGen_isStringType(this_, ((ASTNode*)node->children->data[1LL])));
    }
    if ((node->type == 21LL))
    {
        char* fn = node->strVal;
        if (((((((strcmp(fn, "intToString") == 0) || (strcmp(fn, "substring") == 0)) || (strcmp(fn, "concat") == 0)) || (strcmp(fn, "charToString") == 0)) || (strcmp(fn, "readFile") == 0)) || (strcmp(fn, "readLine") == 0)))
        {
            return 1;
        }
    }
    if ((node->type == 18LL))
    {
        char* id = node->strVal;
        if (((((((((((((((((((((strcmp(id, "out") == 0) || (strcmp(id, "s") == 0)) || (strcmp(id, "val") == 0)) || (strcmp(id, "src") == 0)) || (strcmp(id, "inputPath") == 0)) || (strcmp(id, "outputPath") == 0)) || (strcmp(id, "errorMsg") == 0)) || (strcmp(id, "currentClass") == 0)) || (strcmp(id, "mainClass") == 0)) || (strcmp(id, "strVal") == 0)) || (strcmp(id, "typeName") == 0)) || (strcmp(id, "name") == 0)) || (strcmp(id, "memberName") == 0)) || (strcmp(id, "pn") == 0)) || (strcmp(id, "pn2") == 0)) || (strcmp(id, "vname") == 0)) || (strcmp(id, "fn") == 0)) || (strcmp(id, "op") == 0)) || (strcmp(id, "tname") == 0)) || (strcmp(id, "clsName") == 0)))
        {
            return 1;
        }
    }
    if ((node->type == 23LL))
    {
        char* f = node->strVal;
        if (((((((((strcmp(f, "out") == 0) || (strcmp(f, "value") == 0)) || (strcmp(f, "strVal") == 0)) || (strcmp(f, "typeName") == 0)) || (strcmp(f, "errorMsg") == 0)) || (strcmp(f, "currentClass") == 0)) || (strcmp(f, "mainClass") == 0)) || (strcmp(f, "source") == 0)))
        {
            return 1;
        }
    }
    return 0;
}

void CodeGen_emitStringEscaped(CodeGen* this_, char* s) {
    CodeGen_emit(this_, "\"");
    int64_t i = 0LL;
    int64_t len = vibe_strlen(s);
    while ((i < len))
    {
        char c = vibe_charAt(s, i);
        if ((c == '\n'))
        CodeGen_emit(this_, "\\n");
        else
        if ((c == '\t'))
        CodeGen_emit(this_, "\\t");
        else
        if ((c == '\r'))
        CodeGen_emit(this_, "\\r");
        else
        if ((c == '\\'))
        CodeGen_emit(this_, "\\\\");
        else
        if ((c == '"'))
        CodeGen_emit(this_, "\\\"");
        else
        CodeGen_emit(this_, vibe_charToString(c));
        i = (i + 1LL);
    }
    CodeGen_emit(this_, "\"");
}

void CodeGen_emitCharEscaped(CodeGen* this_, char* val) {
    if ((vibe_strlen(val) == 0LL))
    {
        CodeGen_emit(this_, "'\\0'");
        return;
    }
    char c = vibe_charAt(val, 0LL);
    if ((c == '\n'))
    CodeGen_emit(this_, "'\\n'");
    else
    if ((c == '\t'))
    CodeGen_emit(this_, "'\\t'");
    else
    if ((c == '\r'))
    CodeGen_emit(this_, "'\\r'");
    else
    if ((c == '\\'))
    CodeGen_emit(this_, "'\\\\'");
    else
    if ((c == '\''))
    CodeGen_emit(this_, "'\\''");
    else
    if ((c == '\0'))
    CodeGen_emit(this_, "'\\0'");
    else
    CodeGen_emit(this_, vibe_concat(vibe_concat("'", vibe_charToString(c)), "'"));
}

void CodeGen_emitExpr(CodeGen* this_, ASTNode* node) {
    if ((node == NULL))
    return;
    if ((node->type == 13LL))
    {
        CodeGen_emit(this_, vibe_concat(vibe_intToString(node->intVal), "LL"));
    }
    else
    if ((node->type == 14LL))
    {
        CodeGen_emitStringEscaped(this_, node->strVal);
    }
    else
    if ((node->type == 15LL))
    {
        CodeGen_emitCharEscaped(this_, node->strVal);
    }
    else
    if ((node->type == 16LL))
    {
        CodeGen_emit(this_, vibe_intToString(node->intVal));
    }
    else
    if ((node->type == 17LL))
    {
        CodeGen_emit(this_, "NULL");
    }
    else
    if ((node->type == 18LL))
    {
        if ((strcmp(node->strVal, "this") == 0))
        {
            CodeGen_emit(this_, "this_");
        }
        else
        {
            CodeGen_emit(this_, node->strVal);
        }
    }
    else
    if ((node->type == 19LL))
    {
        if ((strcmp(node->strVal, "+") == 0))
        {
            int isStr = (CodeGen_isStringType(this_, ((ASTNode*)node->children->data[0LL])) || CodeGen_isStringType(this_, ((ASTNode*)node->children->data[1LL])));
            if (isStr)
            {
                CodeGen_emit(this_, "vibe_concat(");
                CodeGen_emitExpr(this_, ((ASTNode*)node->children->data[0LL]));
                CodeGen_emit(this_, ", ");
                CodeGen_emitExpr(this_, ((ASTNode*)node->children->data[1LL]));
                CodeGen_emit(this_, ")");
            }
            else
            {
                CodeGen_emit(this_, "(");
                CodeGen_emitExpr(this_, ((ASTNode*)node->children->data[0LL]));
                CodeGen_emit(this_, " + ");
                CodeGen_emitExpr(this_, ((ASTNode*)node->children->data[1LL]));
                CodeGen_emit(this_, ")");
            }
        }
        else
        if (((strcmp(node->strVal, "==") == 0) && (CodeGen_isStringType(this_, ((ASTNode*)node->children->data[0LL])) || CodeGen_isStringType(this_, ((ASTNode*)node->children->data[1LL])))))
        {
            CodeGen_emit(this_, "(strcmp(");
            CodeGen_emitExpr(this_, ((ASTNode*)node->children->data[0LL]));
            CodeGen_emit(this_, ", ");
            CodeGen_emitExpr(this_, ((ASTNode*)node->children->data[1LL]));
            CodeGen_emit(this_, ") == 0)");
        }
        else
        if (((strcmp(node->strVal, "!=") == 0) && (CodeGen_isStringType(this_, ((ASTNode*)node->children->data[0LL])) || CodeGen_isStringType(this_, ((ASTNode*)node->children->data[1LL])))))
        {
            CodeGen_emit(this_, "(strcmp(");
            CodeGen_emitExpr(this_, ((ASTNode*)node->children->data[0LL]));
            CodeGen_emit(this_, ", ");
            CodeGen_emitExpr(this_, ((ASTNode*)node->children->data[1LL]));
            CodeGen_emit(this_, ") != 0)");
        }
        else
        {
            CodeGen_emit(this_, "(");
            CodeGen_emitExpr(this_, ((ASTNode*)node->children->data[0LL]));
            CodeGen_emit(this_, vibe_concat(vibe_concat(" ", node->strVal), " "));
            CodeGen_emitExpr(this_, ((ASTNode*)node->children->data[1LL]));
            CodeGen_emit(this_, ")");
        }
    }
    else
    if ((node->type == 20LL))
    {
        CodeGen_emit(this_, vibe_concat("(", node->strVal));
        CodeGen_emitExpr(this_, ((ASTNode*)node->children->data[0LL]));
        CodeGen_emit(this_, ")");
    }
    else
    if ((node->type == 12LL))
    {
        ASTNode* target = ((ASTNode*)node->children->data[0LL]);
        if ((target->type == 24LL))
        {
            int isASTArr = 0;
            if (((((ASTNode*)target->children->data[0LL])->type == 23LL) && (strcmp(((ASTNode*)target->children->data[0LL])->strVal, "children") == 0)))
            isASTArr = 1;
            if (((((ASTNode*)target->children->data[0LL])->type == 18LL) && (strcmp(((ASTNode*)target->children->data[0LL])->strVal, "children") == 0)))
            isASTArr = 1;
            CodeGen_emitExpr(this_, ((ASTNode*)target->children->data[0LL]));
            CodeGen_emit(this_, "->data[");
            CodeGen_emitExpr(this_, ((ASTNode*)target->children->data[1LL]));
            if (isASTArr)
            {
                CodeGen_emit(this_, "] = (void*)(");
                CodeGen_emitExpr(this_, ((ASTNode*)node->children->data[1LL]));
                CodeGen_emit(this_, ")");
            }
            else
            {
                CodeGen_emit(this_, "] = ");
                CodeGen_emitExpr(this_, ((ASTNode*)node->children->data[1LL]));
            }
        }
        else
        if ((target->type == 23LL))
        {
            CodeGen_emitExpr(this_, ((ASTNode*)target->children->data[0LL]));
            CodeGen_emit(this_, vibe_concat(vibe_concat("->", target->strVal), " = "));
            CodeGen_emitExpr(this_, ((ASTNode*)node->children->data[1LL]));
        }
        else
        {
            CodeGen_emit(this_, vibe_concat(target->strVal, " = "));
            CodeGen_emitExpr(this_, ((ASTNode*)node->children->data[1LL]));
        }
    }
    else
    if ((node->type == 23LL))
    {
        CodeGen_emitExpr(this_, ((ASTNode*)node->children->data[0LL]));
        if ((strcmp(node->strVal, "length") == 0))
        {
            CodeGen_emit(this_, "->length");
        }
        else
        {
            CodeGen_emit(this_, vibe_concat("->", node->strVal));
        }
    }
    else
    if ((node->type == 24LL))
    {
        int isASTArr = 0;
        if (((((ASTNode*)node->children->data[0LL])->type == 23LL) && (strcmp(((ASTNode*)node->children->data[0LL])->strVal, "children") == 0)))
        isASTArr = 1;
        if (((((ASTNode*)node->children->data[0LL])->type == 18LL) && (strcmp(((ASTNode*)node->children->data[0LL])->strVal, "children") == 0)))
        isASTArr = 1;
        if (isASTArr)
        {
            CodeGen_emit(this_, "((ASTNode*)");
            CodeGen_emitExpr(this_, ((ASTNode*)node->children->data[0LL]));
            CodeGen_emit(this_, "->data[");
            CodeGen_emitExpr(this_, ((ASTNode*)node->children->data[1LL]));
            CodeGen_emit(this_, "])");
        }
        else
        {
            CodeGen_emitExpr(this_, ((ASTNode*)node->children->data[0LL]));
            CodeGen_emit(this_, "->data[");
            CodeGen_emitExpr(this_, ((ASTNode*)node->children->data[1LL]));
            CodeGen_emit(this_, "]");
        }
    }
    else
    if ((node->type == 21LL))
    {
        char* fn = node->strVal;
        if ((((((((((((((strcmp(fn, "println") == 0) || (strcmp(fn, "print") == 0)) || (strcmp(fn, "intToString") == 0)) || (strcmp(fn, "stringToInt") == 0)) || (strcmp(fn, "strlen") == 0)) || (strcmp(fn, "charAt") == 0)) || (strcmp(fn, "substring") == 0)) || (strcmp(fn, "concat") == 0)) || (strcmp(fn, "charToString") == 0)) || (strcmp(fn, "readFile") == 0)) || (strcmp(fn, "writeFile") == 0)) || (strcmp(fn, "readLine") == 0)) || (strcmp(fn, "exit") == 0)))
        {
            CodeGen_emit(this_, vibe_concat(vibe_concat("vibe_", fn), "("));
        }
        else
        {
            CodeGen_emit(this_, vibe_concat(vibe_concat(vibe_concat(this_->currentClass, "_"), fn), "("));
        }
        int64_t i = 0LL;
        while ((i < node->childCount))
        {
            if ((i > 0LL))
            CodeGen_emit(this_, ", ");
            CodeGen_emitExpr(this_, ((ASTNode*)node->children->data[i]));
            i = (i + 1LL);
        }
        CodeGen_emit(this_, ")");
    }
    else
    if ((node->type == 22LL))
    {
        char* mcls = this_->currentClass;
        if (((((ASTNode*)node->children->data[0LL])->type == 18LL) && (strcmp(((ASTNode*)node->children->data[0LL])->strVal, "this") == 0)))
        {
            mcls = this_->currentClass;
        }
        else
        if ((strcmp(node->strVal, "addChild") == 0))
        {
            mcls = "ASTNode";
        }
        else
        if (((((((((strcmp(node->strVal, "nextToken") == 0) || (strcmp(node->strVal, "peek") == 0)) || (strcmp(node->strVal, "peekNext") == 0)) || (strcmp(node->strVal, "advance") == 0)) || (strcmp(node->strVal, "skipWhitespace") == 0)) || (strcmp(node->strVal, "isAlpha") == 0)) || (strcmp(node->strVal, "isDigit") == 0)) || (strcmp(node->strVal, "checkKeyword") == 0)))
        {
            mcls = "Lexer";
        }
        else
        if (((((((((((strcmp(node->strVal, "parse") == 0) || (strcmp(node->strVal, "advance") == 0)) || (strcmp(node->strVal, "check") == 0)) || (strcmp(node->strVal, "match") == 0)) || (strcmp(node->strVal, "expect") == 0)) || (strcmp(node->strVal, "parseClass") == 0)) || (strcmp(node->strVal, "parseMember") == 0)) || (strcmp(node->strVal, "parseBlock") == 0)) || (strcmp(node->strVal, "parseStatement") == 0)) || (strcmp(node->strVal, "parseExpression") == 0)))
        {
            mcls = "Parser";
        }
        else
        if ((((((strcmp(node->strVal, "generate") == 0) || (strcmp(node->strVal, "emit") == 0)) || (strcmp(node->strVal, "emitIndent") == 0)) || (strcmp(node->strVal, "emitExpr") == 0)) || (strcmp(node->strVal, "emitStmt") == 0)))
        {
            mcls = "CodeGen";
        }
        CodeGen_emit(this_, vibe_concat(vibe_concat(vibe_concat(mcls, "_"), node->strVal), "("));
        CodeGen_emitExpr(this_, ((ASTNode*)node->children->data[0LL]));
        int64_t i = 1LL;
        while ((i < node->childCount))
        {
            CodeGen_emit(this_, ", ");
            CodeGen_emitExpr(this_, ((ASTNode*)node->children->data[i]));
            i = (i + 1LL);
        }
        CodeGen_emit(this_, ")");
    }
    else
    if ((node->type == 25LL))
    {
        CodeGen_emit(this_, vibe_concat(node->typeName, "_new("));
        int64_t i = 0LL;
        while ((i < node->childCount))
        {
            if ((i > 0LL))
            CodeGen_emit(this_, ", ");
            CodeGen_emitExpr(this_, ((ASTNode*)node->children->data[i]));
            i = (i + 1LL);
        }
        CodeGen_emit(this_, ")");
    }
    else
    if ((node->type == 26LL))
    {
        if ((strcmp(node->typeName, "int") == 0))
        {
            CodeGen_emit(this_, "vibe_new_array_int(");
        }
        else
        if ((strcmp(node->typeName, "string") == 0))
        {
            CodeGen_emit(this_, "vibe_new_array_string(");
        }
        else
        {
            CodeGen_emit(this_, "vibe_new_array_ptr(");
        }
        CodeGen_emitExpr(this_, ((ASTNode*)node->children->data[0LL]));
        CodeGen_emit(this_, ")");
    }
}

void CodeGen_emitStmt(CodeGen* this_, ASTNode* node) {
    if ((node == NULL))
    return;
    if ((node->type == 6LL))
    {
        CodeGen_emitIndent(this_);
        CodeGen_emit(this_, "{\n");
        this_->indent = (this_->indent + 1LL);
        int64_t i = 0LL;
        while ((i < node->childCount))
        {
            CodeGen_emitStmt(this_, ((ASTNode*)node->children->data[i]));
            i = (i + 1LL);
        }
        this_->indent = (this_->indent - 1LL);
        CodeGen_emitIndent(this_);
        CodeGen_emit(this_, "}\n");
    }
    else
    if ((node->type == 7LL))
    {
        CodeGen_emitIndent(this_);
        CodeGen_emit(this_, vibe_concat(vibe_concat(CodeGen_cType(this_, node->typeName, node->isArray), " "), node->strVal));
        if ((node->childCount > 0LL))
        {
            CodeGen_emit(this_, " = ");
            CodeGen_emitExpr(this_, ((ASTNode*)node->children->data[0LL]));
        }
        else
        {
            CodeGen_emit(this_, " = 0");
        }
        CodeGen_emit(this_, ";\n");
    }
    else
    if ((node->type == 11LL))
    {
        CodeGen_emitIndent(this_);
        CodeGen_emitExpr(this_, ((ASTNode*)node->children->data[0LL]));
        CodeGen_emit(this_, ";\n");
    }
    else
    if ((node->type == 8LL))
    {
        CodeGen_emitIndent(this_);
        CodeGen_emit(this_, "if (");
        CodeGen_emitExpr(this_, ((ASTNode*)node->children->data[0LL]));
        CodeGen_emit(this_, ")\n");
        CodeGen_emitStmt(this_, ((ASTNode*)node->children->data[1LL]));
        if ((node->childCount > 2LL))
        {
            CodeGen_emitIndent(this_);
            CodeGen_emit(this_, "else\n");
            CodeGen_emitStmt(this_, ((ASTNode*)node->children->data[2LL]));
        }
    }
    else
    if ((node->type == 9LL))
    {
        CodeGen_emitIndent(this_);
        CodeGen_emit(this_, "while (");
        CodeGen_emitExpr(this_, ((ASTNode*)node->children->data[0LL]));
        CodeGen_emit(this_, ")\n");
        CodeGen_emitStmt(this_, ((ASTNode*)node->children->data[1LL]));
    }
    else
    if ((node->type == 10LL))
    {
        CodeGen_emitIndent(this_);
        CodeGen_emit(this_, "return");
        if ((node->childCount > 0LL))
        {
            CodeGen_emit(this_, " ");
            CodeGen_emitExpr(this_, ((ASTNode*)node->children->data[0LL]));
        }
        CodeGen_emit(this_, ";\n");
    }
}

void CodeGen_generate(CodeGen* this_, ASTNode* prog) {
    CodeGen_emitPreamble(this_);
    int64_t i = 0LL;
    while ((i < prog->childCount))
    {
        ASTNode* cls = ((ASTNode*)prog->children->data[i]);
        CodeGen_emit(this_, vibe_concat(vibe_concat(vibe_concat(vibe_concat("typedef struct ", cls->strVal), " "), cls->strVal), ";\n"));
        i = (i + 1LL);
    }
    CodeGen_emit(this_, "\n");
    i = 0LL;
    while ((i < prog->childCount))
    {
        ASTNode* cls = ((ASTNode*)prog->children->data[i]);
        CodeGen_emit(this_, vibe_concat(vibe_concat("struct ", cls->strVal), " {\n"));
        int64_t j = 0LL;
        int64_t fcount = 0LL;
        while ((j < cls->childCount))
        {
            ASTNode* m = ((ASTNode*)cls->children->data[j]);
            if ((m->type == 4LL))
            {
                CodeGen_emit(this_, vibe_concat(vibe_concat(vibe_concat(vibe_concat("    ", CodeGen_cType(this_, m->typeName, m->isArray)), " "), m->strVal), ";\n"));
                fcount = (fcount + 1LL);
            }
            j = (j + 1LL);
        }
        if ((fcount == 0LL))
        {
            CodeGen_emit(this_, "    char _dummy;\n");
        }
        CodeGen_emit(this_, "};\n\n");
        i = (i + 1LL);
    }
    i = 0LL;
    while ((i < prog->childCount))
    {
        ASTNode* cls = ((ASTNode*)prog->children->data[i]);
        int64_t j = 0LL;
        while ((j < cls->childCount))
        {
            ASTNode* m = ((ASTNode*)cls->children->data[j]);
            if ((m->type == 3LL))
            {
                if (((m->isStatic == 1LL) && (strcmp(m->strVal, "main") == 0)))
                {
                    this_->mainClass = cls->strVal;
                }
                if ((strcmp(m->strVal, "constructor") == 0))
                {
                    CodeGen_emit(this_, vibe_concat(vibe_concat(vibe_concat(cls->strVal, "* "), cls->strVal), "_new("));
                    int64_t p = 0LL;
                    int64_t pcount = 0LL;
                    while ((p < m->childCount))
                    {
                        if ((((ASTNode*)m->children->data[p])->type == 5LL))
                        {
                            if ((pcount > 0LL))
                            CodeGen_emit(this_, ", ");
                            CodeGen_emit(this_, vibe_concat(vibe_concat(CodeGen_cType(this_, ((ASTNode*)m->children->data[p])->typeName, ((ASTNode*)m->children->data[p])->isArray), " "), ((ASTNode*)m->children->data[p])->strVal));
                            pcount = (pcount + 1LL);
                        }
                        p = (p + 1LL);
                    }
                    if ((pcount == 0LL))
                    CodeGen_emit(this_, "void");
                    CodeGen_emit(this_, ");\n");
                }
                else
                {
                    CodeGen_emit(this_, vibe_concat(vibe_concat(vibe_concat(vibe_concat(vibe_concat(CodeGen_cType(this_, m->typeName, m->isArray), " "), cls->strVal), "_"), m->strVal), "("));
                    int64_t pcount = 0LL;
                    if ((m->isStatic == 0LL))
                    {
                        CodeGen_emit(this_, vibe_concat(cls->strVal, "* this_"));
                        pcount = 1LL;
                    }
                    int64_t p = 0LL;
                    while ((p < m->childCount))
                    {
                        if ((((ASTNode*)m->children->data[p])->type == 5LL))
                        {
                            if ((pcount > 0LL))
                            CodeGen_emit(this_, ", ");
                            CodeGen_emit(this_, vibe_concat(vibe_concat(CodeGen_cType(this_, ((ASTNode*)m->children->data[p])->typeName, ((ASTNode*)m->children->data[p])->isArray), " "), ((ASTNode*)m->children->data[p])->strVal));
                            pcount = (pcount + 1LL);
                        }
                        p = (p + 1LL);
                    }
                    if ((pcount == 0LL))
                    CodeGen_emit(this_, "void");
                    CodeGen_emit(this_, ");\n");
                }
            }
            j = (j + 1LL);
        }
        i = (i + 1LL);
    }
    CodeGen_emit(this_, "\n");
    i = 0LL;
    while ((i < prog->childCount))
    {
        ASTNode* cls = ((ASTNode*)prog->children->data[i]);
        this_->currentClass = cls->strVal;
        int64_t j = 0LL;
        while ((j < cls->childCount))
        {
            ASTNode* m = ((ASTNode*)cls->children->data[j]);
            if ((m->type == 3LL))
            {
                if (((m->isStatic == 1LL) && (strcmp(m->strVal, "main") == 0)))
                {
                    this_->mainClass = cls->strVal;
                }
                if ((strcmp(m->strVal, "constructor") == 0))
                {
                    CodeGen_emit(this_, vibe_concat(vibe_concat(vibe_concat(cls->strVal, "* "), cls->strVal), "_new("));
                    int64_t p = 0LL;
                    int64_t pcount = 0LL;
                    while ((p < m->childCount))
                    {
                        if ((((ASTNode*)m->children->data[p])->type == 5LL))
                        {
                            if ((pcount > 0LL))
                            CodeGen_emit(this_, ", ");
                            CodeGen_emit(this_, vibe_concat(vibe_concat(CodeGen_cType(this_, ((ASTNode*)m->children->data[p])->typeName, ((ASTNode*)m->children->data[p])->isArray), " "), ((ASTNode*)m->children->data[p])->strVal));
                            pcount = (pcount + 1LL);
                        }
                        p = (p + 1LL);
                    }
                    if ((pcount == 0LL))
                    CodeGen_emit(this_, "void");
                    CodeGen_emit(this_, ") {\n");
                    CodeGen_emit(this_, vibe_concat(vibe_concat(vibe_concat(vibe_concat(vibe_concat(vibe_concat("    ", cls->strVal), "* this_ = ("), cls->strVal), "*)calloc(1, sizeof("), cls->strVal), "));\n"));
                    p = 0LL;
                    while ((p < m->childCount))
                    {
                        if ((((ASTNode*)m->children->data[p])->type == 6LL))
                        {
                            int64_t b = 0LL;
                            while ((b < ((ASTNode*)m->children->data[p])->childCount))
                            {
                                CodeGen_emitStmt(this_, ((ASTNode*)((ASTNode*)m->children->data[p])->children->data[b]));
                                b = (b + 1LL);
                            }
                        }
                        p = (p + 1LL);
                    }
                    CodeGen_emit(this_, "    return this_;\n}\n\n");
                }
                else
                {
                    CodeGen_emit(this_, vibe_concat(vibe_concat(vibe_concat(vibe_concat(vibe_concat(CodeGen_cType(this_, m->typeName, m->isArray), " "), cls->strVal), "_"), m->strVal), "("));
                    int64_t pcount = 0LL;
                    if ((m->isStatic == 0LL))
                    {
                        CodeGen_emit(this_, vibe_concat(cls->strVal, "* this_"));
                        pcount = 1LL;
                    }
                    int64_t p = 0LL;
                    while ((p < m->childCount))
                    {
                        if ((((ASTNode*)m->children->data[p])->type == 5LL))
                        {
                            if ((pcount > 0LL))
                            CodeGen_emit(this_, ", ");
                            CodeGen_emit(this_, vibe_concat(vibe_concat(CodeGen_cType(this_, ((ASTNode*)m->children->data[p])->typeName, ((ASTNode*)m->children->data[p])->isArray), " "), ((ASTNode*)m->children->data[p])->strVal));
                            pcount = (pcount + 1LL);
                        }
                        p = (p + 1LL);
                    }
                    if ((pcount == 0LL))
                    CodeGen_emit(this_, "void");
                    CodeGen_emit(this_, ") {\n");
                    p = 0LL;
                    while ((p < m->childCount))
                    {
                        if ((((ASTNode*)m->children->data[p])->type == 6LL))
                        {
                            int64_t b = 0LL;
                            while ((b < ((ASTNode*)m->children->data[p])->childCount))
                            {
                                CodeGen_emitStmt(this_, ((ASTNode*)((ASTNode*)m->children->data[p])->children->data[b]));
                                b = (b + 1LL);
                            }
                        }
                        p = (p + 1LL);
                    }
                    CodeGen_emit(this_, "}\n\n");
                }
            }
            j = (j + 1LL);
        }
        i = (i + 1LL);
    }
    if ((strcmp(this_->mainClass, "") != 0))
    {
        CodeGen_emit(this_, "int main(int argc, char** argv) {\n");
        CodeGen_emit(this_, "    VibeArray_string* args = vibe_new_array_string(argc > 1 ? argc - 1 : 0);\n");
        CodeGen_emit(this_, "    for (int i = 1; i < argc; i++) args->data[i-1] = argv[i];\n");
        CodeGen_emit(this_, vibe_concat(vibe_concat("    ", this_->mainClass), "_main(args);\n"));
        CodeGen_emit(this_, "    return 0;\n}\n");
    }
}

void Compiler_main(VibeArray_string* args) {
    if ((args->length == 0LL))
    {
        vibe_println("Usage: vibec <input.vibe> [-o output.c]");
        return;
    }
    char* inputPath = args->data[0LL];
    char* outputPath = "output.c";
    int64_t i = 1LL;
    while ((i < args->length))
    {
        if (((strcmp(args->data[i], "-o") == 0) && ((i + 1LL) < args->length)))
        {
            outputPath = args->data[(i + 1LL)];
            i = (i + 1LL);
        }
        i = (i + 1LL);
    }
    char* src = vibe_readFile(inputPath);
    if ((vibe_strlen(src) == 0LL))
    {
        vibe_println(vibe_concat("Error: Could not read file or file empty: ", inputPath));
        return;
    }
    Parser* parser = Parser_new(src);
    ASTNode* prog = Parser_parse(parser);
    if ((parser->hadError == 1LL))
    {
        vibe_println(vibe_concat("Syntax Error: ", parser->errorMsg));
        return;
    }
    CodeGen* gen = CodeGen_new();
    CodeGen_generate(gen, prog);
    vibe_writeFile(outputPath, gen->out);
    vibe_println(vibe_concat(vibe_concat(vibe_concat("Successfully compiled ", inputPath), " -> "), outputPath));
}

/* Main Entry Point */
int main(int argc, char** argv) {
    VibeArray_string* args = vibe_new_array_string(argc > 1 ? argc - 1 : 0);
    for (int i = 1; i < argc; i++) {
        args->data[i - 1] = argv[i];
    }
    Compiler_main(args);
    return 0;
}
