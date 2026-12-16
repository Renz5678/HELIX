#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "diagnostic.h"
#include "pipeline.h"
#include "source.h"
#include "token.h"

typedef enum {
    MODE_CHECK,
    MODE_TOKENS,
    MODE_AST,
    MODE_PIPELINE,
    MODE_HELP
} RunMode;

static void print_usage(const char *prog_name) {
    printf("HELIX Lexical, Syntactic, and Semantic Analyzer (ISO C11)\n");
    printf("Usage:\n");
    printf("  %s [options] <source-file.helix>\n\n", prog_name);
    printf("Options:\n");
    printf("  --check     Perform lexical and syntax validation (default)\n");
    printf("  --tokens    Display recognized tokens with types, lexemes, and positions\n");
    printf("  --ast       Print the constructed Abstract Syntax Tree (AST)\n");
    printf("  --pipeline  Run all 3 stages (Lexical -> Syntactic/AST -> Semantic)\n");
    printf("  --help, -h  Display this help message\n\n");
    printf("Example:\n");
    printf("  %s examples/basic_rule.helix\n", prog_name);
    printf("  %s --tokens examples/basic_rule.helix\n", prog_name);
    printf("  %s --ast examples/basic_rule.helix\n", prog_name);
    printf("  %s --pipeline examples/basic_rule.helix\n", prog_name);
}

int main(int argc, char *argv[]) {
    RunMode mode = MODE_CHECK;
    const char *filepath = NULL;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            mode = MODE_HELP;
        } else if (strcmp(argv[i], "--tokens") == 0) {
            mode = MODE_TOKENS;
        } else if (strcmp(argv[i], "--ast") == 0) {
            mode = MODE_AST;
        } else if (strcmp(argv[i], "--pipeline") == 0) {
            mode = MODE_PIPELINE;
        } else if (strcmp(argv[i], "--check") == 0) {
            mode = MODE_CHECK;
        } else if (argv[i][0] == '-') {
            fprintf(stderr, "Error: Unknown option '%s'\n", argv[i]);
            print_usage(argv[0]);
            return EXIT_FAILURE;
        } else if (filepath == NULL) {
            filepath = argv[i];
        } else {
            fprintf(stderr, "Error: Multiple input files provided ('%s' and '%s')\n",
                    filepath, argv[i]);
            return EXIT_FAILURE;
        }
    }

    if (mode == MODE_HELP) {
        print_usage(argv[0]);
        return EXIT_SUCCESS;
    }

    if (!filepath) {
        fprintf(stderr, "Error: No input file specified.\n\n");
        print_usage(argv[0]);
        return EXIT_FAILURE;
    }

    SourceBuffer source;
    if (!source_load(filepath, &source)) {
        fprintf(stderr, "Error: Failed to open or read file '%s'\n", filepath);
        return EXIT_FAILURE;
    }

    DiagnosticEngine diag;
    diag_init(&diag, &source, stderr);

    PipelineResult res;
    bool run_syn = (mode != MODE_TOKENS);
    bool run_sem = (mode == MODE_PIPELINE);
    pipeline_run(&source, &diag, run_syn, run_sem, &res);

    int exit_code = EXIT_SUCCESS;

    if (mode == MODE_TOKENS) {
        printf("Tokens Recognized in '%s':\n", filepath);
        printf("%-5s | %-6s | %-22s | %s\n", "Line", "Column", "Token Type", "Lexeme");
        printf("------+--------+------------------------+-----------------------------------\n");
        for (size_t i = 0; i < res.tokens.count; i++) {
            Token *t = &res.tokens.items[i];
            printf("%-5zu | %-6zu | %-22s | %s\n",
                   t->line, t->column, token_type_name(t->type), t->lexeme);
        }
        printf("\nTotal tokens: %zu\n", res.tokens.count);
        if (diag.lexical_errors > 0) {
            printf("Lexical Errors: %zu\n", diag.lexical_errors);
            exit_code = EXIT_FAILURE;
        }
    } else if (mode == MODE_AST) {
        if (res.lexical == STAGE_PASSED && res.syntactic == STAGE_PASSED && res.ast) {
            printf("Abstract Syntax Tree for '%s' (%zu nodes):\n\n",
                   filepath, res.ast->node_count);
            ast_print(res.ast, stdout);
        } else {
            printf("AST construction failed (%zu lexical errors, %zu syntax errors).\n",
                   diag.lexical_errors, diag.syntax_errors);
            exit_code = EXIT_FAILURE;
        }
    } else if (mode == MODE_PIPELINE) {
        printf("HELIX Compiler Front-End Pipeline\n");
        printf("---------------------------------\n\n");
        printf("File: %s\n\n", filepath);
        printf("Stage 1 [Lexical Analysis]   : %-7s (%zu tokens, %zu %s, %.3f ms)\n",
               pipeline_stage_name(res.lexical), res.tokens.count, diag.lexical_errors,
               diag.lexical_errors == 1 ? "error" : "errors", res.lexical_ms);
        printf("Stage 2 [Syntactic / AST]    : %-7s (%zu AST nodes, %zu %s, %.3f ms)\n",
               pipeline_stage_name(res.syntactic), res.ast ? res.ast->node_count : 0,
               diag.syntax_errors, diag.syntax_errors == 1 ? "error" : "errors",
               res.syntactic_ms);
        printf("Stage 3 [Semantic Analysis]  : %-7s (%zu %s, %zu %s, %.3f ms)\n\n",
               pipeline_stage_name(res.semantic), diag.semantic_errors,
               diag.semantic_errors == 1 ? "error" : "errors", diag.warnings,
               diag.warnings == 1 ? "warning" : "warnings", res.semantic_ms);

        if (res.lexical == STAGE_PASSED && res.syntactic == STAGE_PASSED &&
            res.semantic == STAGE_PASSED) {
            printf("Result: All 3 compiler front-end stages passed.\n");
        } else {
            printf("Result: Pipeline stopped with errors.\n");
            exit_code = EXIT_FAILURE;
        }
    } else {
        /* MODE_CHECK */
        printf("HELIX Lexical and Syntax Analyzer\n");
        printf("---------------------------------\n\n");
        printf("File: %s\n\n", filepath);
        printf("Lexical Analysis: %s\n", (diag.lexical_errors == 0) ? "PASSED" : "FAILED");
        printf("Syntax Analysis:  %s\n\n", (diag.syntax_errors == 0) ? "PASSED" : "FAILED");
        printf("Tokens Recognized: %zu\n", res.tokens.count);
        printf("Lexical Errors:    %zu\n", diag.lexical_errors);
        printf("Syntax Errors:     %zu\n\n", diag.syntax_errors);

        if (diag.lexical_errors == 0 && diag.syntax_errors == 0) {
            printf("Result: Valid HELIX program.\n");
        } else {
            printf("Result: Validation failed with errors.\n");
            exit_code = EXIT_FAILURE;
        }
    }

    pipeline_free(&res);
    diag_free(&diag);
    source_free(&source);
    return exit_code;
}
