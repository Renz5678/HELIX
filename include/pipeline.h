#ifndef HELIX_PIPELINE_H
#define HELIX_PIPELINE_H

#include "ast.h"
#include "diagnostic.h"
#include "source.h"
#include "token.h"
#include <stdbool.h>

/**
 * Execution state of each compiler front-end stage:
 *   Stage 1: Lexical Analysis   (SourceBuffer -> TokenList)
 *   Stage 2: Syntactic Analysis (TokenList    -> AstProgram)
 *   Stage 3: Semantic Analysis  (AstProgram   -> Validated AST)
 */
typedef enum {
    STAGE_NOT_RUN,
    STAGE_PASSED,
    STAGE_FAILED,
    STAGE_SKIPPED
} StageStatus;

typedef struct {
    StageStatus lexical;
    StageStatus syntactic;
    StageStatus semantic;
    TokenList tokens;
    AstProgram *ast;
    double lexical_ms;
    double syntactic_ms;
    double semantic_ms;
} PipelineResult;

const char *pipeline_stage_name(StageStatus status);

/**
 * Runs the front-end compiler pipeline up to the requested stage:
 *   run_syntactic = false -> Stage 1 only (Lexical)
 *   run_semantic  = false -> Stage 1 -> Stage 2 (Lexical -> Syntactic/AST)
 *   run_semantic  = true  -> Stage 1 -> Stage 2 -> Stage 3 (Full Front-End)
 *
 * If an earlier stage fails, downstream stages are marked STAGE_SKIPPED.
 */
bool pipeline_run(const SourceBuffer *source, DiagnosticEngine *diag,
                  bool run_syntactic, bool run_semantic, PipelineResult *out);

void pipeline_free(PipelineResult *result);

#endif /* HELIX_PIPELINE_H */
