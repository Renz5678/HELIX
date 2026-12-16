#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "diagnostic.h"
#include "pipeline.h"
#include "source.h"

static char *generate_corpus(size_t rule_count, size_t *out_len) {
    const char *tmpl =
        "rule ClinicalAlert_%04zu:\n"
        "    intent: \"Detect elevated potassium and glucose\"\n"
        "    source labs\n"
        "    let k_limit := 5.5 + 0.5 * 1\n"
        "    let g_limit := 250\n"
        "    let latest_k := latest potassium where value > 5.0 within 24 hours before now\n"
        "    when latest_k.value >= k_limit or labs.latest > g_limit:\n"
        "    then:\n"
        "        alert: \"Critical metabolic reading\", \"HIGH\"\n"
        "        suppress: 4 hours\n"
        "    otherwise:\n"
        "        alert: \"Normal\"\n"
        "    end when\n"
        "end rule\n\n";

    size_t per_rule_est = strlen(tmpl) + 16;
    size_t cap = rule_count * per_rule_est + 64;
    char *buf = (char *)malloc(cap);
    if (!buf)
        return NULL;

    size_t offset = 0;
    for (size_t i = 0; i < rule_count; i++) {
        int written = snprintf(buf + offset, cap - offset, tmpl, i + 1);
        if (written < 0 || (size_t)written >= cap - offset) {
            free(buf);
            return NULL;
        }
        offset += (size_t)written;
    }

    if (out_len)
        *out_len = offset;
    return buf;
}

int main(void) {
    const size_t rules_per_pass = 500;
    const size_t passes = 20;

    size_t corpus_bytes = 0;
    char *corpus = generate_corpus(rules_per_pass, &corpus_bytes);
    if (!corpus) {
        fprintf(stderr, "Failed to allocate benchmark corpus\n");
        return EXIT_FAILURE;
    }

    SourceBuffer source;
    if (!source_from_string("benchmark_corpus.helix", corpus, &source)) {
        fprintf(stderr, "Failed to initialize SourceBuffer\n");
        free(corpus);
        return EXIT_FAILURE;
    }
    free(corpus);

    double total_lex_ms = 0.0;
    double total_syn_ms = 0.0;
    double total_sem_ms = 0.0;
    size_t tokens_per_pass = 0;
    size_t nodes_per_pass = 0;

    for (size_t i = 0; i < passes; i++) {
        DiagnosticEngine diag;
        diag_init(&diag, &source, NULL);

        PipelineResult res;
        bool ok = pipeline_run(&source, &diag, true, true, &res);
        if (!ok || res.lexical != STAGE_PASSED || res.syntactic != STAGE_PASSED ||
            res.semantic != STAGE_PASSED || diag_has_errors(&diag)) {
            fprintf(stderr, "Benchmark pass %zu failed (lex=%zu syn=%zu sem=%zu)\n",
                    i + 1, diag.lexical_errors, diag.syntax_errors, diag.semantic_errors);
            pipeline_free(&res);
            diag_free(&diag);
            source_free(&source);
            return EXIT_FAILURE;
        }

        total_lex_ms += res.lexical_ms;
        total_syn_ms += res.syntactic_ms;
        total_sem_ms += res.semantic_ms;
        tokens_per_pass = res.tokens.count;
        nodes_per_pass = res.ast ? res.ast->node_count : 0;

        pipeline_free(&res);
        diag_free(&diag);
    }

    double total_ms = total_lex_ms + total_syn_ms + total_sem_ms;
    double total_sec = total_ms / 1000.0;
    size_t total_rules = rules_per_pass * passes;
    size_t total_tokens = tokens_per_pass * passes;
    size_t total_nodes = nodes_per_pass * passes;
    double total_mb = ((double)corpus_bytes * (double)passes) / (1024.0 * 1024.0);

    printf("==================================================\n");
    printf(" HELIX Compiler Front-End Throughput Benchmark\n");
    printf("==================================================\n");
    printf("Corpus per pass : %zu rules (%.2f KB, %zu tokens, %zu AST nodes)\n",
           rules_per_pass, (double)corpus_bytes / 1024.0, tokens_per_pass, nodes_per_pass);
    printf("Total workload  : %zu passes (%zu rules, %.2f MB, %zu tokens, %zu AST nodes)\n\n",
           passes, total_rules, total_mb, total_tokens, total_nodes);
    printf("Stage 1 [Lexical]   : %8.2f ms total (%6.3f ms/pass)\n",
           total_lex_ms, total_lex_ms / (double)passes);
    printf("Stage 2 [Syntactic] : %8.2f ms total (%6.3f ms/pass)\n",
           total_syn_ms, total_syn_ms / (double)passes);
    printf("Stage 3 [Semantic]  : %8.2f ms total (%6.3f ms/pass)\n",
           total_sem_ms, total_sem_ms / (double)passes);
    printf("--------------------------------------------------\n");
    printf("Total Front-End     : %8.2f ms total (%6.3f ms/pass)\n\n",
           total_ms, total_ms / (double)passes);
    printf("Throughput (Source) : %.2f MB/s\n", total_sec > 0.0 ? total_mb / total_sec : 0.0);
    printf("Throughput (Tokens) : %.0f tokens/s\n", total_sec > 0.0 ? (double)total_tokens / total_sec : 0.0);
    printf("Throughput (AST)    : %.0f AST nodes/s\n", total_sec > 0.0 ? (double)total_nodes / total_sec : 0.0);
    printf("Result              : PASSED (0 errors across %zu rules)\n", total_rules);

    source_free(&source);
    return EXIT_SUCCESS;
}
