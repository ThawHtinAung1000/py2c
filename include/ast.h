
#ifndef AST_H
#define AST_H

#include "token.h"
#include "type.h"

/* Types of AST nodes */
typedef enum {
    AST_PROGRAM,
    AST_BLOCK,

    /* Statements */
    AST_ASSIGNMENT,
    AST_EXPRESSION_STMT,
    AST_IF,
    AST_WHILE,
    AST_FOR,
    AST_FUNCTION,
    AST_RETURN,
    AST_BREAK,
    AST_CONTINUE,
    AST_PASS,

    /* Expressions */
    AST_BINARY,
    AST_UNARY,
    AST_CALL,

    /* Literals */
    AST_IDENTIFIER,
    AST_INTEGER,
    AST_FLOAT,
    AST_STRING,
    AST_BOOLEAN

} ASTNodeType;

/* Forward declaration */
typedef struct ASTNode ASTNode;

struct ASTNode {
    ASTNodeType type;
    Token token;
    DataType inferred_type;
    ASTNode *left;
    ASTNode *right;
    ASTNode *third;
    ASTNode *children;
    ASTNode *next;
    /* Used for memory management */
    ASTNode *allocated_next;
};

typedef struct {
    ASTNode *allocated;
} ASTArena;

void ast_arena_init(ASTArena *arena);

ASTNode *ast_create(
    ASTArena *arena,
    ASTNodeType type,
    Token token
);

void ast_append(ASTNode *parent, ASTNode *child);

const char *ast_type_name(ASTNodeType type);

void ast_print(const ASTNode *node, int depth);

void ast_arena_free(ASTArena *arena);

#endif
