
#ifndef PARSER_H
#define PARSER_H

#include <stdbool.h>
#include <setjmp.h>

#include "lexer.h"
#include "ast.h"

typedef struct {
    Lexer *lexer;

    Token current;
    Token previous;
    Token lookahead;

    bool had_error;

    ASTArena arena;

    jmp_buf recovery;

} Parser;

void parser_init(Parser *parser, Lexer *lexer);

ASTNode *parser_parse(Parser *parser);

void parser_destroy(Parser *parser);

#endif
