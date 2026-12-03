#define _POSIX_C_SOURCE 200809L
#include "codegen.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Symbol tracking for code generation
typedef struct Symbol {
    char* name;
    char* type_name;
    int is_array;
    struct Symbol* next;
} Symbol;

typedef struct Scope {
    Symbol* head;
    struct Scope* parent;
} Scope;

static Scope* current_scope = NULL;

static void push_scope(void) {
    Scope* s = (Scope*)calloc(1, sizeof(Scope));
    s->parent = current_scope;
    current_scope = s;
}

static void pop_scope(void) {
    if (!current_scope) return;
    Scope* s = current_scope;
    current_scope = s->parent;
    Symbol* cur = s->head;
    while (cur) {
        Symbol* nxt = cur->next;
        free(cur->name);
        free(cur->type_name);
        free(cur);
        cur = nxt;
    }
    free(s);
}

static void add_symbol(const char* name, const char* type_name, int is_array) {
    if (!current_scope || !name) return;
    Symbol* sym = (Symbol*)calloc(1, sizeof(Symbol));
    sym->name = strdup(name);
    sym->type_name = type_name ? strdup(type_name) : strdup("int");
    sym->is_array = is_array;
    sym->next = current_scope->head;
    current_scope->head = sym;
}

static Symbol* lookup_symbol(const char* name) {
    Scope* s = current_scope;
    while (s) {
        Symbol* cur = s->head;
        while (cur) {
            if (strcmp(cur->name, name) == 0) return cur;
            cur = cur->next;
        }
        s = s->parent;
    }
    return NULL;
}

// Method registry
typedef struct MethodInfo {
    char* class_name;
    char* method_name;
    char* return_type;
    int return_is_array;
    int is_static;
    int is_constructor;
    int param_count;
    struct MethodInfo* next;
} MethodInfo;

static MethodInfo* method_registry = NULL;

static void register_method(const char* cls, const char* name, const char* ret_type, int ret_is_array, int is_static, int is_ctor, int param_count) {
    MethodInfo* m = (MethodInfo*)calloc(1, sizeof(MethodInfo));
    m->class_name = strdup(cls);
    m->method_name = strdup(name);
    m->return_type = ret_type ? strdup(ret_type) : strdup("void");
    m->return_is_array = ret_is_array;
    m->is_static = is_static;
    m->is_constructor = is_ctor;
    m->param_count = param_count;
    m->next = method_registry;
    method_registry = m;
}

static MethodInfo* find_method(const char* cls, const char* name) {
    MethodInfo* cur = method_registry;
    while (cur) {
        if (cls && cur->class_name && strcmp(cur->class_name, cls) == 0 &&
            cur->method_name && strcmp(cur->method_name, name) == 0) {
            return cur;
        }
        cur = cur->next;
    }
    return NULL;
}

static MethodInfo* find_method_any_class(const char* name) {
    MethodInfo* cur = method_registry;
    while (cur) {
        if (cur->method_name && strcmp(cur->method_name, name) == 0) {
            return cur;
        }
        cur = cur->next;
    }
    return NULL;
}

static int class_has_constructor(const char* cls) {
    MethodInfo* cur = method_registry;
    while (cur) {
        if (strcmp(cur->class_name, cls) == 0 && cur->is_constructor) {
            return 1;
        }
        cur = cur->next;
    }
    return 0;
}

// Class field registry
typedef struct FieldInfo {
    char* class_name;
    char* field_name;
    char* type_name;
    int is_array;
    struct FieldInfo* next;
} FieldInfo;

static FieldInfo* field_registry = NULL;

static void register_field(const char* cls, const char* name, const char* type_name, int is_array) {
    FieldInfo* f = (FieldInfo*)calloc(1, sizeof(FieldInfo));
    f->class_name = strdup(cls);
    f->field_name = strdup(name);
    f->type_name = strdup(type_name ? type_name : "int");
    f->is_array = is_array;
    f->next = field_registry;
    field_registry = f;
}

static FieldInfo* find_field(const char* cls, const char* name) {
    FieldInfo* cur = field_registry;
    while (cur) {
        if (cls && cur->class_name && strcmp(cur->class_name, cls) == 0 &&
            cur->field_name && strcmp(cur->field_name, name) == 0) {
            return cur;
        }
        cur = cur->next;
    }
    return NULL;
}

void codegen_init(CodeGen* gen, FILE* out) {
    gen->out = out;
    gen->indent = 0;
    gen->current_class = NULL;
    gen->main_class = NULL;
    gen->main_has_args = 0;
    gen->temp_count = 0;
}

static void emit_indent(CodeGen* gen) {
    for (int i = 0; i < gen->indent; i++) {
        fprintf(gen->out, "    ");
    }
}

// Type mapping to C type string
static const char* c_type_str(const char* type_name, int is_array) {
    if (is_array) {
        if (strcmp(type_name, "int") == 0) return "VibeArray_int*";
        if (strcmp(type_name, "string") == 0) return "VibeArray_string*";
        if (strcmp(type_name, "bool") == 0) return "VibeArray_bool*";
        if (strcmp(type_name, "char") == 0) return "VibeArray_char*";
        return "VibeArray_ptr*";
    }
    if (strcmp(type_name, "int") == 0) return "int64_t";
    if (strcmp(type_name, "bool") == 0) return "int";
    if (strcmp(type_name, "string") == 0) return "char*";
    if (strcmp(type_name, "char") == 0) return "char";
    if (strcmp(type_name, "void") == 0) return "void";
    static char buf[128];
    snprintf(buf, sizeof(buf), "%s*", type_name);
    return buf;
}

// Type inference on AST expression
static void infer_expr_type(CodeGen* gen, ASTNode* node, char** out_type, int* out_is_array) {
    *out_type = "int";
    *out_is_array = 0;
    if (!node) return;

    switch (node->type) {
        case NODE_INT_LIT:
            *out_type = "int";
            *out_is_array = 0;
            break;
        case NODE_STRING_LIT:
            *out_type = "string";
            *out_is_array = 0;
            break;
        case NODE_CHAR_LIT:
            *out_type = "char";
            *out_is_array = 0;
            break;
        case NODE_BOOL_LIT:
            *out_type = "bool";
            *out_is_array = 0;
            break;
        case NODE_NULL_LIT:
            *out_type = "null";
            *out_is_array = 0;
            break;
        case NODE_IDENT: {
            if (strcmp(node->string_value, "this") == 0) {
                *out_type = gen->current_class ? gen->current_class : "void";
                *out_is_array = 0;
                return;
            }
            Symbol* sym = lookup_symbol(node->string_value);
            if (sym) {
                *out_type = sym->type_name;
                *out_is_array = sym->is_array;
                return;
            }
            if (gen->current_class) {
                FieldInfo* f = find_field(gen->current_class, node->string_value);
                if (f) {
                    *out_type = f->type_name;
                    *out_is_array = f->is_array;
                    return;
                }
            }
            break;
        }
        case NODE_NEW_EXPR:
            *out_type = node->type_name;
            *out_is_array = 0;
            break;
        case NODE_NEW_ARRAY:
            *out_type = node->type_name;
            *out_is_array = 1;
            break;
        case NODE_ARRAY_ACCESS: {
            char* t = NULL;
            int arr = 0;
            infer_expr_type(gen, node->children[0], &t, &arr);
            *out_type = t;
            *out_is_array = arr > 0 ? arr - 1 : 0;
            break;
        }
        case NODE_FIELD_ACCESS: {
            char* t = NULL;
            int arr = 0;
            infer_expr_type(gen, node->children[0], &t, &arr);
            if (arr > 0 && strcmp(node->string_value, "length") == 0) {
                *out_type = "int";
                *out_is_array = 0;
                return;
            }
            FieldInfo* f = find_field(t, node->string_value);
            if (f) {
                *out_type = f->type_name;
                *out_is_array = f->is_array;
            }
            break;
        }
        case NODE_CALL: {
            const char* fn = node->string_value;
            if (strcmp(fn, "intToString") == 0 ||
                strcmp(fn, "charToString") == 0 ||
                strcmp(fn, "substring") == 0 ||
                strcmp(fn, "concat") == 0 ||
                strcmp(fn, "readFile") == 0 ||
                strcmp(fn, "readLine") == 0) {
                *out_type = "string";
                *out_is_array = 0;
                return;
            }
            if (strcmp(fn, "stringToInt") == 0 ||
                strcmp(fn, "strlen") == 0 ||
                strcmp(fn, "arrayLength") == 0) {
                *out_type = "int";
                *out_is_array = 0;
                return;
            }
            if (strcmp(fn, "charAt") == 0) {
                *out_type = "char";
                *out_is_array = 0;
                return;
            }
            if (strcmp(fn, "fileExists") == 0) {
                *out_type = "bool";
                *out_is_array = 0;
                return;
            }
            MethodInfo* m = find_method(gen->current_class, fn);
            if (!m) m = find_method_any_class(fn);
            if (m) {
                *out_type = m->return_type;
                *out_is_array = m->return_is_array;
                return;
            }
            break;
        }
        case NODE_METHOD_CALL: {
            char* t = NULL;
            int arr = 0;
            infer_expr_type(gen, node->children[0], &t, &arr);
            MethodInfo* m = find_method(t, node->string_value);
            if (!m) m = find_method_any_class(node->string_value);
            if (m) {
                *out_type = m->return_type;
                *out_is_array = m->return_is_array;
                return;
            }
            break;
        }
        case NODE_BINARY: {
            const char* op = node->string_value;
            if (strcmp(op, "+") == 0) {
                char* lt = NULL; int la = 0;
                char* rt = NULL; int ra = 0;
                infer_expr_type(gen, node->children[0], &lt, &la);
                infer_expr_type(gen, node->children[1], &rt, &ra);
                if ((lt && strcmp(lt, "string") == 0) || (rt && strcmp(rt, "string") == 0)) {
                    *out_type = "string";
                    *out_is_array = 0;
                    return;
                }
                *out_type = "int";
                *out_is_array = 0;
                return;
            }
            if (strcmp(op, "==") == 0 || strcmp(op, "!=") == 0 ||
                strcmp(op, "<") == 0 || strcmp(op, "<=") == 0 ||
                strcmp(op, ">") == 0 || strcmp(op, ">=") == 0 ||
                strcmp(op, "&&") == 0 || strcmp(op, "||") == 0) {
                *out_type = "bool";
                *out_is_array = 0;
                return;
            }
            *out_type = "int";
            *out_is_array = 0;
            break;
        }
        case NODE_UNARY: {
            if (strcmp(node->string_value, "!") == 0) {
                *out_type = "bool";
            } else {
                *out_type = "int";
            }
            *out_is_array = 0;
            break;
        }
        default:
            break;
    }
}

static void emit_expression(CodeGen* gen, ASTNode* node);
static void emit_statement(CodeGen* gen, ASTNode* node);

static void emit_string_escaped(FILE* out, const char* str) {
    fprintf(out, "\"");
    for (int i = 0; str[i] != '\0'; i++) {
        char c = str[i];
        if (c == '\n') fprintf(out, "\\n");
        else if (c == '\t') fprintf(out, "\\t");
        else if (c == '\r') fprintf(out, "\\r");
        else if (c == '\\') fprintf(out, "\\\\");
        else if (c == '"') fprintf(out, "\\\"");
        else fputc(c, out);
    }
    fprintf(out, "\"");
}

static void emit_expression(CodeGen* gen, ASTNode* node) {
    if (!node) return;

    switch (node->type) {
        case NODE_INT_LIT:
            fprintf(gen->out, "%lldLL", (long long)node->int_value);
            break;

        case NODE_STRING_LIT:
            emit_string_escaped(gen->out, node->string_value ? node->string_value : "");
            break;

        case NODE_CHAR_LIT: {
            char c = (char)node->int_value;
            if (c == '\n') fprintf(gen->out, "'\\n'");
            else if (c == '\t') fprintf(gen->out, "'\\t'");
            else if (c == '\r') fprintf(gen->out, "'\\r'");
            else if (c == '\\') fprintf(gen->out, "'\\\\'");
            else if (c == '\'') fprintf(gen->out, "'\\''");
            else if (c == '\0') fprintf(gen->out, "'\\0'");
            else fprintf(gen->out, "'%c'", c);
            break;
        }

        case NODE_BOOL_LIT:
            fprintf(gen->out, "%d", (int)node->int_value);
            break;

        case NODE_NULL_LIT:
            fprintf(gen->out, "NULL");
            break;

        case NODE_IDENT: {
            if (strcmp(node->string_value, "this") == 0) {
                fprintf(gen->out, "this_");
            } else {
                // If it's a field of the current class and not in local scope:
                if (gen->current_class && !lookup_symbol(node->string_value) &&
                    find_field(gen->current_class, node->string_value)) {
                    fprintf(gen->out, "this_->%s", node->string_value);
                } else {
                    fprintf(gen->out, "%s", node->string_value);
                }
            }
            break;
        }

        case NODE_UNARY:
            fprintf(gen->out, "(%s", node->string_value);
            emit_expression(gen, node->children[0]);
            fprintf(gen->out, ")");
            break;

        case NODE_BINARY: {
            char* lt = NULL; int la = 0;
            char* rt = NULL; int ra = 0;
            infer_expr_type(gen, node->children[0], &lt, &la);
            infer_expr_type(gen, node->children[1], &rt, &ra);
            int is_str_left = (lt && strcmp(lt, "string") == 0 && la == 0);
            int is_str_right = (rt && strcmp(rt, "string") == 0 && ra == 0);

            if (strcmp(node->string_value, "+") == 0 && (is_str_left || is_str_right)) {
                fprintf(gen->out, "vibe_concat(");
                emit_expression(gen, node->children[0]);
                fprintf(gen->out, ", ");
                emit_expression(gen, node->children[1]);
                fprintf(gen->out, ")");
            } else if (strcmp(node->string_value, "==") == 0 && (is_str_left || is_str_right)) {
                fprintf(gen->out, "(strcmp(");
                emit_expression(gen, node->children[0]);
                fprintf(gen->out, ", ");
                emit_expression(gen, node->children[1]);
                fprintf(gen->out, ") == 0)");
            } else if (strcmp(node->string_value, "!=") == 0 && (is_str_left || is_str_right)) {
                fprintf(gen->out, "(strcmp(");
                emit_expression(gen, node->children[0]);
                fprintf(gen->out, ", ");
                emit_expression(gen, node->children[1]);
                fprintf(gen->out, ") != 0)");
            } else {
                fprintf(gen->out, "(");
                emit_expression(gen, node->children[0]);
                fprintf(gen->out, " %s ", node->string_value);
                emit_expression(gen, node->children[1]);
                fprintf(gen->out, ")");
            }
            break;
        }

        case NODE_ASSIGN_STMT: {
            ASTNode* target = node->children[0];
            ASTNode* val = node->children[1];

            if (target->type == NODE_IDENT) {
                if (gen->current_class && !lookup_symbol(target->string_value) &&
                    find_field(gen->current_class, target->string_value)) {
                    fprintf(gen->out, "this_->%s = ", target->string_value);
                } else {
                    fprintf(gen->out, "%s = ", target->string_value);
                }
                emit_expression(gen, val);
            } else if (target->type == NODE_FIELD_ACCESS) {
                emit_expression(gen, target->children[0]);
                fprintf(gen->out, "->%s = ", target->string_value);
                emit_expression(gen, val);
            } else if (target->type == NODE_ARRAY_ACCESS) {
                // target->data[idx] = val
                char* elem_type = NULL;
                int elem_arr = 0;
                infer_expr_type(gen, target->children[0], &elem_type, &elem_arr);
                emit_expression(gen, target->children[0]);
                fprintf(gen->out, "->data[");
                emit_expression(gen, target->children[1]);
                fprintf(gen->out, "] = ");
                if (elem_arr == 1 && strcmp(elem_type, "int") != 0 &&
                    strcmp(elem_type, "string") != 0 && strcmp(elem_type, "bool") != 0 &&
                    strcmp(elem_type, "char") != 0) {
                    fprintf(gen->out, "(void*)(");
                    emit_expression(gen, val);
                    fprintf(gen->out, ")");
                } else {
                    emit_expression(gen, val);
                }
            }
            break;
        }

        case NODE_FIELD_ACCESS: {
            char* t = NULL; int arr = 0;
            infer_expr_type(gen, node->children[0], &t, &arr);
            if (arr > 0 && strcmp(node->string_value, "length") == 0) {
                emit_expression(gen, node->children[0]);
                fprintf(gen->out, "->length");
            } else {
                emit_expression(gen, node->children[0]);
                fprintf(gen->out, "->%s", node->string_value);
            }
            break;
        }

        case NODE_ARRAY_ACCESS: {
            char* t = NULL; int arr = 0;
            infer_expr_type(gen, node->children[0], &t, &arr);
            if (arr == 1 && strcmp(t, "int") != 0 && strcmp(t, "string") != 0 &&
                strcmp(t, "bool") != 0 && strcmp(t, "char") != 0) {
                fprintf(gen->out, "((%s*)", t);
                emit_expression(gen, node->children[0]);
                fprintf(gen->out, "->data[");
                emit_expression(gen, node->children[1]);
                fprintf(gen->out, "])");
            } else {
                emit_expression(gen, node->children[0]);
                fprintf(gen->out, "->data[");
                emit_expression(gen, node->children[1]);
                fprintf(gen->out, "]");
            }
            break;
        }

        case NODE_CALL: {
            const char* name = node->string_value;
            // Built-in functions
            if (strcmp(name, "print") == 0) {
                fprintf(gen->out, "vibe_print(");
                if (node->child_count > 0) emit_expression(gen, node->children[0]);
                fprintf(gen->out, ")");
            } else if (strcmp(name, "println") == 0) {
                fprintf(gen->out, "vibe_println(");
                if (node->child_count > 0) emit_expression(gen, node->children[0]);
                fprintf(gen->out, ")");
            } else if (strcmp(name, "intToString") == 0) {
                fprintf(gen->out, "vibe_intToString(");
                emit_expression(gen, node->children[0]);
                fprintf(gen->out, ")");
            } else if (strcmp(name, "stringToInt") == 0) {
                fprintf(gen->out, "vibe_stringToInt(");
                emit_expression(gen, node->children[0]);
                fprintf(gen->out, ")");
            } else if (strcmp(name, "strlen") == 0) {
                fprintf(gen->out, "vibe_strlen(");
                emit_expression(gen, node->children[0]);
                fprintf(gen->out, ")");
            } else if (strcmp(name, "charAt") == 0) {
                fprintf(gen->out, "vibe_charAt(");
                emit_expression(gen, node->children[0]);
                fprintf(gen->out, ", ");
                emit_expression(gen, node->children[1]);
                fprintf(gen->out, ")");
            } else if (strcmp(name, "substring") == 0) {
                fprintf(gen->out, "vibe_substring(");
                emit_expression(gen, node->children[0]);
                fprintf(gen->out, ", ");
                emit_expression(gen, node->children[1]);
                fprintf(gen->out, ", ");
                emit_expression(gen, node->children[2]);
                fprintf(gen->out, ")");
            } else if (strcmp(name, "concat") == 0) {
                fprintf(gen->out, "vibe_concat(");
                emit_expression(gen, node->children[0]);
                fprintf(gen->out, ", ");
                emit_expression(gen, node->children[1]);
                fprintf(gen->out, ")");
            } else if (strcmp(name, "charToString") == 0) {
                fprintf(gen->out, "vibe_charToString(");
                emit_expression(gen, node->children[0]);
                fprintf(gen->out, ")");
            } else if (strcmp(name, "readFile") == 0) {
                fprintf(gen->out, "vibe_readFile(");
                emit_expression(gen, node->children[0]);
                fprintf(gen->out, ")");
            } else if (strcmp(name, "writeFile") == 0) {
                fprintf(gen->out, "vibe_writeFile(");
                emit_expression(gen, node->children[0]);
                fprintf(gen->out, ", ");
                emit_expression(gen, node->children[1]);
                fprintf(gen->out, ")");
            } else if (strcmp(name, "appendFile") == 0) {
                fprintf(gen->out, "vibe_appendFile(");
                emit_expression(gen, node->children[0]);
                fprintf(gen->out, ", ");
                emit_expression(gen, node->children[1]);
                fprintf(gen->out, ")");
            } else if (strcmp(name, "readLine") == 0) {
                fprintf(gen->out, "vibe_readLine()");
            } else if (strcmp(name, "fileExists") == 0) {
                fprintf(gen->out, "vibe_fileExists(");
                emit_expression(gen, node->children[0]);
                fprintf(gen->out, ")");
            } else if (strcmp(name, "exit") == 0) {
                fprintf(gen->out, "vibe_exit(");
                emit_expression(gen, node->children[0]);
                fprintf(gen->out, ")");
            } else {
                // Method call on current class (either static or instance)
                MethodInfo* m = find_method(gen->current_class, name);
                if (!m) m = find_method_any_class(name);
                if (m) {
                    fprintf(gen->out, "%s_%s(", m->class_name, m->method_name);
                    int need_comma = 0;
                    if (!m->is_static) {
                        fprintf(gen->out, "this_");
                        need_comma = 1;
                    }
                    for (int i = 0; i < node->child_count; i++) {
                        if (need_comma) fprintf(gen->out, ", ");
                        emit_expression(gen, node->children[i]);
                        need_comma = 1;
                    }
                    fprintf(gen->out, ")");
                } else {
                    // Fallback direct call
                    fprintf(gen->out, "%s(", name);
                    for (int i = 0; i < node->child_count; i++) {
                        if (i > 0) fprintf(gen->out, ", ");
                        emit_expression(gen, node->children[i]);
                    }
                    fprintf(gen->out, ")");
                }
            }
            break;
        }

        case NODE_METHOD_CALL: {
            ASTNode* target = node->children[0];
            char* t = NULL; int arr = 0;
            infer_expr_type(gen, target, &t, &arr);

            // Check if target is a class name (static method call)
            if (target->type == NODE_IDENT) {
                MethodInfo* static_m = find_method(target->string_value, node->string_value);
                if (static_m && static_m->is_static) {
                    fprintf(gen->out, "%s_%s(", static_m->class_name, static_m->method_name);
                    for (int i = 1; i < node->child_count; i++) {
                        if (i > 1) fprintf(gen->out, ", ");
                        emit_expression(gen, node->children[i]);
                    }
                    fprintf(gen->out, ")");
                    break;
                }
            }

            MethodInfo* m = find_method(t, node->string_value);
            if (!m) m = find_method_any_class(node->string_value);
            const char* cls = m ? m->class_name : (t ? t : "Unknown");

            fprintf(gen->out, "%s_%s(", cls, node->string_value);
            emit_expression(gen, target);
            for (int i = 1; i < node->child_count; i++) {
                fprintf(gen->out, ", ");
                emit_expression(gen, node->children[i]);
            }
            fprintf(gen->out, ")");
            break;
        }

        case NODE_NEW_EXPR: {
            const char* cls = node->type_name;
            if (class_has_constructor(cls)) {
                fprintf(gen->out, "%s_new(", cls);
                for (int i = 0; i < node->child_count; i++) {
                    if (i > 0) fprintf(gen->out, ", ");
                    emit_expression(gen, node->children[i]);
                }
                fprintf(gen->out, ")");
            } else {
                fprintf(gen->out, "((%s*)calloc(1, sizeof(%s)))", cls, cls);
            }
            break;
        }

        case NODE_NEW_ARRAY: {
            const char* elem_type = node->type_name;
            if (strcmp(elem_type, "int") == 0) {
                fprintf(gen->out, "vibe_new_array_int(");
            } else if (strcmp(elem_type, "string") == 0) {
                fprintf(gen->out, "vibe_new_array_string(");
            } else if (strcmp(elem_type, "bool") == 0) {
                fprintf(gen->out, "vibe_new_array_bool(");
            } else if (strcmp(elem_type, "char") == 0) {
                fprintf(gen->out, "vibe_new_array_char(");
            } else {
                fprintf(gen->out, "vibe_new_array_ptr(");
            }
            emit_expression(gen, node->children[0]);
            fprintf(gen->out, ")");
            break;
        }

        default:
            break;
    }
}

static void emit_statement(CodeGen* gen, ASTNode* node) {
    if (!node) return;

    switch (node->type) {
        case NODE_BLOCK: {
            push_scope();
            emit_indent(gen);
            fprintf(gen->out, "{\n");
            gen->indent++;
            for (int i = 0; i < node->child_count; i++) {
                emit_statement(gen, node->children[i]);
            }
            gen->indent--;
            emit_indent(gen);
            fprintf(gen->out, "}\n");
            pop_scope();
            break;
        }

        case NODE_VAR_DECL: {
            add_symbol(node->string_value, node->type_name, node->is_array);
            emit_indent(gen);
            fprintf(gen->out, "%s %s", c_type_str(node->type_name, node->is_array), node->string_value);
            if (node->child_count > 0) {
                fprintf(gen->out, " = ");
                emit_expression(gen, node->children[0]);
            } else {
                if (node->is_array || strcmp(node->type_name, "string") == 0) {
                    fprintf(gen->out, " = NULL");
                } else {
                    fprintf(gen->out, " = 0");
                }
            }
            fprintf(gen->out, ";\n");
            break;
        }

        case NODE_EXPR_STMT:
            emit_indent(gen);
            emit_expression(gen, node->children[0]);
            fprintf(gen->out, ";\n");
            break;

        case NODE_IF_STMT: {
            emit_indent(gen);
            fprintf(gen->out, "if (");
            emit_expression(gen, node->children[0]);
            fprintf(gen->out, ")\n");
            emit_statement(gen, node->children[1]);
            if (node->child_count > 2 && node->children[2]) {
                emit_indent(gen);
                fprintf(gen->out, "else\n");
                emit_statement(gen, node->children[2]);
            }
            break;
        }

        case NODE_WHILE_STMT: {
            emit_indent(gen);
            fprintf(gen->out, "while (");
            emit_expression(gen, node->children[0]);
            fprintf(gen->out, ")\n");
            emit_statement(gen, node->children[1]);
            break;
        }

        case NODE_FOR_STMT: {
            push_scope();
            emit_indent(gen);
            fprintf(gen->out, "for (");
            if (node->children[0]) {
                ASTNode* init = node->children[0];
                if (init->type == NODE_VAR_DECL) {
                    add_symbol(init->string_value, init->type_name, init->is_array);
                    fprintf(gen->out, "%s %s = ", c_type_str(init->type_name, init->is_array), init->string_value);
                    if (init->child_count > 0) emit_expression(gen, init->children[0]);
                    else fprintf(gen->out, "0");
                } else {
                    emit_expression(gen, init);
                }
            }
            fprintf(gen->out, "; ");
            if (node->children[1]) {
                emit_expression(gen, node->children[1]);
            }
            fprintf(gen->out, "; ");
            if (node->children[2]) {
                emit_expression(gen, node->children[2]);
            }
            fprintf(gen->out, ")\n");
            emit_statement(gen, node->children[3]);
            pop_scope();
            break;
        }

        case NODE_RETURN_STMT:
            emit_indent(gen);
            fprintf(gen->out, "return");
            if (node->child_count > 0) {
                fprintf(gen->out, " ");
                emit_expression(gen, node->children[0]);
            }
            fprintf(gen->out, ";\n");
            break;

        default:
            break;
    }
}

static void emit_runtime_library(FILE* out) {
    fprintf(out,
        "/* --- Vibe Runtime Preamble --- */\n"
        "#include <stdio.h>\n"
        "#include <stdlib.h>\n"
        "#include <string.h>\n"
        "#include <stdint.h>\n"
        "#include <stdbool.h>\n"
        "\n"
        "/* Array Definitions */\n"
        "typedef struct { int64_t length; int64_t* data; } VibeArray_int;\n"
        "typedef struct { int64_t length; char** data; } VibeArray_string;\n"
        "typedef struct { int64_t length; int* data; } VibeArray_bool;\n"
        "typedef struct { int64_t length; char* data; } VibeArray_char;\n"
        "typedef struct { int64_t length; void** data; } VibeArray_ptr;\n"
        "\n"
        "static inline VibeArray_int* vibe_new_array_int(int64_t len) {\n"
        "    VibeArray_int* a = (VibeArray_int*)malloc(sizeof(VibeArray_int));\n"
        "    a->length = len;\n"
        "    a->data = (int64_t*)calloc(len > 0 ? len : 1, sizeof(int64_t));\n"
        "    return a;\n"
        "}\n"
        "static inline VibeArray_string* vibe_new_array_string(int64_t len) {\n"
        "    VibeArray_string* a = (VibeArray_string*)malloc(sizeof(VibeArray_string));\n"
        "    a->length = len;\n"
        "    a->data = (char**)calloc(len > 0 ? len : 1, sizeof(char*));\n"
        "    return a;\n"
        "}\n"
        "static inline VibeArray_bool* vibe_new_array_bool(int64_t len) {\n"
        "    VibeArray_bool* a = (VibeArray_bool*)malloc(sizeof(VibeArray_bool));\n"
        "    a->length = len;\n"
        "    a->data = (int*)calloc(len > 0 ? len : 1, sizeof(int));\n"
        "    return a;\n"
        "}\n"
        "static inline VibeArray_char* vibe_new_array_char(int64_t len) {\n"
        "    VibeArray_char* a = (VibeArray_char*)malloc(sizeof(VibeArray_char));\n"
        "    a->length = len;\n"
        "    a->data = (char*)calloc(len > 0 ? len : 1, sizeof(char));\n"
        "    return a;\n"
        "}\n"
        "static inline VibeArray_ptr* vibe_new_array_ptr(int64_t len) {\n"
        "    VibeArray_ptr* a = (VibeArray_ptr*)malloc(sizeof(VibeArray_ptr));\n"
        "    a->length = len;\n"
        "    a->data = (void**)calloc(len > 0 ? len : 1, sizeof(void*));\n"
        "    return a;\n"
        "}\n"
        "\n"
        "/* Runtime Functions */\n"
        "static inline void vibe_print(const char* s) {\n"
        "    printf(\"%%s\", s ? s : \"null\");\n"
        "    fflush(stdout);\n"
        "}\n"
        "static inline void vibe_println(const char* s) {\n"
        "    printf(\"%%s\\n\", s ? s : \"null\");\n"
        "}\n"
        "static inline char* vibe_concat(const char* a, const char* b) {\n"
        "    const char* sa = a ? a : \"null\";\n"
        "    const char* sb = b ? b : \"null\";\n"
        "    size_t la = strlen(sa);\n"
        "    size_t lb = strlen(sb);\n"
        "    char* res = (char*)malloc(la + lb + 1);\n"
        "    memcpy(res, sa, la);\n"
        "    memcpy(res + la, sb, lb);\n"
        "    res[la + lb] = '\\0';\n"
        "    return res;\n"
        "}\n"
        "static inline char* vibe_intToString(int64_t n) {\n"
        "    char buf[64];\n"
        "    snprintf(buf, sizeof(buf), \"%%lld\", (long long)n);\n"
        "    return strdup(buf);\n"
        "}\n"
        "static inline int64_t vibe_stringToInt(const char* s) {\n"
        "    return s ? atoll(s) : 0;\n"
        "}\n"
        "static inline int64_t vibe_strlen(const char* s) {\n"
        "    return s ? (int64_t)strlen(s) : 0;\n"
        "}\n"
        "static inline char vibe_charAt(const char* s, int64_t i) {\n"
        "    if (!s) return '\\0';\n"
        "    int64_t len = (int64_t)strlen(s);\n"
        "    if (i < 0 || i >= len) return '\\0';\n"
        "    return s[i];\n"
        "}\n"
        "static inline char* vibe_substring(const char* s, int64_t start, int64_t end) {\n"
        "    if (!s) return strdup(\"\");\n"
        "    int64_t len = (int64_t)strlen(s);\n"
        "    if (start < 0) start = 0;\n"
        "    if (end > len) end = len;\n"
        "    if (start >= end) return strdup(\"\");\n"
        "    int64_t sub_len = end - start;\n"
        "    char* res = (char*)malloc(sub_len + 1);\n"
        "    memcpy(res, s + start, sub_len);\n"
        "    res[sub_len] = '\\0';\n"
        "    return res;\n"
        "}\n"
        "static inline char* vibe_charToString(char c) {\n"
        "    char* res = (char*)malloc(2);\n"
        "    res[0] = c;\n"
        "    res[1] = '\\0';\n"
        "    return res;\n"
        "}\n"
        "static inline char* vibe_readFile(const char* path) {\n"
        "    if (!path) return strdup(\"\");\n"
        "    FILE* f = fopen(path, \"rb\");\n"
        "    if (!f) return strdup(\"\");\n"
        "    fseek(f, 0, SEEK_END);\n"
        "    long sz = ftell(f);\n"
        "    fseek(f, 0, SEEK_SET);\n"
        "    char* buf = (char*)malloc(sz + 1);\n"
        "    if (sz > 0) fread(buf, 1, sz, f);\n"
        "    buf[sz] = '\\0';\n"
        "    fclose(f);\n"
        "    return buf;\n"
        "}\n"
        "static inline void vibe_writeFile(const char* path, const char* content) {\n"
        "    if (!path) return;\n"
        "    FILE* f = fopen(path, \"wb\");\n"
        "    if (!f) return;\n"
        "    if (content) fputs(content, f);\n"
        "    fclose(f);\n"
        "}\n"
        "static inline void vibe_appendFile(const char* path, const char* content) {\n"
        "    if (!path) return;\n"
        "    FILE* f = fopen(path, \"ab\");\n"
        "    if (!f) return;\n"
        "    if (content) fputs(content, f);\n"
        "    fclose(f);\n"
        "}\n"
        "static inline char* vibe_readLine(void) {\n"
        "    char buf[4096];\n"
        "    if (!fgets(buf, sizeof(buf), stdin)) return strdup(\"\");\n"
        "    size_t l = strlen(buf);\n"
        "    while (l > 0 && (buf[l - 1] == '\\n' || buf[l - 1] == '\\r')) {\n"
        "        buf[--l] = '\\0';\n"
        "    }\n"
        "    return strdup(buf);\n"
        "}\n"
        "static inline int vibe_fileExists(const char* path) {\n"
        "    if (!path) return 0;\n"
        "    FILE* f = fopen(path, \"r\");\n"
        "    if (f) { fclose(f); return 1; }\n"
        "    return 0;\n"
        "}\n"
        "static inline void vibe_exit(int64_t code) {\n"
        "    exit((int)code);\n"
        "}\n"
        "/* --- End Runtime --- */\n\n"
    );
}

void codegen_generate(CodeGen* gen, ASTNode* program) {
    if (!program) return;

    // First pass: Register all classes, fields, methods
    for (int i = 0; i < program->child_count; i++) {
        ASTNode* cls = program->children[i];
        if (cls->type != NODE_CLASS_DECL) continue;
        const char* cls_name = cls->string_value;

        for (int j = 0; j < cls->child_count; j++) {
            ASTNode* member = cls->children[j];
            if (member->type == NODE_FIELD_DECL) {
                register_field(cls_name, member->string_value, member->type_name, member->is_array);
            } else if (member->type == NODE_METHOD_DECL) {
                int is_ctor = (strcmp(member->string_value, "constructor") == 0);
                int pcount = 0;
                for (int p = 0; p < member->child_count; p++) {
                    if (member->children[p]->type == NODE_PARAM) pcount++;
                }
                register_method(cls_name, member->string_value, member->type_name,
                                member->is_array, member->is_static, is_ctor, pcount);

                if (member->is_static && strcmp(member->string_value, "main") == 0) {
                    gen->main_class = strdup(cls_name);
                    gen->main_has_args = (pcount > 0);
                }
            }
        }
    }

    emit_runtime_library(gen->out);

    // Forward declare structs
    fprintf(gen->out, "/* Forward Declarations of Classes */\n");
    for (int i = 0; i < program->child_count; i++) {
        ASTNode* cls = program->children[i];
        if (cls->type == NODE_CLASS_DECL) {
            fprintf(gen->out, "typedef struct %s %s;\n", cls->string_value, cls->string_value);
        }
    }
    fprintf(gen->out, "\n");

    // Full struct definitions
    fprintf(gen->out, "/* Class Struct Definitions */\n");
    for (int i = 0; i < program->child_count; i++) {
        ASTNode* cls = program->children[i];
        if (cls->type != NODE_CLASS_DECL) continue;

        fprintf(gen->out, "struct %s {\n", cls->string_value);
        int field_count = 0;
        for (int j = 0; j < cls->child_count; j++) {
            ASTNode* member = cls->children[j];
            if (member->type == NODE_FIELD_DECL) {
                field_count++;
                fprintf(gen->out, "    %s %s;\n",
                        c_type_str(member->type_name, member->is_array),
                        member->string_value);
            }
        }
        if (field_count == 0) {
            fprintf(gen->out, "    char _dummy;\n");
        }
        fprintf(gen->out, "};\n\n");
    }

    // Function prototypes
    fprintf(gen->out, "/* Method Prototypes */\n");
    for (int i = 0; i < program->child_count; i++) {
        ASTNode* cls = program->children[i];
        if (cls->type != NODE_CLASS_DECL) continue;
        const char* cls_name = cls->string_value;

        for (int j = 0; j < cls->child_count; j++) {
            ASTNode* member = cls->children[j];
            if (member->type != NODE_METHOD_DECL) continue;

            int is_ctor = (strcmp(member->string_value, "constructor") == 0);
            if (is_ctor) {
                fprintf(gen->out, "%s* %s_new(", cls_name, cls_name);
                int pcount = 0;
                for (int p = 0; p < member->child_count; p++) {
                    ASTNode* ch = member->children[p];
                    if (ch->type == NODE_PARAM) {
                        if (pcount > 0) fprintf(gen->out, ", ");
                        fprintf(gen->out, "%s %s", c_type_str(ch->type_name, ch->is_array), ch->string_value);
                        pcount++;
                    }
                }
                if (pcount == 0) fprintf(gen->out, "void");
                fprintf(gen->out, ");\n");
            } else {
                fprintf(gen->out, "%s %s_%s(",
                        c_type_str(member->type_name, member->is_array),
                        cls_name, member->string_value);
                int pcount = 0;
                if (!member->is_static) {
                    fprintf(gen->out, "%s* this_", cls_name);
                    pcount++;
                }
                for (int p = 0; p < member->child_count; p++) {
                    ASTNode* ch = member->children[p];
                    if (ch->type == NODE_PARAM) {
                        if (pcount > 0) fprintf(gen->out, ", ");
                        fprintf(gen->out, "%s %s", c_type_str(ch->type_name, ch->is_array), ch->string_value);
                        pcount++;
                    }
                }
                if (pcount == 0) fprintf(gen->out, "void");
                fprintf(gen->out, ");\n");
            }
        }
    }
    fprintf(gen->out, "\n");

    // Method implementations
    fprintf(gen->out, "/* Method Implementations */\n");
    for (int i = 0; i < program->child_count; i++) {
        ASTNode* cls = program->children[i];
        if (cls->type != NODE_CLASS_DECL) continue;
        gen->current_class = cls->string_value;

        for (int j = 0; j < cls->child_count; j++) {
            ASTNode* member = cls->children[j];
            if (member->type != NODE_METHOD_DECL) continue;

            int is_ctor = (strcmp(member->string_value, "constructor") == 0);
            push_scope();

            if (is_ctor) {
                fprintf(gen->out, "%s* %s_new(", gen->current_class, gen->current_class);
                int pcount = 0;
                for (int p = 0; p < member->child_count; p++) {
                    ASTNode* ch = member->children[p];
                    if (ch->type == NODE_PARAM) {
                        if (pcount > 0) fprintf(gen->out, ", ");
                        add_symbol(ch->string_value, ch->type_name, ch->is_array);
                        fprintf(gen->out, "%s %s", c_type_str(ch->type_name, ch->is_array), ch->string_value);
                        pcount++;
                    }
                }
                if (pcount == 0) fprintf(gen->out, "void");
                fprintf(gen->out, ") {\n");

                gen->indent = 1;
                emit_indent(gen);
                fprintf(gen->out, "%s* this_ = (%s*)calloc(1, sizeof(%s));\n",
                        gen->current_class, gen->current_class, gen->current_class);

                // Body statements
                for (int p = 0; p < member->child_count; p++) {
                    ASTNode* ch = member->children[p];
                    if (ch->type == NODE_BLOCK) {
                        for (int b = 0; b < ch->child_count; b++) {
                            emit_statement(gen, ch->children[b]);
                        }
                    }
                }

                emit_indent(gen);
                fprintf(gen->out, "return this_;\n");
                fprintf(gen->out, "}\n\n");
            } else {
                fprintf(gen->out, "%s %s_%s(",
                        c_type_str(member->type_name, member->is_array),
                        gen->current_class, member->string_value);
                int pcount = 0;
                if (!member->is_static) {
                    fprintf(gen->out, "%s* this_", gen->current_class);
                    pcount++;
                }
                for (int p = 0; p < member->child_count; p++) {
                    ASTNode* ch = member->children[p];
                    if (ch->type == NODE_PARAM) {
                        if (pcount > 0) fprintf(gen->out, ", ");
                        add_symbol(ch->string_value, ch->type_name, ch->is_array);
                        fprintf(gen->out, "%s %s", c_type_str(ch->type_name, ch->is_array), ch->string_value);
                        pcount++;
                    }
                }
                if (pcount == 0) fprintf(gen->out, "void");
                fprintf(gen->out, ") {\n");

                gen->indent = 1;
                for (int p = 0; p < member->child_count; p++) {
                    ASTNode* ch = member->children[p];
                    if (ch->type == NODE_BLOCK) {
                        for (int b = 0; b < ch->child_count; b++) {
                            emit_statement(gen, ch->children[b]);
                        }
                    }
                }
                fprintf(gen->out, "}\n\n");
            }

            pop_scope();
        }
    }

    // Top-level main() entry
    if (gen->main_class) {
        fprintf(gen->out, "/* Main Entry Point */\n");
        fprintf(gen->out, "int main(int argc, char** argv) {\n");
        if (gen->main_has_args) {
            fprintf(gen->out, "    VibeArray_string* args = vibe_new_array_string(argc > 1 ? argc - 1 : 0);\n");
            fprintf(gen->out, "    for (int i = 1; i < argc; i++) {\n");
            fprintf(gen->out, "        args->data[i - 1] = argv[i];\n");
            fprintf(gen->out, "    }\n");
            fprintf(gen->out, "    %s_main(args);\n", gen->main_class);
        } else {
            fprintf(gen->out, "    (void)argc;\n    (void)argv;\n");
            fprintf(gen->out, "    %s_main();\n", gen->main_class);
        }
        fprintf(gen->out, "    return 0;\n");
        fprintf(gen->out, "}\n");
    }
}
