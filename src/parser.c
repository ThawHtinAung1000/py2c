#include <stdio.h>
#include <stdlib.h>
#include "parser.h"

/* Forward declarations */

static ASTNode *parse_expression(Parser *parser);
static ASTNode *parse_statement(Parser *parser);
static ASTNode *parse_block(Parser *parser);

static ASTNode *parse_unary(Parser *parser);
static ASTNode *parse_not(Parser *parser);

/* Error handling */

static void parser_error(
    Parser *parser,
    Token token,
    const char *message
)
{
    parser->had_error = true;

    fprintf(stderr,
            "[Line %d, Column %d] %s\n",
            token.line,
            token.column,
            message);

    if (token.start != NULL && token.length > 0) {
        fprintf(stderr,
                "Near: %.*s\n",
                (int)token.length,
                token.start);
    }

    longjmp(parser->recovery, 1);
}

/* Move to the next token */

static void advance(Parser *parser)
{
    parser->previous = parser->current;
    parser->current = parser->lookahead;

    if (parser->current.type == TOKEN_ERROR) {
        parser_error(
            parser,
            parser->current,
            "Lexical error"
        );
    }

    if (parser->current.type != TOKEN_EOF) {
        parser->lookahead =
            lexer_next_token(parser->lexer);
    }
}

/* Check without consuming */

static bool check(Parser *parser, TokenType type)
{
    return parser->current.type == type;
}

/* Check and consume */

static bool match(Parser *parser, TokenType type)
{
    if (!check(parser, type))
        return false;

    advance(parser);

    return true;
}

/* Require a particular token */

static Token consume(
    Parser *parser,
    TokenType type,
    const char *message
)
{
    if (!check(parser, type)) {
        parser_error(
            parser,
            parser->current,
            message
        );
    }

    Token token = parser->current;

    advance(parser);

    return token;
}

/* AST node creation helper */

static ASTNode *new_node(
    Parser *parser,
    ASTNodeType type,
    Token token
)
{
    return ast_create(
        &parser->arena,
        type,
        token
    );
}

/* Create a binary expression */

static ASTNode *make_binary(
    Parser *parser,
    Token operator,
    ASTNode *left,
    ASTNode *right
)
{
    ASTNode *node = new_node(
        parser,
        AST_BINARY,
        operator
    );

    node->left = left;
    node->right = right;

    return node;
}

/* Initialise parser */

void parser_init(Parser *parser, Lexer *lexer)
{
    *parser = (Parser){0};

    parser->lexer = lexer;

    ast_arena_init(&parser->arena);
}

/* Release parser resources */

void parser_destroy(Parser *parser)
{
    ast_arena_free(&parser->arena);
}

static ASTNode *parse_primary(Parser *parser)
{
    Token token = parser->current;

    if (match(parser, TOKEN_INTEGER)) {
        return new_node(
            parser, AST_INTEGER, token
        );
    }

    if (match(parser, TOKEN_FLOAT)) {
        return new_node(
            parser, AST_FLOAT, token
        );
    }

    if (match(parser, TOKEN_STRING)) {
        return new_node(
            parser, AST_STRING, token
        );
    }

    if (match(parser, TOKEN_TRUE) ||
        match(parser, TOKEN_FALSE)) {

        return new_node(
            parser, AST_BOOLEAN, token
        );
    }

    /* Identifier or function call */

    if (check(parser, TOKEN_IDENTIFIER) ||
        check(parser, TOKEN_PRINT) ||
        check(parser, TOKEN_RANGE)) {

        advance(parser);

        ASTNode *identifier = new_node(
            parser,
            AST_IDENTIFIER,
            token
        );

        /* Function call */

        if (match(parser, TOKEN_LPAREN)) {

            ASTNode *call = new_node(
                parser,
                AST_CALL,
                token
            );

            call->left = identifier;

            if (!check(parser, TOKEN_RPAREN)) {

                do {
                    ASTNode *argument =
                        parse_expression(parser);

                    ast_append(call, argument);

                } while (
                    match(parser, TOKEN_COMMA)
                );
            }

            consume(
                parser,
                TOKEN_RPAREN,
                "Expected ')' after arguments"
            );

            return call;
        }

        return identifier;
    }

    /* Grouped expression */

    if (match(parser, TOKEN_LPAREN)) {

        ASTNode *expression =
            parse_expression(parser);

        consume(
            parser,
            TOKEN_RPAREN,
            "Expected ')' after expression"
        );

        return expression;
    }

    parser_error(
        parser,
        parser->current,
        "Expected expression"
    );

    return NULL;
}

static ASTNode *parse_power(Parser *parser)
{
    ASTNode *left = parse_primary(parser);

    if (match(parser, TOKEN_POWER)) {

        Token operator = parser->previous;

        ASTNode *right = parse_unary(parser);

        return make_binary(
            parser,
            operator,
            left,
            right
        );
    }

    return left;
}

static ASTNode *parse_unary(Parser *parser)
{
    if (match(parser, TOKEN_MINUS) ||
        match(parser, TOKEN_PLUS)) {

        Token operator = parser->previous;

        ASTNode *node = new_node(
            parser,
            AST_UNARY,
            operator
        );

        node->left = parse_unary(parser);

        return node;
    }

    return parse_power(parser);
}

static ASTNode *parse_term(Parser *parser)
{
    ASTNode *left = parse_unary(parser);

    while (
        check(parser, TOKEN_STAR) ||
        check(parser, TOKEN_SLASH) ||
        check(parser, TOKEN_FLOOR_DIV) ||
        check(parser, TOKEN_PERCENT)
    ) {

        Token operator = parser->current;

        advance(parser);

        ASTNode *right = parse_unary(parser);

        left = make_binary(
            parser,
            operator,
            left,
            right
        );
    }

    return left;
}

static ASTNode *parse_addition(Parser *parser)
{
    ASTNode *left = parse_term(parser);

    while (
        check(parser, TOKEN_PLUS) ||
        check(parser, TOKEN_MINUS)
    ) {

        Token operator = parser->current;

        advance(parser);

        ASTNode *right = parse_term(parser);

        left = make_binary(
            parser,
            operator,
            left,
            right
        );
    }

    return left;
}

static bool is_comparison(TokenType type)
{
    return type == TOKEN_EQUAL ||
           type == TOKEN_NOT_EQUAL ||
           type == TOKEN_GREATER ||
           type == TOKEN_LESS ||
           type == TOKEN_GREATER_EQUAL ||
           type == TOKEN_LESS_EQUAL;
}

static ASTNode *parse_comparison(Parser *parser)
{
    ASTNode *left = parse_addition(parser);

    if (is_comparison(parser->current.type)) {

        Token operator = parser->current;

        advance(parser);

        ASTNode *right = parse_addition(parser);

        left = make_binary(
            parser,
            operator,
            left,
            right
        );

        if (is_comparison(parser->current.type)) {
            parser_error(
                parser,
                parser->current,
                "Chained comparisons are not supported"
            );
        }
    }

    return left;
}

static ASTNode *parse_not(Parser *parser)
{
    if (match(parser, TOKEN_NOT)) {

        Token operator = parser->previous;

        ASTNode *node = new_node(
            parser,
            AST_UNARY,
            operator
        );

        node->left = parse_not(parser);

        return node;
    }

    return parse_comparison(parser);
}

static ASTNode *parse_and(Parser *parser)
{
    ASTNode *left = parse_not(parser);

    while (match(parser, TOKEN_AND)) {

        Token operator = parser->previous;

        ASTNode *right = parse_not(parser);

        left = make_binary(
            parser,
            operator,
            left,
            right
        );
    }

    return left;
}

static ASTNode *parse_or(Parser *parser)
{
    ASTNode *left = parse_and(parser);

    while (match(parser, TOKEN_OR)) {

        Token operator = parser->previous;

        ASTNode *right = parse_and(parser);

        left = make_binary(
            parser,
            operator,
            left,
            right
        );
    }

    return left;
}

static ASTNode *parse_expression(Parser *parser)
{
    return parse_or(parser);
}

static ASTNode *parse_assignment(Parser *parser)
{
    Token name = consume(
        parser,
        TOKEN_IDENTIFIER,
        "Expected variable name"
    );

    Token operator = consume(
        parser,
        TOKEN_ASSIGN,
        "Expected '=' after variable name"
    );

    ASTNode *node = new_node(
        parser,
        AST_ASSIGNMENT,
        operator
    );

    node->left = new_node(
        parser,
        AST_IDENTIFIER,
        name
    );

    node->right = parse_expression(parser);

    if (!check(parser, TOKEN_EOF)) {
        consume(
            parser,
            TOKEN_NEWLINE,
            "Expected newline after assignment"
        );
    }

    return node;
}

static ASTNode *parse_block(Parser *parser)
{
    consume(
        parser,
        TOKEN_NEWLINE,
        "Expected newline before block"
    );

    consume(
        parser,
        TOKEN_INDENT,
        "Expected indented block"
    );

    ASTNode *block = new_node(
        parser,
        AST_BLOCK,
        parser->previous
    );

    while (
        !check(parser, TOKEN_DEDENT) &&
        !check(parser, TOKEN_EOF)
    ) {

        if (match(parser, TOKEN_NEWLINE))
            continue;

        ASTNode *statement =
            parse_statement(parser);

        ast_append(block, statement);
    }

    if (block->children == NULL) {
        parser_error(
            parser,
            parser->current,
            "Expected statement inside block"
        );
    }

    consume(
        parser,
        TOKEN_DEDENT,
        "Expected end of indented block"
    );

    return block;
}

static ASTNode *parse_if(Parser *parser)
{
    /* Current token is IF or ELIF */

    Token keyword = parser->current;

    advance(parser);

    ASTNode *node = new_node(
        parser,
        AST_IF,
        keyword
    );

    /* Condition */

    node->left = parse_expression(parser);

    consume(
        parser,
        TOKEN_COLON,
        "Expected ':' after condition"
    );

    /* True branch */

    node->right = parse_block(parser);

    /* Optional elif branch */

    if (check(parser, TOKEN_ELIF)) {

        node->third = parse_if(parser);

    } else if (match(parser, TOKEN_ELSE)) {

        consume(
            parser,
            TOKEN_COLON,
            "Expected ':' after else"
        );

        node->third = parse_block(parser);
    }

    return node;
}

static ASTNode *parse_while(Parser *parser)
{
    Token keyword = consume(
        parser,
        TOKEN_WHILE,
        "Expected 'while'"
    );

    ASTNode *node = new_node(
        parser,
        AST_WHILE,
        keyword
    );

    node->left = parse_expression(parser);

    consume(
        parser,
        TOKEN_COLON,
        "Expected ':' after while condition"
    );

    node->right = parse_block(parser);

    return node;
}

static ASTNode *parse_for(Parser *parser)
{
    Token keyword = consume(
        parser,
        TOKEN_FOR,
        "Expected 'for'"
    );

    ASTNode *node = new_node(
        parser,
        AST_FOR,
        keyword
    );

    Token variable = consume(
        parser,
        TOKEN_IDENTIFIER,
        "Expected loop variable"
    );

    node->left = new_node(
        parser,
        AST_IDENTIFIER,
        variable
    );

    consume(
        parser,
        TOKEN_IN,
        "Expected 'in' after loop variable"
    );

    node->right = parse_expression(parser);

    consume(
        parser,
        TOKEN_COLON,
        "Expected ':' after iterable"
    );

    node->third = parse_block(parser);

    return node;
}

static ASTNode *parse_function(Parser *parser)
{
    Token keyword = consume(
        parser,
        TOKEN_DEF,
        "Expected 'def'"
    );

    Token name = consume(
        parser,
        TOKEN_IDENTIFIER,
        "Expected function name"
    );

    ASTNode *function = new_node(
        parser,
        AST_FUNCTION,
        keyword
    );

    function->left = new_node(
        parser,
        AST_IDENTIFIER,
        name
    );

    consume(
        parser,
        TOKEN_LPAREN,
        "Expected '(' after function name"
    );

    /* Function parameters */

    if (!check(parser, TOKEN_RPAREN)) {

        do {

            Token parameter = consume(
                parser,
                TOKEN_IDENTIFIER,
                "Expected parameter name"
            );

            ASTNode *node = new_node(
                parser,
                AST_IDENTIFIER,
                parameter
            );

            ast_append(function, node);

        } while (
            match(parser, TOKEN_COMMA)
        );
    }

    consume(
        parser,
        TOKEN_RPAREN,
        "Expected ')' after parameters"
    );

    consume(
        parser,
        TOKEN_COLON,
        "Expected ':' after function declaration"
    );

    function->right = parse_block(parser);

    return function;
}

static ASTNode *parse_return(Parser *parser)
{
    Token keyword = consume(
        parser,
        TOKEN_RETURN,
        "Expected 'return'"
    );

    ASTNode *node = new_node(
        parser,
        AST_RETURN,
        keyword
    );

    if (!check(parser, TOKEN_NEWLINE) && !check(parser, TOKEN_EOF)) {
        node->left = parse_expression(parser);
    }

    if (!check(parser, TOKEN_EOF)) {
        consume(
            parser,
            TOKEN_NEWLINE,
            "Expected newline after return"
        );
    }

    return node;
}

static ASTNode *parse_simple_statement(
    Parser *parser,
    ASTNodeType type
)
{
    Token keyword = parser->current;

    advance(parser);

    ASTNode *node = new_node(
        parser,
        type,
        keyword
    );

    if (!check(parser, TOKEN_EOF)) {
        consume(
            parser,
            TOKEN_NEWLINE,
            "Expected newline after statement"
        );
    }

    return node;
}

static ASTNode *parse_expression_statement(
    Parser *parser
)
{
    ASTNode *node = new_node(
        parser,
        AST_EXPRESSION_STMT,
        parser->current
    );

    node->left = parse_expression(parser);

    if (!check(parser, TOKEN_EOF)) {
        consume(
            parser,
            TOKEN_NEWLINE,
            "Expected newline after expression"
        );
    }

    return node;
}

static ASTNode *parse_statement(Parser *parser)
{
    switch (parser->current.type) {

        case TOKEN_IF:
            return parse_if(parser);

        case TOKEN_WHILE:
            return parse_while(parser);

        case TOKEN_FOR:
            return parse_for(parser);

        case TOKEN_DEF:
            return parse_function(parser);

        case TOKEN_RETURN:
            return parse_return(parser);

        case TOKEN_BREAK:
            return parse_simple_statement(
                parser,
                AST_BREAK
            );

        case TOKEN_CONTINUE:
            return parse_simple_statement(
                parser,
                AST_CONTINUE
            );

        case TOKEN_PASS:
            return parse_simple_statement(
                parser,
                AST_PASS
            );

        case TOKEN_IDENTIFIER:

            if (parser->lookahead.type ==
                TOKEN_ASSIGN) {

                return parse_assignment(parser);
            }

            break;

        default:
            break;
    }

    return parse_expression_statement(parser);
}

ASTNode *parser_parse(Parser *parser)
{
    if (parser == NULL || parser->lexer == NULL) {
        return NULL;
    }

    /* Unconditionally prime current and lookahead tokens */
    parser->current = lexer_next_token(parser->lexer);
    parser->lookahead = (parser->current.type != TOKEN_EOF)
        ? lexer_next_token(parser->lexer)
        : parser->current;

    if (setjmp(parser->recovery) != 0) {
        return NULL;
    }

    ASTNode *program = new_node(parser, AST_PROGRAM, parser->current);

    while (!check(parser, TOKEN_EOF)) {
        if (match(parser, TOKEN_NEWLINE)) {
            continue;
        }

        ASTNode *stmt = parse_statement(parser);
        ast_append(program, stmt);
    }

    return program;
}