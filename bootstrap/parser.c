#define _POSIX_C_SOURCE 200809L
#include "parser.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void error_at(Parser* parser, Token* token, const char* message) {
    if (parser->had_error) return;
    parser->had_error = 1;
    snprintf(parser->error_msg, sizeof(parser->error_msg),
             "[%d:%d] Error at '%s': %s",
             token->line, token->col,
             token->value ? token->value : token_type_name(token->type),
             message);
}

static void advance(Parser* parser) {
    token_free(&parser->previous);
    parser->previous = parser->current;
    parser->current = lexer_next(&parser->lexer);
    if (parser->current.type == TOKEN_ERROR) {
        error_at(parser, &parser->current, parser->current.value);
    }
}

static int check(Parser* parser, TokenType type) {
    return parser->current.type == type;
}

static int match(Parser* parser, TokenType type) {
    if (!check(parser, type)) return 0;
    advance(parser);
    return 1;
}

static void expect(Parser* parser, TokenType type, const char* message) {
    if (parser->current.type == type) {
        advance(parser);
        return;
    }
    error_at(parser, &parser->current, message);
}

void parser_init(Parser* parser, char* source) {
    lexer_init(&parser->lexer, source);
    parser->had_error = 0;
    parser->error_msg[0] = '\0';
    parser->current_class_name = NULL;
    parser->previous.value = NULL;
    parser->current.value = NULL;
    advance(parser);
}

// Forward declarations of parsing functions
static ASTNode* parse_class(Parser* parser);
static ASTNode* parse_member(Parser* parser);
static ASTNode* parse_type(Parser* parser);
static ASTNode* parse_block(Parser* parser);
static ASTNode* parse_statement(Parser* parser);
static ASTNode* parse_var_decl(Parser* parser);
static ASTNode* parse_expression(Parser* parser);
static ASTNode* parse_assignment(Parser* parser);
static ASTNode* parse_logic_or(Parser* parser);
static ASTNode* parse_logic_and(Parser* parser);
static ASTNode* parse_equality(Parser* parser);
static ASTNode* parse_comparison(Parser* parser);
static ASTNode* parse_addition(Parser* parser);
static ASTNode* parse_multiplication(Parser* parser);
static ASTNode* parse_unary(Parser* parser);
static ASTNode* parse_postfix(Parser* parser);
static ASTNode* parse_primary(Parser* parser);

static int is_type_start(Parser* parser) {
    TokenType t = parser->current.type;
    if (t == TOKEN_INT || t == TOKEN_BOOL || t == TOKEN_STRING ||
        t == TOKEN_CHAR || t == TOKEN_VOID) {
        return 1;
    }
    if (t == TOKEN_IDENT) {
        Token peek = lexer_peek(&parser->lexer);
        int is_type = 0;
        if (peek.type == TOKEN_IDENT) {
            is_type = 1;
        } else if (peek.type == TOKEN_LBRACKET) {
            int pos = parser->lexer.pos;
            while (pos < parser->lexer.length &&
                   (parser->lexer.source[pos] == ' ' || parser->lexer.source[pos] == '\t' ||
                    parser->lexer.source[pos] == '\r' || parser->lexer.source[pos] == '\n')) {
                pos++;
            }
            if (pos < parser->lexer.length && parser->lexer.source[pos] == ']') {
                is_type = 1;
            }
        }
        token_free(&peek);
        return is_type;
    }
    return 0;
}

static ASTNode* parse_type(Parser* parser) {
    int line = parser->current.line;
    int col = parser->current.col;
    char* name = NULL;

    if (parser->current.type == TOKEN_INT ||
        parser->current.type == TOKEN_BOOL ||
        parser->current.type == TOKEN_STRING ||
        parser->current.type == TOKEN_CHAR ||
        parser->current.type == TOKEN_VOID ||
        parser->current.type == TOKEN_IDENT) {
        name = strdup(parser->current.value ? parser->current.value : token_type_name(parser->current.type));
        advance(parser);
    } else {
        error_at(parser, &parser->current, "Expected type name");
        return NULL;
    }

    int is_array = 0;
    while (match(parser, TOKEN_LBRACKET)) {
        expect(parser, TOKEN_RBRACKET, "Expected ']' after '[' in type");
        is_array++;
    }

    ASTNode* node = ast_new_type(name, is_array, line, col);
    free(name);
    return node;
}

static ASTNode* parse_class(Parser* parser) {
    int line = parser->previous.line;
    int col = parser->previous.col;

    if (!check(parser, TOKEN_IDENT)) {
        error_at(parser, &parser->current, "Expected class name");
        return NULL;
    }

    char* class_name = strdup(parser->current.value);
    advance(parser);

    ASTNode* class_node = ast_new(NODE_CLASS_DECL, line, col);
    class_node->string_value = class_name;

    char* old_class = parser->current_class_name;
    parser->current_class_name = class_name;

    if (match(parser, TOKEN_EXTENDS)) {
        if (check(parser, TOKEN_IDENT)) {
            class_node->type_name = strdup(parser->current.value);
            advance(parser);
        } else {
            error_at(parser, &parser->current, "Expected superclass name after 'extends'");
        }
    }

    expect(parser, TOKEN_LBRACE, "Expected '{' before class body");

    while (!check(parser, TOKEN_RBRACE) && !check(parser, TOKEN_EOF) && !parser->had_error) {
        ASTNode* member = parse_member(parser);
        if (member) {
            ast_add_child(class_node, member);
        }
    }

    expect(parser, TOKEN_RBRACE, "Expected '}' after class body");
    parser->current_class_name = old_class;
    return class_node;
}

static ASTNode* parse_member(Parser* parser) {
    int line = parser->current.line;
    int col = parser->current.col;

    int is_static = 0;
    if (match(parser, TOKEN_STATIC)) {
        is_static = 1;
    }

    // Check for constructor: ClassName(...) { ... }
    if (!is_static && parser->current_class_name &&
        check(parser, TOKEN_IDENT) &&
        strcmp(parser->current.value, parser->current_class_name) == 0) {
        Token peek = lexer_peek(&parser->lexer);
        if (peek.type == TOKEN_LPAREN) {
            token_free(&peek);
            // It's a constructor!
            advance(parser); // consume class name
            ASTNode* ctor = ast_new(NODE_METHOD_DECL, line, col);
            ctor->string_value = strdup("constructor");
            ctor->type_name = strdup(parser->current_class_name);
            ctor->is_static = 0;

            expect(parser, TOKEN_LPAREN, "Expected '(' after constructor name");
            if (!check(parser, TOKEN_RPAREN)) {
                do {
                    ASTNode* ptype = parse_type(parser);
                    if (!check(parser, TOKEN_IDENT)) {
                        error_at(parser, &parser->current, "Expected parameter name");
                        break;
                    }
                    ASTNode* param = ast_new(NODE_PARAM, parser->current.line, parser->current.col);
                    param->string_value = strdup(parser->current.value);
                    if (ptype) {
                        param->type_name = strdup(ptype->type_name);
                        param->is_array = ptype->is_array;
                        ast_free(ptype);
                    }
                    advance(parser);
                    ast_add_child(ctor, param);
                } while (match(parser, TOKEN_COMMA));
            }
            expect(parser, TOKEN_RPAREN, "Expected ')' after constructor parameters");

            ASTNode* body = parse_block(parser);
            ast_add_child(ctor, body);
            return ctor;
        }
        token_free(&peek);
    }

    ASTNode* type_node = parse_type(parser);
    if (!type_node) return NULL;

    if (!check(parser, TOKEN_IDENT)) {
        error_at(parser, &parser->current, "Expected member name");
        ast_free(type_node);
        return NULL;
    }

    char* name = strdup(parser->current.value);
    advance(parser);

    if (match(parser, TOKEN_LPAREN)) {
        // Method declaration
        ASTNode* method = ast_new(NODE_METHOD_DECL, line, col);
        method->string_value = name;
        method->type_name = strdup(type_node->type_name);
        method->is_array = type_node->is_array;
        method->is_static = is_static;
        ast_free(type_node);

        if (!check(parser, TOKEN_RPAREN)) {
            do {
                ASTNode* ptype = parse_type(parser);
                if (!check(parser, TOKEN_IDENT)) {
                    error_at(parser, &parser->current, "Expected parameter name");
                    break;
                }
                ASTNode* param = ast_new(NODE_PARAM, parser->current.line, parser->current.col);
                param->string_value = strdup(parser->current.value);
                if (ptype) {
                    param->type_name = strdup(ptype->type_name);
                    param->is_array = ptype->is_array;
                    ast_free(ptype);
                }
                advance(parser);
                ast_add_child(method, param);
            } while (match(parser, TOKEN_COMMA));
        }
        expect(parser, TOKEN_RPAREN, "Expected ')' after method parameters");

        ASTNode* body = parse_block(parser);
        ast_add_child(method, body);
        return method;
    } else {
        // Field declaration
        if (is_static) {
            error_at(parser, &parser->previous, "Static fields are not supported");
        }
        expect(parser, TOKEN_SEMICOLON, "Expected ';' after field declaration");
        ASTNode* field = ast_new(NODE_FIELD_DECL, line, col);
        field->string_value = name;
        field->type_name = strdup(type_node->type_name);
        field->is_array = type_node->is_array;
        ast_free(type_node);
        return field;
    }
}

static ASTNode* parse_block(Parser* parser) {
    int line = parser->current.line;
    int col = parser->current.col;

    expect(parser, TOKEN_LBRACE, "Expected '{' to start block");
    ASTNode* block = ast_new(NODE_BLOCK, line, col);

    while (!check(parser, TOKEN_RBRACE) && !check(parser, TOKEN_EOF) && !parser->had_error) {
        ASTNode* stmt = parse_statement(parser);
        if (stmt) {
            ast_add_child(block, stmt);
        }
    }

    expect(parser, TOKEN_RBRACE, "Expected '}' to end block");
    return block;
}

static ASTNode* parse_var_decl(Parser* parser) {
    int line = parser->current.line;
    int col = parser->current.col;

    ASTNode* type_node = parse_type(parser);
    if (!type_node) return NULL;

    if (!check(parser, TOKEN_IDENT)) {
        error_at(parser, &parser->current, "Expected variable name");
        ast_free(type_node);
        return NULL;
    }

    char* name = strdup(parser->current.value);
    advance(parser);

    ASTNode* var_decl = ast_new(NODE_VAR_DECL, line, col);
    var_decl->string_value = name;
    var_decl->type_name = strdup(type_node->type_name);
    var_decl->is_array = type_node->is_array;
    ast_free(type_node);

    if (match(parser, TOKEN_ASSIGN)) {
        ASTNode* init = parse_expression(parser);
        ast_add_child(var_decl, init);
    }

    return var_decl;
}

static ASTNode* parse_statement(Parser* parser) {
    int line = parser->current.line;
    int col = parser->current.col;

    if (match(parser, TOKEN_IF)) {
        expect(parser, TOKEN_LPAREN, "Expected '(' after 'if'");
        ASTNode* cond = parse_expression(parser);
        expect(parser, TOKEN_RPAREN, "Expected ')' after if condition");

        ASTNode* then_block = check(parser, TOKEN_LBRACE) ? parse_block(parser) : parse_statement(parser);
        ASTNode* else_block = NULL;

        if (match(parser, TOKEN_ELSE)) {
            if (check(parser, TOKEN_IF) || check(parser, TOKEN_LBRACE)) {
                else_block = check(parser, TOKEN_LBRACE) ? parse_block(parser) : parse_statement(parser);
            } else {
                else_block = parse_statement(parser);
            }
        }

        ASTNode* if_node = ast_new(NODE_IF_STMT, line, col);
        ast_add_child(if_node, cond);
        ast_add_child(if_node, then_block);
        if (else_block) {
            ast_add_child(if_node, else_block);
        }
        return if_node;
    }

    if (match(parser, TOKEN_WHILE)) {
        expect(parser, TOKEN_LPAREN, "Expected '(' after 'while'");
        ASTNode* cond = parse_expression(parser);
        expect(parser, TOKEN_RPAREN, "Expected ')' after while condition");

        ASTNode* body = parse_block(parser);
        ASTNode* while_node = ast_new(NODE_WHILE_STMT, line, col);
        ast_add_child(while_node, cond);
        ast_add_child(while_node, body);
        return while_node;
    }

    if (match(parser, TOKEN_FOR)) {
        expect(parser, TOKEN_LPAREN, "Expected '(' after 'for'");

        ASTNode* init = NULL;
        if (!check(parser, TOKEN_SEMICOLON)) {
            if (is_type_start(parser)) {
                init = parse_var_decl(parser);
            } else {
                init = parse_expression(parser);
            }
        }
        expect(parser, TOKEN_SEMICOLON, "Expected ';' after for init");

        ASTNode* cond = NULL;
        if (!check(parser, TOKEN_SEMICOLON)) {
            cond = parse_expression(parser);
        }
        expect(parser, TOKEN_SEMICOLON, "Expected ';' after for condition");

        ASTNode* update = NULL;
        if (!check(parser, TOKEN_RPAREN)) {
            update = parse_expression(parser);
        }
        expect(parser, TOKEN_RPAREN, "Expected ')' after for clauses");

        ASTNode* body = parse_block(parser);

        ASTNode* for_node = ast_new(NODE_FOR_STMT, line, col);
        ast_add_child(for_node, init);
        ast_add_child(for_node, cond);
        ast_add_child(for_node, update);
        ast_add_child(for_node, body);
        return for_node;
    }

    if (match(parser, TOKEN_RETURN)) {
        ASTNode* expr = NULL;
        if (!check(parser, TOKEN_SEMICOLON)) {
            expr = parse_expression(parser);
        }
        expect(parser, TOKEN_SEMICOLON, "Expected ';' after return");
        ASTNode* ret = ast_new(NODE_RETURN_STMT, line, col);
        if (expr) ast_add_child(ret, expr);
        return ret;
    }

    if (check(parser, TOKEN_LBRACE)) {
        return parse_block(parser);
    }

    // Check if it's a variable declaration:
    if (is_type_start(parser)) {
        ASTNode* vdecl = parse_var_decl(parser);
        expect(parser, TOKEN_SEMICOLON, "Expected ';' after variable declaration");
        return vdecl;
    }

    // Otherwise, expression statement (which includes assignments!)
    ASTNode* expr = parse_expression(parser);
    expect(parser, TOKEN_SEMICOLON, "Expected ';' after expression");
    ASTNode* expr_stmt = ast_new(NODE_EXPR_STMT, line, col);
    ast_add_child(expr_stmt, expr);
    return expr_stmt;
}

static ASTNode* parse_expression(Parser* parser) {
    return parse_assignment(parser);
}

static ASTNode* parse_assignment(Parser* parser) {
    int line = parser->current.line;
    int col = parser->current.col;

    ASTNode* expr = parse_logic_or(parser);

    if (match(parser, TOKEN_ASSIGN)) {
        ASTNode* value = parse_assignment(parser); // Right-associative
        ASTNode* assign = ast_new(NODE_ASSIGN_STMT, line, col);
        ast_add_child(assign, expr);
        ast_add_child(assign, value);
        return assign;
    }

    return expr;
}

static ASTNode* parse_logic_or(Parser* parser) {
    int line = parser->current.line;
    int col = parser->current.col;
    ASTNode* expr = parse_logic_and(parser);

    while (match(parser, TOKEN_OR)) {
        ASTNode* right = parse_logic_and(parser);
        expr = ast_new_binary("||", expr, right, line, col);
    }
    return expr;
}

static ASTNode* parse_logic_and(Parser* parser) {
    int line = parser->current.line;
    int col = parser->current.col;
    ASTNode* expr = parse_equality(parser);

    while (match(parser, TOKEN_AND)) {
        ASTNode* right = parse_equality(parser);
        expr = ast_new_binary("&&", expr, right, line, col);
    }
    return expr;
}

static ASTNode* parse_equality(Parser* parser) {
    int line = parser->current.line;
    int col = parser->current.col;
    ASTNode* expr = parse_comparison(parser);

    while (check(parser, TOKEN_EQ) || check(parser, TOKEN_NEQ)) {
        char* op = strdup(parser->current.value);
        advance(parser);
        ASTNode* right = parse_comparison(parser);
        expr = ast_new_binary(op, expr, right, line, col);
        free(op);
    }
    return expr;
}

static ASTNode* parse_comparison(Parser* parser) {
    int line = parser->current.line;
    int col = parser->current.col;
    ASTNode* expr = parse_addition(parser);

    while (check(parser, TOKEN_LT) || check(parser, TOKEN_GT) ||
           check(parser, TOKEN_LEQ) || check(parser, TOKEN_GEQ)) {
        char* op = strdup(parser->current.value);
        advance(parser);
        ASTNode* right = parse_addition(parser);
        expr = ast_new_binary(op, expr, right, line, col);
        free(op);
    }
    return expr;
}

static ASTNode* parse_addition(Parser* parser) {
    int line = parser->current.line;
    int col = parser->current.col;
    ASTNode* expr = parse_multiplication(parser);

    while (check(parser, TOKEN_PLUS) || check(parser, TOKEN_MINUS)) {
        char* op = strdup(parser->current.value);
        advance(parser);
        ASTNode* right = parse_multiplication(parser);
        expr = ast_new_binary(op, expr, right, line, col);
        free(op);
    }
    return expr;
}

static ASTNode* parse_multiplication(Parser* parser) {
    int line = parser->current.line;
    int col = parser->current.col;
    ASTNode* expr = parse_unary(parser);

    while (check(parser, TOKEN_STAR) || check(parser, TOKEN_SLASH) || check(parser, TOKEN_PERCENT)) {
        char* op = strdup(parser->current.value);
        advance(parser);
        ASTNode* right = parse_unary(parser);
        expr = ast_new_binary(op, expr, right, line, col);
        free(op);
    }
    return expr;
}

static ASTNode* parse_unary(Parser* parser) {
    int line = parser->current.line;
    int col = parser->current.col;

    if (check(parser, TOKEN_NOT) || check(parser, TOKEN_MINUS)) {
        char* op = strdup(parser->current.value);
        advance(parser);
        ASTNode* operand = parse_unary(parser);
        ASTNode* res = ast_new_unary(op, operand, line, col);
        free(op);
        return res;
    }

    return parse_postfix(parser);
}

static ASTNode* parse_postfix(Parser* parser) {
    int line = parser->current.line;
    int col = parser->current.col;
    ASTNode* expr = parse_primary(parser);

    while (1) {
        if (match(parser, TOKEN_DOT)) {
            // Member access or method call
            if (!check(parser, TOKEN_IDENT)) {
                error_at(parser, &parser->current, "Expected member name after '.'");
                break;
            }
            char* member_name = strdup(parser->current.value);
            advance(parser);

            if (match(parser, TOKEN_LPAREN)) {
                // Method call: expr.name(args)
                ASTNode* call = ast_new(NODE_METHOD_CALL, line, col);
                call->string_value = member_name;
                ast_add_child(call, expr); // child[0] is target object
                if (!check(parser, TOKEN_RPAREN)) {
                    do {
                        ast_add_child(call, parse_expression(parser));
                    } while (match(parser, TOKEN_COMMA));
                }
                expect(parser, TOKEN_RPAREN, "Expected ')' after method arguments");
                expr = call;
            } else {
                // Field access: expr.name
                ASTNode* field = ast_new(NODE_FIELD_ACCESS, line, col);
                field->string_value = member_name;
                ast_add_child(field, expr);
                expr = field;
            }
        } else if (match(parser, TOKEN_LPAREN)) {
            // Function call: expr(args) - usually expr is NODE_IDENT
            ASTNode* call = ast_new(NODE_CALL, line, col);
            if (expr->type == NODE_IDENT) {
                call->string_value = strdup(expr->string_value);
                ast_free(expr);
            } else {
                ast_add_child(call, expr);
            }
            if (!check(parser, TOKEN_RPAREN)) {
                do {
                    ast_add_child(call, parse_expression(parser));
                } while (match(parser, TOKEN_COMMA));
            }
            expect(parser, TOKEN_RPAREN, "Expected ')' after arguments");
            expr = call;
        } else if (match(parser, TOKEN_LBRACKET)) {
            // Array indexing: expr[idx]
            ASTNode* index = parse_expression(parser);
            expect(parser, TOKEN_RBRACKET, "Expected ']' after array index");
            ASTNode* access = ast_new(NODE_ARRAY_ACCESS, line, col);
            ast_add_child(access, expr);
            ast_add_child(access, index);
            expr = access;
        } else {
            break;
        }
    }

    return expr;
}

static ASTNode* parse_primary(Parser* parser) {
    int line = parser->current.line;
    int col = parser->current.col;

    if (check(parser, TOKEN_INT_LIT)) {
        int64_t val = atoll(parser->current.value);
        advance(parser);
        return ast_new_int_lit(val, line, col);
    }

    if (check(parser, TOKEN_STRING_LIT)) {
        char* val = parser->current.value;
        ASTNode* node = ast_new_string_lit(val, line, col);
        advance(parser);
        return node;
    }

    if (check(parser, TOKEN_CHAR_LIT)) {
        char val = parser->current.value[0];
        advance(parser);
        return ast_new_char_lit(val, line, col);
    }

    if (match(parser, TOKEN_TRUE)) {
        return ast_new_bool_lit(1, line, col);
    }

    if (match(parser, TOKEN_FALSE)) {
        return ast_new_bool_lit(0, line, col);
    }

    if (match(parser, TOKEN_NULL)) {
        return ast_new_null_lit(line, col);
    }

    if (match(parser, TOKEN_THIS)) {
        return ast_new_ident("this", line, col);
    }

    if (match(parser, TOKEN_NEW)) {
        // "new" IDENT "(" argList? ")"  or  "new" type "[" expression "]"
        if (check(parser, TOKEN_INT) || check(parser, TOKEN_BOOL) ||
            check(parser, TOKEN_STRING) || check(parser, TOKEN_CHAR)) {
            // Array creation of primitive type: new int[size]
            char* type_name = strdup(token_type_name(parser->current.type));
            advance(parser);
            expect(parser, TOKEN_LBRACKET, "Expected '[' after type in new array");
            ASTNode* size = parse_expression(parser);
            expect(parser, TOKEN_RBRACKET, "Expected ']' after array size");
            ASTNode* new_arr = ast_new(NODE_NEW_ARRAY, line, col);
            new_arr->type_name = type_name;
            ast_add_child(new_arr, size);
            return new_arr;
        }

        if (!check(parser, TOKEN_IDENT)) {
            error_at(parser, &parser->current, "Expected class or type name after 'new'");
            return NULL;
        }

        char* type_name = strdup(parser->current.value);
        advance(parser);

        if (match(parser, TOKEN_LBRACKET)) {
            // Array of object: new Point[size]
            ASTNode* size = parse_expression(parser);
            expect(parser, TOKEN_RBRACKET, "Expected ']' after array size");
            ASTNode* new_arr = ast_new(NODE_NEW_ARRAY, line, col);
            new_arr->type_name = type_name;
            ast_add_child(new_arr, size);
            return new_arr;
        }

        // Object creation: new Point(args...)
        expect(parser, TOKEN_LPAREN, "Expected '(' after class name in new expression");
        ASTNode* new_expr = ast_new(NODE_NEW_EXPR, line, col);
        new_expr->type_name = type_name;
        if (!check(parser, TOKEN_RPAREN)) {
            do {
                ast_add_child(new_expr, parse_expression(parser));
            } while (match(parser, TOKEN_COMMA));
        }
        expect(parser, TOKEN_RPAREN, "Expected ')' after constructor arguments");
        return new_expr;
    }

    if (check(parser, TOKEN_IDENT)) {
        char* name = parser->current.value;
        ASTNode* node = ast_new_ident(name, line, col);
        advance(parser);
        return node;
    }

    if (match(parser, TOKEN_LPAREN)) {
        ASTNode* expr = parse_expression(parser);
        expect(parser, TOKEN_RPAREN, "Expected ')' after parenthesized expression");
        return expr;
    }

    error_at(parser, &parser->current, "Expected expression");
    return NULL;
}

ASTNode* parser_parse(Parser* parser) {
    ASTNode* program = ast_new(NODE_PROGRAM, 1, 1);

    while (!check(parser, TOKEN_EOF) && !parser->had_error) {
        if (match(parser, TOKEN_CLASS)) {
            ASTNode* cls = parse_class(parser);
            if (cls) {
                ast_add_child(program, cls);
            }
        } else {
            error_at(parser, &parser->current, "Expected 'class' declaration at top level");
            break;
        }
    }

    return program;
}
