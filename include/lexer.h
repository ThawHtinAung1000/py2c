#ifndef LEXER_H
#define LEXER_H

#include <stdbool.h>
#include "token.h"

#define MAX_INDENT_DEPTH 128

typedef struct {
    const char *source;

    size_t start;
    size_t current;

    int line;
    int column;

    int start_line;
    int start_column;

    bool at_line_start;
    bool line_has_token;

    int indent_stack[MAX_INDENT_DEPTH];
    int indent_top;
    int pending_dedents;

    int paren_depth;
} Lexer;

void lexer_init(Lexer *lexer, const char *source);

Token lexer_next_token(Lexer *lexer);

#endif
