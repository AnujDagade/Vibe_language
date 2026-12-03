#define _POSIX_C_SOURCE 200809L
#include "lexer.h"
#include "ast.h"
#include "parser.h"
#include "codegen.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char* read_file(const char* path) {
    FILE* f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "Error: Could not open file '%s'\n", path);
        return NULL;
    }
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);

    char* buf = (char*)malloc(sz + 1);
    if (!buf) {
        fclose(f);
        return NULL;
    }
    if (sz > 0) {
        size_t read_bytes = fread(buf, 1, sz, f);
        (void)read_bytes;
    }
    buf[sz] = '\0';
    fclose(f);
    return buf;
}

int main(int argc, char** argv) {
    if (argc < 2) {
        printf("Usage: %s <input.vibe ...> [-o output.c]\n", argv[0]);
        return 1;
    }

    const char* output_path = "output.c";
    char* combined_source = NULL;
    size_t total_len = 0;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-o") == 0) {
            if (i + 1 < argc) {
                output_path = argv[++i];
            } else {
                fprintf(stderr, "Error: -o requires an argument\n");
                return 1;
            }
        } else {
            char* file_content = read_file(argv[i]);
            if (!file_content) {
                free(combined_source);
                return 1;
            }
            size_t file_len = strlen(file_content);
            combined_source = (char*)realloc(combined_source, total_len + file_len + 2);
            memcpy(combined_source + total_len, file_content, file_len);
            total_len += file_len;
            combined_source[total_len++] = '\n';
            combined_source[total_len] = '\0';
            free(file_content);
        }
    }

    if (!combined_source) {
        fprintf(stderr, "Error: No input files provided\n");
        return 1;
    }

    Parser parser;
    parser_init(&parser, combined_source);
    ASTNode* program = parser_parse(&parser);

    if (parser.had_error) {
        fprintf(stderr, "Syntax Error: %s\n", parser.error_msg);
        ast_free(program);
        free(combined_source);
        return 1;
    }

    FILE* out = fopen(output_path, "w");
    if (!out) {
        fprintf(stderr, "Error: Could not open output file '%s' for writing\n", output_path);
        ast_free(program);
        free(combined_source);
        return 1;
    }

    CodeGen gen;
    codegen_init(&gen, out);
    codegen_generate(&gen, program);

    fclose(out);
    ast_free(program);
    free(combined_source);

    return 0;
}
