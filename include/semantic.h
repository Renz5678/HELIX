#ifndef HELIX_SEMANTIC_H
#define HELIX_SEMANTIC_H

#include "ast.h"
#include "diagnostic.h"
#include <stdbool.h>

/**
 * Stage 3 (Static Semantic Analysis):
 * Validates a parsed AST (scope resolution, duplicate declarations, declare-before-use,
 * variable limits, static literal arithmetic types, and runtime duration compatibility)
 * before data-bound evaluation.
 *
 * Returns true if no semantic errors were found.
 */
bool semantic_analyze(const AstProgram *program, DiagnosticEngine *diag);

#endif /* HELIX_SEMANTIC_H */
