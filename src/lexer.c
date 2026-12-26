#include <ctype.h>
#include <string.h>
#include "lexer.h"

typedef struct {
    const char *word;
    TokenType type;
} Keyword;

static const Keyword keywords[] = {
    {"if",       TOKEN_IF},
    {"elif",     TOKEN_ELIF},
    {"else",     TOKEN_ELSE},
    {"while",    TOKEN_WHILE},
    {"for",      TOKEN_FOR},
    {"in",       TOKEN_IN},
    {"def",      TOKEN_DEF},
    {"return",   TOKEN_RETURN},
    {"print",    TOKEN_PRINT},
    {"range",    TOKEN_RANGE},
    {"break",    TOKEN_BREAK},
    {"continue", TOKEN_CONTINUE},
    {"pass",     TOKEN_PASS},
    {"True",     TOKEN_TRUE},
    {"False",    TOKEN_FALSE},
    {"and",      TOKEN_AND},
    {"or",       TOKEN_OR},
    {"not",      TOKEN_NOT}
};

static bool is_at_end(const Lexer *lexer);
static char peek(const Lexer *lexer);
static char peek_next(const Lexer *lexer);
static char advance(Lexer *lexer);
static Token make_token(Lexer *lexer, TokenType type);

void lexer_init(Lexer *lexer, const char *source)
{
    *lexer = (Lexer){0};

    lexer->source = source;
    lexer->line = 1;
    lexer->column = 1;

    lexer->start_line = 1;
    lexer->start_column = 1;

    lexer->at_line_start = true;

    lexer->indent_stack[0] = 0;
    lexer->indent_top = 0;
}

static bool is_alpha(char c)
{
    return (c >= 'a' && c <= 'z') ||
           (c >= 'A' && c <= 'Z') ||
           c == '_';
}

static bool is_digit(char c)
{
    return c >= '0' && c <= '9';
}

static bool is_alphanumeric(char c)
{
    return is_alpha(c) || is_digit(c);
}

static TokenType identifier_type(Lexer *lexer)
{
    size_t length = lexer->current - lexer->start;
    const char *text = lexer->source + lexer->start;

    size_t count = sizeof(keywords) / sizeof(keywords[0]);

    for (size_t i = 0; i < count; i++) {
        if (strlen(keywords[i].word) == length &&
            memcmp(text, keywords[i].word, length) == 0) {

            return keywords[i].type;
        }
    }

    return TOKEN_IDENTIFIER;
}

static Token scan_identifier(Lexer *lexer)
{
    while (is_alphanumeric(peek(lexer))) {
        advance(lexer);
    }

    return make_token(lexer, identifier_type(lexer));
}

static bool is_at_end(const Lexer *lexer)
{
    return lexer->source[lexer->current] == '\0';
}

static char peek(const Lexer *lexer)
{
    return lexer->source[lexer->current];
}

static char peek_next(const Lexer *lexer)
{
    if (is_at_end(lexer))
        return '\0';

    return lexer->source[lexer->current + 1];
}

static char advance(Lexer *lexer)
{
    if (is_at_end(lexer))
        return '\0';

    char c = lexer->source[lexer->current++];

    if (c == '\n') {
        lexer->line++;
        lexer->column = 1;
    } else {
        lexer->column++;
    }

    return c;
}

static bool match(Lexer *lexer, char expected)
{
    if (peek(lexer) != expected || is_at_end(lexer))
        return false;

    advance(lexer);
    return true;
}

static void mark_start(Lexer *lexer)
{
    lexer->start = lexer->current;
    lexer->start_line = lexer->line;
    lexer->start_column = lexer->column;
}

static Token make_token(Lexer *lexer, TokenType type)
{
    return (Token){
        .type = type,
        .start = lexer->source + lexer->start,
        .length = lexer->current - lexer->start,
        .line = lexer->start_line,
        .column = lexer->start_column
    };
}

static Token error_token(Lexer *lexer, const char *message)
{
    return (Token){
        .type = TOKEN_ERROR,
        .start = message,
        .length = strlen(message),
        .line = lexer->start_line,
        .column = lexer->start_column
    };
}

static Token scan_number(Lexer *lexer)
{
    while (is_digit(peek(lexer))) {
        advance(lexer);
    }

    TokenType type = TOKEN_INTEGER;

    if (peek(lexer) == '.' &&
        is_digit(peek_next(lexer))) {

        type = TOKEN_FLOAT;

        advance(lexer);

        while (is_digit(peek(lexer))) {
            advance(lexer);
        }
    }

    return make_token(lexer, type);
}

static Token scan_string(Lexer *lexer, char quote)
{
    while (!is_at_end(lexer)) {
        char c = peek(lexer);

        if (c == quote) {
            advance(lexer);
            return make_token(lexer, TOKEN_STRING);
        }

        if (c == '\n' || c == '\r') {
            return error_token(
                lexer,
                "Unterminated string literal"
            );
        }

        if (c == '\\') {
            advance(lexer);

            if (is_at_end(lexer) ||
                peek(lexer) == '\n' ||
                peek(lexer) == '\r') {

                return error_token(
                    lexer,
                    "Invalid string escape"
                );
            }

            advance(lexer);
        } else {
            advance(lexer);
        }
    }

    return error_token(
        lexer,
        "Unterminated string literal"
    );
}

static void skip_comment(Lexer *lexer)
{
    while (!is_at_end(lexer) &&
           peek(lexer) != '\n' &&
           peek(lexer) != '\r') {

        advance(lexer);
    }
}

static void consume_newline(Lexer *lexer)
{
    if (peek(lexer) == '\r') {
        advance(lexer);

        if (peek(lexer) == '\n') {
            advance(lexer);
        } else {
            lexer->line++;
            lexer->column = 1;
        }
    } else {
        advance(lexer);
    }
}

static bool scan_indentation(Lexer *lexer, Token *token)
{
    mark_start(lexer);

    int indentation = 0;

    while (peek(lexer) == ' ') {
        advance(lexer);
        indentation++;
    }

    if (peek(lexer) == '\t') {
        *token = error_token(
            lexer,
            "Tab indentation is not supported"
        );

        return true;
    }

    // Ignore blank lines and comment-only lines.
    if (peek(lexer) == '\n' ||
        peek(lexer) == '\r' ||
        peek(lexer) == '#' ||
        is_at_end(lexer)) {

        lexer->at_line_start = false;
        return false;
    }

    lexer->at_line_start = false;

    int current_indent =
        lexer->indent_stack[lexer->indent_top];

    if (indentation > current_indent) {

        if (lexer->indent_top >= MAX_INDENT_DEPTH - 1) {
            *token = error_token(
                lexer,
                "Maximum indentation depth exceeded"
            );

            return true;
        }

        lexer->indent_stack[++lexer->indent_top] =
            indentation;

        *token = make_token(lexer, TOKEN_INDENT);

        return true;
    }

    if (indentation < current_indent) {

        int target = lexer->indent_top;

        while (target > 0 &&
               indentation < lexer->indent_stack[target]) {

            target--;
        }

        if (indentation != lexer->indent_stack[target]) {
            *token = error_token(
                lexer,
                "Inconsistent indentation"
            );

            return true;
        }

        lexer->pending_dedents =
            lexer->indent_top - target;

        lexer->indent_top = target;

        mark_start(lexer);

        lexer->pending_dedents--;

        *token = make_token(lexer, TOKEN_DEDENT);

        return true;
    }

    return false;
}

Token lexer_next_token(Lexer *lexer)
{
    while (true) {
        mark_start(lexer);

        // Emit remaining DEDENT tokens.
        if (lexer->pending_dedents > 0) {
            lexer->pending_dedents--;

            return make_token(lexer, TOKEN_DEDENT);
        }

        // Handle end of source.
        if (is_at_end(lexer)) {

            if (lexer->paren_depth > 0) {
                return error_token(
                    lexer,
                    "Unclosed parenthesis"
                );
            }

            if (lexer->line_has_token) {
                lexer->line_has_token = false;

                return make_token(lexer, TOKEN_NEWLINE);
            }

            if (lexer->indent_top > 0) {
                lexer->indent_top--;

                return make_token(lexer, TOKEN_DEDENT);
            }

            return make_token(lexer, TOKEN_EOF);
        }

        // Process indentation outside parentheses.
        if (lexer->at_line_start) {

            if (lexer->paren_depth == 0) {
                Token token;

                if (scan_indentation(lexer, &token)) {
                    return token;
                }
            } else {
                lexer->at_line_start = false;
            }
        }

        char c = peek(lexer);

        // Ignore horizontal whitespace.
        if (c == ' ' || c == '\t') {
            advance(lexer);
            continue;
        }

        // Ignore comments.
        if (c == '#') {
            skip_comment(lexer);
            continue;
        }

        mark_start(lexer);

        // Process line endings.
        if (c == '\n' || c == '\r') {
            consume_newline(lexer);

            lexer->at_line_start = true;

            if (lexer->paren_depth > 0)
                continue;

            if (!lexer->line_has_token)
                continue;

            lexer->line_has_token = false;

            return make_token(lexer, TOKEN_NEWLINE);
        }

        c = advance(lexer);

        lexer->line_has_token = true;

        // Identifiers and keywords.
        if (is_alpha(c))
            return scan_identifier(lexer);

        // Numeric literals.
        if (is_digit(c))
            return scan_number(lexer);

        // String literals.
        if (c == '"' || c == '\'')
            return scan_string(lexer, c);

        // Operators and delimiters.
        switch (c) {

            case '+':
                return make_token(lexer, TOKEN_PLUS);

            case '-':
                return make_token(lexer, TOKEN_MINUS);

            case '*':
                return make_token(
                    lexer,
                    match(lexer, '*')
                        ? TOKEN_POWER
                        : TOKEN_STAR
                );

            case '/':
                return make_token(
                    lexer,
                    match(lexer, '/')
                        ? TOKEN_FLOOR_DIV
                        : TOKEN_SLASH
                );

            case '%':
                return make_token(lexer, TOKEN_PERCENT);

            case '=':
                return make_token(
                    lexer,
                    match(lexer, '=')
                        ? TOKEN_EQUAL
                        : TOKEN_ASSIGN
                );

            case '!':
                if (match(lexer, '='))
                    return make_token(
                        lexer,
                        TOKEN_NOT_EQUAL
                    );

                return error_token(
                    lexer,
                    "Unexpected '!' character"
                );

            case '>':
                return make_token(
                    lexer,
                    match(lexer, '=')
                        ? TOKEN_GREATER_EQUAL
                        : TOKEN_GREATER
                );

            case '<':
                return make_token(
                    lexer,
                    match(lexer, '=')
                        ? TOKEN_LESS_EQUAL
                        : TOKEN_LESS
                );

            case '(':
                lexer->paren_depth++;

                return make_token(lexer, TOKEN_LPAREN);

            case ')':
                if (lexer->paren_depth == 0)
                    return error_token(
                        lexer,
                        "Unmatched closing parenthesis"
                    );

                lexer->paren_depth--;

                return make_token(lexer, TOKEN_RPAREN);

            case ':':
                return make_token(lexer, TOKEN_COLON);

            case ',':
                return make_token(lexer, TOKEN_COMMA);

            default:
                return error_token(
                    lexer,
                    "Unexpected character"
                );
        }
    }
}