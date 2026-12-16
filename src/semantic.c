#include "semantic.h"
#include <stdlib.h>
#include <string.h>

#define SEMANTIC_MAX_VARS 128

typedef struct {
    const char *name;
    int depth;
} Symbol;

typedef struct {
    const AstProgram *program;
    DiagnosticEngine *diag;
    Symbol symbols[SEMANTIC_MAX_VARS];
    size_t count;
    int depth;
} SemanticAnalyzer;

static const Token *tok_at(const SemanticAnalyzer *sa, size_t idx) {
    if (!sa->program || idx >= sa->program->tokens.count)
        return NULL;
    return &sa->program->tokens.items[idx];
}

static bool is_core_runtime_unit(const char *u) {
    static const char *const CORE[] = {
        "s", "second", "seconds", "m", "minute", "minutes",
        "h", "hour", "hours", "d", "day", "days"
    };
    for (size_t i = 0; i < sizeof(CORE) / sizeof(CORE[0]); i++) {
        if (strcmp(u, CORE[i]) == 0)
            return true;
    }
    return false;
}

static bool sym_exists(const SemanticAnalyzer *sa, const char *name) {
    for (size_t i = sa->count; i > 0; i--) {
        if (strcmp(sa->symbols[i - 1].name, name) == 0)
            return true;
    }
    return false;
}

static void sym_declare(SemanticAnalyzer *sa, const Token *tok) {
    if (!tok || !tok->lexeme)
        return;
    for (size_t i = sa->count; i > 0; i--) {
        if (sa->symbols[i - 1].depth == sa->depth &&
            strcmp(sa->symbols[i - 1].name, tok->lexeme) == 0) {
            diag_report(sa->diag, DIAG_SEMANTIC_ERROR, tok->line, tok->column,
                        "Duplicate declaration of '%s' in current scope", tok->lexeme);
            return;
        }
    }
    if (sa->count >= SEMANTIC_MAX_VARS) {
        diag_report(sa->diag, DIAG_SEMANTIC_ERROR, tok->line, tok->column,
                    "Variable limit (%d) exceeded in rule", SEMANTIC_MAX_VARS);
        return;
    }
    sa->symbols[sa->count].name = tok->lexeme;
    sa->symbols[sa->count].depth = sa->depth;
    sa->count++;
}

static bool is_string_literal_node(const SemanticAnalyzer *sa, const AstNode *n) {
    while (n && n->count == 1 &&
           (n->kind == AST_EXPRESSION || n->kind == AST_OR || n->kind == AST_AND ||
            n->kind == AST_UNARY || n->kind == AST_COMPARISON || n->kind == AST_ADD ||
            n->kind == AST_MUL || n->kind == AST_POSTFIX)) {
        n = n->children[0];
    }
    if (!n || n->kind != AST_PRIMARY || n->start + 1 != n->end)
        return false;
    const Token *t = tok_at(sa, n->start);
    return t && t->type == TOKEN_STRING_LIT;
}

static void check_expr(SemanticAnalyzer *sa, const AstNode *n, bool check_ids);

static void check_duration(SemanticAnalyzer *sa, const AstNode *n) {
    if (n->start + 1 < n->end) {
        const Token *num = tok_at(sa, n->start);
        const Token *unit = tok_at(sa, n->start + 1);
        if (num && unit &&
            (num->type == TOKEN_INT_LIT || num->type == TOKEN_FLOAT_LIT) &&
            unit->type == TOKEN_IDENTIFIER && !is_core_runtime_unit(unit->lexeme)) {
            diag_report(sa->diag, DIAG_WARNING, unit->line, unit->column,
                        "Duration unit '%s' is syntax-valid but not supported by the runtime evaluator",
                        unit->lexeme);
        }
    }
}

static void check_expr(SemanticAnalyzer *sa, const AstNode *n, bool check_ids) {
    if (!n)
        return;
    if (n->kind == AST_DURATION) {
        check_duration(sa, n);
        return;
    }
    if (n->kind == AST_WHERE) {
        /* Inside 'where', identifiers may refer to dataset table columns. */
        for (size_t i = 0; i < n->count; i++)
            check_expr(sa, n->children[i], false);
        return;
    }
    if ((n->kind == AST_ADD || n->kind == AST_MUL) && n->count > 1) {
        for (size_t i = 0; i < n->count; i++) {
            if (is_string_literal_node(sa, n->children[i])) {
                const Token *t = tok_at(sa, n->children[i]->start);
                if (t) {
                    diag_report(sa->diag, DIAG_SEMANTIC_ERROR, t->line, t->column,
                                "Arithmetic operator cannot be applied to string literal");
                }
            }
        }
    } else if (n->kind == AST_UNARY && n->count == 1) {
        const Token *op = tok_at(sa, n->start);
        if (op && op->type == TOKEN_MINUS && is_string_literal_node(sa, n->children[0])) {
            diag_report(sa->diag, DIAG_SEMANTIC_ERROR, op->line, op->column,
                        "Unary '-' cannot be applied to string literal");
        }
    }

    if (n->kind == AST_PRIMARY && n->count == 0 && check_ids) {
        const Token *t = tok_at(sa, n->start);
        if (t && t->type == TOKEN_IDENTIFIER &&
            strcmp(t->lexeme, "true") != 0 && strcmp(t->lexeme, "false") != 0 &&
            !sym_exists(sa, t->lexeme)) {
            diag_report(sa->diag, DIAG_SEMANTIC_ERROR, t->line, t->column,
                        "Undeclared identifier '%s' used before declaration", t->lexeme);
        }
        return;
    }

    for (size_t i = 0; i < n->count; i++)
        check_expr(sa, n->children[i], check_ids);
}

static void check_stmt(SemanticAnalyzer *sa, const AstNode *n);

static void check_when(SemanticAnalyzer *sa, const AstNode *n) {
    size_t saved = sa->count;
    const Token *t1 = (n->start + 2 < n->end) ? tok_at(sa, n->start + 1) : NULL;
    if (t1 && t1->type == TOKEN_KW_FOR) {
        const Token *subj = tok_at(sa, n->start + 2);
        if (subj && subj->type == TOKEN_IDENTIFIER)
            sym_declare(sa, subj);
    }

    /* Locate 'otherwise' token (if any) to scope 'then' and 'otherwise' branches separately. */
    size_t otherwise_pos = n->end;
    for (size_t i = n->start; i < n->end; i++) {
        const Token *t = tok_at(sa, i);
        if (t && t->type == TOKEN_KW_OTHERWISE) {
            otherwise_pos = i;
            break;
        }
    }

    /* Condition expression */
    for (size_t i = 0; i < n->count; i++) {
        if (n->children[i]->kind == AST_EXPRESSION)
            check_expr(sa, n->children[i], true);
    }

    /* 'then' branch (child scope) */
    sa->depth++;
    size_t then_saved = sa->count;
    for (size_t i = 0; i < n->count; i++) {
        if (n->children[i]->kind == AST_BRANCH_STMT && n->children[i]->start < otherwise_pos)
            check_stmt(sa, n->children[i]);
    }
    sa->count = then_saved;

    /* 'otherwise' branch (sibling child scope) */
    size_t else_saved = sa->count;
    for (size_t i = 0; i < n->count; i++) {
        if (n->children[i]->kind == AST_BRANCH_STMT && n->children[i]->start >= otherwise_pos)
            check_stmt(sa, n->children[i]);
    }
    sa->count = else_saved;
    sa->depth--;
    sa->count = saved;
}

static void check_terminology_decls(SemanticAnalyzer *sa, const AstNode *n) {
    /* Register mapped concept names: 'name -> ...' */
    for (size_t i = n->start; i + 1 < n->end; i++) {
        const Token *cur = tok_at(sa, i);
        const Token *nxt = tok_at(sa, i + 1);
        if (cur && nxt && cur->type == TOKEN_IDENTIFIER && nxt->type == TOKEN_ARROW)
            sym_declare(sa, cur);
    }
}

static void check_stmt(SemanticAnalyzer *sa, const AstNode *n) {
    if (!n)
        return;
    while ((n->kind == AST_BRANCH_STMT || n->kind == AST_ACTION) && n->count == 1)
        n = n->children[0];

    switch (n->kind) {
        case AST_SOURCE:
            for (size_t i = n->start; i < n->end; i++) {
                const Token *t = tok_at(sa, i);
                if (t && t->type == TOKEN_IDENTIFIER) {
                    sym_declare(sa, t);
                    break;
                }
            }
            break;

        case AST_TERMINOLOGY:
            check_terminology_decls(sa, n);
            break;

        case AST_SITE:
            /* A 'bind site ... end bind' block can nest source/terminology declarations. */
            for (size_t i = 0; i < n->count; i++)
                check_stmt(sa, n->children[i]);
            break;

        case AST_BIND:
            /* Check clauses (e.g. duration units), then declare the bound series name. */
            for (size_t i = 0; i < n->count; i++)
                check_expr(sa, n->children[i], false);
            for (size_t i = n->start; i < n->end; i++) {
                const Token *t = tok_at(sa, i);
                if (t && t->type == TOKEN_IDENTIFIER) {
                    sym_declare(sa, t);
                    break;
                }
            }
            break;

        case AST_LET:
            /* Check RHS before declaring LHS so self-references are caught. */
            for (size_t i = 0; i < n->count; i++)
                check_expr(sa, n->children[i], true);
            if (n->start + 1 < n->end) {
                const Token *name = tok_at(sa, n->start + 1);
                if (name && name->type == TOKEN_IDENTIFIER)
                    sym_declare(sa, name);
            }
            break;

        case AST_WHEN:
            check_when(sa, n);
            break;

        case AST_ALERT:
        case AST_SUPPRESS:
        case AST_SCHEDULE:
            for (size_t i = 0; i < n->count; i++)
                check_expr(sa, n->children[i], true);
            break;

        case AST_BRANCH_STMT: {
            /* Rule elements without dedicated AST kinds (e.g., 'for patient : P'). */
            const Token *t0 = tok_at(sa, n->start);
            if (t0 && t0->type == TOKEN_KW_FOR && n->start + 1 < n->end) {
                const Token *var = tok_at(sa, n->start + 1);
                if (var && var->type == TOKEN_IDENTIFIER)
                    sym_declare(sa, var);
            }
            break;
        }

        default:
            break;
    }
}

bool semantic_analyze(const AstProgram *program, DiagnosticEngine *diag) {
    if (!program || !program->root || !diag)
        return false;

    size_t errors_before = diag->semantic_errors;
    const char **seen_rules = NULL;
    size_t seen_rule_count = 0;
    size_t seen_rule_cap = 0;

    for (size_t r = 0; r < program->root->count; r++) {
        const AstNode *rule = program->root->children[r];
        if (!rule || rule->kind != AST_RULE)
            continue;
        if (rule->start + 1 < rule->end && rule->start + 1 < program->tokens.count) {
            const Token *rname = &program->tokens.items[rule->start + 1];
            if (rname->type == TOKEN_IDENTIFIER && rname->lexeme) {
                bool dup = false;
                for (size_t k = 0; k < seen_rule_count; k++) {
                    if (strcmp(seen_rules[k], rname->lexeme) == 0) {
                        diag_report(diag, DIAG_SEMANTIC_ERROR, rname->line, rname->column,
                                    "Duplicate rule declaration '%s'", rname->lexeme);
                        dup = true;
                        break;
                    }
                }
                if (!dup) {
                    if (seen_rule_count == seen_rule_cap) {
                        size_t next_cap = seen_rule_cap ? seen_rule_cap * 2 : 16;
                        const char **grown = (const char **)realloc(
                            seen_rules, next_cap * sizeof(*seen_rules));
                        if (!grown) {
                            free(seen_rules);
                            return false;
                        }
                        seen_rules = grown;
                        seen_rule_cap = next_cap;
                    }
                    seen_rules[seen_rule_count++] = rname->lexeme;
                }
            }
        }
        SemanticAnalyzer sa = {0};
        sa.program = program;
        sa.diag = diag;
        for (size_t i = 0; i < rule->count; i++)
            check_stmt(&sa, rule->children[i]);
    }
    free(seen_rules);
    return diag->semantic_errors == errors_before;
}
