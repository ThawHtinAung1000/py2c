
#include <stdio.h>
#include "token.h"

const char *token_type_name(TokenType type)
{
    static const char *names[] = {
        [TOKEN_IDENTIFIER]    = "IDENTIFIER",
        [TOKEN_INTEGER]       = "INTEGER",
        [TOKEN_FLOAT]         = "FLOAT",
        [TOKEN_STRING]        = "STRING",

        [TOKEN_IF]            = "IF",
        [TOKEN_ELIF]          = "ELIF",
        [TOKEN_ELSE]          = "ELSE",
        [TOKEN_WHILE]         = "WHILE",
        [TOKEN_FOR]           = "FOR",
        [TOKEN_IN]            = "IN",
        [TOKEN_DEF]           = "DEF",
        [TOKEN_RETURN]        = "RETURN",
        [TOKEN_PRINT]         = "PRINT",
        [TOKEN_RANGE]         = "RANGE",
        [TOKEN_BREAK]         = "BREAK",
        [TOKEN_CONTINUE]      = "CONTINUE",
        [TOKEN_PASS]          = "PASS",
        [TOKEN_TRUE]          = "TRUE",
        [TOKEN_FALSE]         = "FALSE",
        [TOKEN_AND]           = "AND",
        [TOKEN_OR]            = "OR",
        [TOKEN_NOT]           = "NOT",

        [TOKEN_PLUS]          = "PLUS",
        [TOKEN_MINUS]         = "MINUS",
        [TOKEN_STAR]          = "STAR",
        [TOKEN_SLASH]         = "SLASH",
        [TOKEN_FLOOR_DIV]     = "FLOOR_DIV",
        [TOKEN_POWER]         = "POWER",
        [TOKEN_PERCENT]       = "PERCENT",

        [TOKEN_ASSIGN]        = "ASSIGN",
        [TOKEN_EQUAL]         = "EQUAL",
        [TOKEN_NOT_EQUAL]     = "NOT_EQUAL",
        [TOKEN_GREATER]       = "GREATER",
        [TOKEN_LESS]          = "LESS",
        [TOKEN_GREATER_EQUAL] = "GREATER_EQUAL",
        [TOKEN_LESS_EQUAL]    = "LESS_EQUAL",

        [TOKEN_LPAREN]        = "LPAREN",
        [TOKEN_RPAREN]        = "RPAREN",
        [TOKEN_COLON]         = "COLON",
        [TOKEN_COMMA]         = "COMMA",

        [TOKEN_NEWLINE]       = "NEWLINE",
        [TOKEN_INDENT]        = "INDENT",
        [TOKEN_DEDENT]        = "DEDENT",

        [TOKEN_EOF]           = "EOF",
        [TOKEN_ERROR]         = "ERROR"
    };

    if (type < 0 || type >= TOKEN_COUNT)
        return "UNKNOWN";

    return names[type];
}

void token_print(Token token)
{
    printf("%-5d %-7d %-18s ",
           token.line,
           token.column,
           token_type_name(token.type));

    if (token.type == TOKEN_NEWLINE)
        printf("\\n");
    else if (token.type == TOKEN_INDENT)
        printf("<indent>");
    else if (token.type == TOKEN_DEDENT)
        printf("<dedent>");
    else if (token.type == TOKEN_EOF)
        printf("<eof>");
    else
        printf("%.*s", (int)token.length, token.start);

    printf("\n");
}
