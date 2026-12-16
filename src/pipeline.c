#include "pipeline.h"
#include "lexer.h"
#include "parser.h"
#include "semantic.h"
#include <string.h>
#include <time.h>

static double now_ms(void) {
#ifdef TIME_UTC
    struct timespec ts;
    if (timespec_get(&ts, TIME_UTC) == TIME_UTC)
        return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1e6;
#endif
    return ((double)clock() * 1000.0) / (double)CLOCKS_PER_SEC;
}

const char *pipeline_stage_name(StageStatus status) {
    switch (status) {
        case STAGE_PASSED:  return "PASSED";
        case STAGE_FAILED:  return "FAILED";
        case STAGE_SKIPPED: return "SKIPPED";
        default:            return "NOT RUN";
    }
}

bool pipeline_run(const SourceBuffer *source, DiagnosticEngine *diag,
                  bool run_syntactic, bool run_semantic, PipelineResult *out) {
    if (!source || !diag || !out)
        return false;

    memset(out, 0, sizeof(*out));
    out->lexical = STAGE_NOT_RUN;
    out->syntactic = STAGE_NOT_RUN;
    out->semantic = STAGE_NOT_RUN;

    /* === STAGE 1: LEXICAL ANALYSIS (SourceBuffer -> TokenList) === */
    double t0 = now_ms();
    Lexer lexer;
    lexer_init(&lexer, source, diag);
    bool lex_ok = lexer_tokenize_all(&lexer, &out->tokens);
    out->lexical_ms = now_ms() - t0;
    out->lexical = (lex_ok && diag->lexical_errors == 0) ? STAGE_PASSED : STAGE_FAILED;

    if (!run_syntactic)
        return out->lexical == STAGE_PASSED;

    /* === STAGE 2: SYNTACTIC ANALYSIS & AST CONSTRUCTION (TokenList -> AstProgram) === */
    double t1 = now_ms();
    Parser parser;
    parser_init(&parser, &out->tokens, diag);
    out->ast = parser_build_ast(&parser);
    out->syntactic_ms = now_ms() - t1;
    out->syntactic = (out->lexical == STAGE_PASSED && out->ast != NULL && diag->syntax_errors == 0)
                         ? STAGE_PASSED
                         : STAGE_FAILED;

    if (!run_semantic)
        return (out->lexical == STAGE_PASSED && out->syntactic == STAGE_PASSED);

    /* === STAGE 3: STATIC SEMANTIC ANALYSIS (AstProgram -> Validated AST) === */
    if (out->lexical != STAGE_PASSED || out->syntactic != STAGE_PASSED) {
        out->semantic = STAGE_SKIPPED;
        return false;
    }

    double t2 = now_ms();
    bool sem_ok = semantic_analyze(out->ast, diag);
    out->semantic_ms = now_ms() - t2;
    out->semantic = sem_ok ? STAGE_PASSED : STAGE_FAILED;

    return sem_ok;
}

void pipeline_free(PipelineResult *result) {
    if (!result)
        return;
    ast_program_free(result->ast);
    result->ast = NULL;
    token_list_free(&result->tokens);
}
