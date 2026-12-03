#define _POSIX_C_SOURCE 200809L
#include "ast.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

ASTNode* ast_new(NodeType type, int line, int col) {
    ASTNode* node = (ASTNode*)calloc(1, sizeof(ASTNode));
    node->type = type;
    node->line = line;
    node->col = col;
    node->child_capacity = 4;
    node->children = (ASTNode**)malloc(node->child_capacity * sizeof(ASTNode*));
    node->child_count = 0;
    return node;
}

void ast_add_child(ASTNode* parent, ASTNode* child) {
    if (!parent || !child) return;
    if (parent->child_count >= parent->child_capacity) {
        parent->child_capacity *= 2;
        parent->children = (ASTNode**)realloc(parent->children, parent->child_capacity * sizeof(ASTNode*));
    }
    parent->children[parent->child_count++] = child;
}

void ast_free(ASTNode* node) {
    if (!node) return;
    for (int i = 0; i < node->child_count; i++) {
        ast_free(node->children[i]);
    }
    free(node->children);
    if (node->string_value) free(node->string_value);
    if (node->type_name) free(node->type_name);
    free(node);
}

ASTNode* ast_new_int_lit(int64_t value, int line, int col) {
    ASTNode* node = ast_new(NODE_INT_LIT, line, col);
    node->int_value = value;
    return node;
}

ASTNode* ast_new_string_lit(const char* value, int line, int col) {
    ASTNode* node = ast_new(NODE_STRING_LIT, line, col);
    node->string_value = value ? strdup(value) : NULL;
    return node;
}

ASTNode* ast_new_char_lit(char value, int line, int col) {
    ASTNode* node = ast_new(NODE_CHAR_LIT, line, col);
    node->int_value = (unsigned char)value;
    return node;
}

ASTNode* ast_new_bool_lit(int value, int line, int col) {
    ASTNode* node = ast_new(NODE_BOOL_LIT, line, col);
    node->int_value = value ? 1 : 0;
    return node;
}

ASTNode* ast_new_null_lit(int line, int col) {
    return ast_new(NODE_NULL_LIT, line, col);
}

ASTNode* ast_new_ident(const char* name, int line, int col) {
    ASTNode* node = ast_new(NODE_IDENT, line, col);
    node->string_value = name ? strdup(name) : NULL;
    return node;
}

ASTNode* ast_new_binary(const char* op, ASTNode* left, ASTNode* right, int line, int col) {
    ASTNode* node = ast_new(NODE_BINARY, line, col);
    node->string_value = op ? strdup(op) : NULL;
    ast_add_child(node, left);
    ast_add_child(node, right);
    return node;
}

ASTNode* ast_new_unary(const char* op, ASTNode* operand, int line, int col) {
    ASTNode* node = ast_new(NODE_UNARY, line, col);
    node->string_value = op ? strdup(op) : NULL;
    ast_add_child(node, operand);
    return node;
}

ASTNode* ast_new_type(const char* name, int is_array, int line, int col) {
    ASTNode* node = ast_new(NODE_TYPE, line, col);
    node->type_name = name ? strdup(name) : NULL;
    node->is_array = is_array;
    return node;
}

const char* node_type_name(NodeType type) {
    switch (type) {
        case NODE_PROGRAM: return "PROGRAM";
        case NODE_CLASS_DECL: return "CLASS_DECL";
        case NODE_METHOD_DECL: return "METHOD_DECL";
        case NODE_FIELD_DECL: return "FIELD_DECL";
        case NODE_PARAM: return "PARAM";
        case NODE_BLOCK: return "BLOCK";
        case NODE_VAR_DECL: return "VAR_DECL";
        case NODE_IF_STMT: return "IF_STMT";
        case NODE_WHILE_STMT: return "WHILE_STMT";
        case NODE_FOR_STMT: return "FOR_STMT";
        case NODE_RETURN_STMT: return "RETURN_STMT";
        case NODE_EXPR_STMT: return "EXPR_STMT";
        case NODE_ASSIGN_STMT: return "ASSIGN_STMT";
        case NODE_INT_LIT: return "INT_LIT";
        case NODE_STRING_LIT: return "STRING_LIT";
        case NODE_CHAR_LIT: return "CHAR_LIT";
        case NODE_BOOL_LIT: return "BOOL_LIT";
        case NODE_NULL_LIT: return "NULL_LIT";
        case NODE_IDENT: return "IDENT";
        case NODE_BINARY: return "BINARY";
        case NODE_UNARY: return "UNARY";
        case NODE_CALL: return "CALL";
        case NODE_METHOD_CALL: return "METHOD_CALL";
        case NODE_FIELD_ACCESS: return "FIELD_ACCESS";
        case NODE_ARRAY_ACCESS: return "ARRAY_ACCESS";
        case NODE_NEW_EXPR: return "NEW_EXPR";
        case NODE_NEW_ARRAY: return "NEW_ARRAY";
        case NODE_CAST: return "CAST";
        case NODE_TYPE: return "TYPE";
        default: return "UNKNOWN";
    }
}

void ast_print(ASTNode* node, int indent) {
    if (!node) return;
    for (int i = 0; i < indent; i++) printf("  ");
    printf("%s", node_type_name(node->type));
    if (node->string_value) printf(" (%s)", node->string_value);
    if (node->type == NODE_INT_LIT) printf(" [%lld]", (long long)node->int_value);
    if (node->type == NODE_BOOL_LIT) printf(" [%s]", node->int_value ? "true" : "false");
    if (node->type == NODE_CHAR_LIT) printf(" ['%c']", (char)node->int_value);
    if (node->type_name) printf(" <type: %s%s>", node->type_name, node->is_array ? "[]" : "");
    if (node->is_static) printf(" [static]");
    printf("\n");
    for (int i = 0; i < node->child_count; i++) {
        ast_print(node->children[i], indent + 1);
    }
}
