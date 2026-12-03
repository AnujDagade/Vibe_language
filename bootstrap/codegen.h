#ifndef VIBE_CODEGEN_H
#define VIBE_CODEGEN_H

#include "ast.h"
#include <stdio.h>

typedef struct {
    FILE* out;
    int indent;
    char* current_class;
    char* main_class;
    int main_has_args;
    int temp_count;
} CodeGen;

void codegen_init(CodeGen* gen, FILE* out);
void codegen_generate(CodeGen* gen, ASTNode* program);

#endif
