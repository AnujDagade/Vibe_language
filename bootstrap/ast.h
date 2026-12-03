#ifndef VIBE_AST_H
#define VIBE_AST_H

#include "lexer.h"
#include <stdint.h>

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

typedef struct ASTNode {
    NodeType type;

    // Common fields
    char* string_value;        // identifier name, operator string, string literal
    int64_t int_value;         // integer literal, bool value (0/1), char value

    // Type info
    char* type_name;           // "int", "bool", "string", "void", class name, etc.
    int is_array;              // 1 if array type (e.g. int[])
    int is_static;             // 1 if static method

    // Children
    struct ASTNode** children;
    int child_count;
    int child_capacity;

    // Source location
    int line;
    int col;
} ASTNode;

ASTNode* ast_new(NodeType type, int line, int col);
void ast_add_child(ASTNode* parent, ASTNode* child);
void ast_free(ASTNode* node);

ASTNode* ast_new_int_lit(int64_t value, int line, int col);
ASTNode* ast_new_string_lit(const char* value, int line, int col);
ASTNode* ast_new_char_lit(char value, int line, int col);
ASTNode* ast_new_bool_lit(int value, int line, int col);
ASTNode* ast_new_null_lit(int line, int col);
ASTNode* ast_new_ident(const char* name, int line, int col);
ASTNode* ast_new_binary(const char* op, ASTNode* left, ASTNode* right, int line, int col);
ASTNode* ast_new_unary(const char* op, ASTNode* operand, int line, int col);
ASTNode* ast_new_type(const char* name, int is_array, int line, int col);

void ast_print(ASTNode* node, int indent);
const char* node_type_name(NodeType type);

#endif
