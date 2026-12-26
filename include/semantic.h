
#ifndef SEMANTIC_H
#define SEMANTIC_H

#include <stdbool.h>

#include "ast.h"
#include "symbol_table.h"

typedef struct {
    SymbolTable symbols;

    int error_count;

    int loop_depth;

    int control_depth;

    Symbol *current_function;

} SemanticAnalyzer;

void semantic_init(
    SemanticAnalyzer *analyzer
);

bool semantic_analyze(
    SemanticAnalyzer *analyzer,
    ASTNode *program
);

void semantic_destroy(
    SemanticAnalyzer *analyzer
);

#endif
