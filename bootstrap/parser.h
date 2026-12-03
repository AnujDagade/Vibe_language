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
    char* current_class_name;
} Parser;

void parser_init(Parser* parser, char* source);
ASTNode* parser_parse(Parser* parser);

#endif
