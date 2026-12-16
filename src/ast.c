#include "ast.h"
#include <stdlib.h>
AstNode *ast_node_new(AstProgram *p, AstKind kind, size_t start) {
    if (++p->node_count > 100000) {
        p->failed = true;
        return NULL;
    }
    AstNode *n = calloc(1, sizeof(*n));
    if (!n) {
        p->failed = true;
        return NULL;
    }
    n->kind = kind;
    n->start = start;
    return n;
}
bool ast_append(AstNode *p, AstNode *n) {
    if (p->count == p->capacity) {
        size_t c = p->capacity ? p->capacity * 2 : 4;
        AstNode **a = realloc(p->children, c * sizeof(*a));
        if (!a)
            return false;
        p->children = a;
        p->capacity = c;
    }
    p->children[p->count++] = n;
    return true;
}
void ast_node_free(AstNode *n) {
    if (!n)
        return;
    for (size_t i = 0; i < n->count; i++)
        ast_node_free(n->children[i]);
    free(n->children);
    free(n);
}
void ast_program_free(AstProgram *p) {
    if (!p)
        return;
    ast_node_free(p->root);
    token_list_free(&p->tokens);
    free(p);
}

const char *ast_kind_name(AstKind kind) {
    static const char *const names[] = {
        "PROGRAM", "RULE", "INTENT", "SCHEDULE", "TERMINOLOGY", "SITE", "SOURCE",
        "BIND", "LET", "WHEN", "ALERT", "SUPPRESS", "EXPRESSION", "OR", "AND",
        "UNARY", "COMPARISON", "ADD", "MUL", "POSTFIX", "PRIMARY", "WHERE",
        "WITHIN", "DURATION", "ARGUMENTS", "BRANCH_STMT", "ACTION"
    };
    size_t idx = (size_t)kind;
    return idx < (sizeof(names) / sizeof(names[0])) ? names[idx] : "UNKNOWN";
}

static bool is_passthrough_wrapper(const AstNode *n) {
    if (n->count != 1)
        return false;
    const AstNode *c = n->children[0];
    if (n->start != c->start || n->end != c->end)
        return false;
    switch (n->kind) {
        case AST_EXPRESSION:
        case AST_OR:
        case AST_AND:
        case AST_UNARY:
        case AST_COMPARISON:
        case AST_ADD:
        case AST_MUL:
        case AST_POSTFIX:
        case AST_BRANCH_STMT:
        case AST_ACTION:
            return true;
        default:
            return false;
    }
}

static void ast_print_node(const AstProgram *p, const AstNode *n, FILE *out, int depth) {
    if (!n)
        return;
    if (is_passthrough_wrapper(n)) {
        ast_print_node(p, n->children[0], out, depth);
        return;
    }
    for (int i = 0; i < depth; i++)
        fputs("  ", out);
    size_t line = (n->start < p->tokens.count) ? p->tokens.items[n->start].line : 0;
    fprintf(out, "%s", ast_kind_name(n->kind));

    if ((n->kind == AST_RULE || n->kind == AST_LET || n->kind == AST_BIND) &&
        n->start + 1 < n->end && n->start + 1 < p->tokens.count) {
        size_t id_idx = n->start + 1;
        if (p->tokens.items[id_idx].type == TOKEN_COLON && id_idx + 1 < n->end)
            id_idx++;
        if (p->tokens.items[id_idx].type == TOKEN_IDENTIFIER)
            fprintf(out, " %s", p->tokens.items[id_idx].lexeme);
    } else if (n->kind == AST_UNARY && n->count == 1 && n->start < p->tokens.count) {
        fprintf(out, " (%s)", p->tokens.items[n->start].lexeme);
    } else if ((n->kind == AST_COMPARISON || n->kind == AST_ADD || n->kind == AST_MUL ||
                n->kind == AST_OR || n->kind == AST_AND) &&
               n->count >= 2) {
        bool printed = false;
        for (size_t i = 0; i + 1 < n->count; i++) {
            size_t op_idx = n->children[i]->end;
            if (op_idx < p->tokens.count) {
                fputs(printed ? ", " : " (", out);
                fputs(p->tokens.items[op_idx].lexeme, out);
                printed = true;
            }
        }
        if (printed)
            fputc(')', out);
    } else if (n->kind == AST_POSTFIX && n->count >= 1 && n->children[0]->end < n->end) {
        fputs(" (", out);
        for (size_t i = n->children[0]->end; i < n->end && i < p->tokens.count; i++)
            fputs(p->tokens.items[i].lexeme, out);
        fputc(')', out);
    }

    fprintf(out, " [line %zu]", line);
    if (n->count == 0 && n->start < n->end) {
        fputs(" :", out);
        for (size_t i = n->start; i < n->end && i < p->tokens.count; i++)
            fprintf(out, " %s", p->tokens.items[i].lexeme);
    }
    fputc('\n', out);
    for (size_t i = 0; i < n->count; i++)
        ast_print_node(p, n->children[i], out, depth + 1);
}

void ast_print(const AstProgram *program, FILE *out) {
    if (!program || !program->root || !out)
        return;
    ast_print_node(program, program->root, out, 0);
}
