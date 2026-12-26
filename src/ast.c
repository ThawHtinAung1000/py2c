
#include <stdio.h>
#include <stdlib.h>
#include "ast.h"

void ast_arena_init(ASTArena *arena)
{
    arena->allocated = NULL;
}

ASTNode *ast_create(
    ASTArena *arena,
    ASTNodeType type,
    Token token)
{
    ASTNode *node = calloc(1, sizeof(ASTNode));

    if (node == NULL)
    {
        fprintf(stderr, "AST memory allocation failed\n");
        exit(EXIT_FAILURE);
    }

    node->type = type;
    node->token = token;
    node->inferred_type = TYPE_UNKNOWN;
    /* Register allocation */
    node->allocated_next = arena->allocated;
    arena->allocated = node;

    return node;
}

void ast_append(ASTNode *parent, ASTNode *child)
{
    if (child == NULL)
        return;

    if (parent->children == NULL)
    {
        parent->children = child;
        return;
    }

    ASTNode *current = parent->children;

    while (current->next != NULL)
    {
        current = current->next;
    }

    current->next = child;
}

const char *ast_type_name(ASTNodeType type)
{
    switch (type)
    {
    case AST_PROGRAM:
        return "PROGRAM";

    case AST_BLOCK:
        return "BLOCK";

    case AST_ASSIGNMENT:
        return "ASSIGNMENT";

    case AST_EXPRESSION_STMT:
        return "EXPRESSION_STMT";

    case AST_IF:
        return "IF";

    case AST_WHILE:
        return "WHILE";

    case AST_FOR:
        return "FOR";

    case AST_FUNCTION:
        return "FUNCTION";

    case AST_RETURN:
        return "RETURN";

    case AST_BREAK:
        return "BREAK";

    case AST_CONTINUE:
        return "CONTINUE";

    case AST_PASS:
        return "PASS";

    case AST_BINARY:
        return "BINARY";

    case AST_UNARY:
        return "UNARY";

    case AST_CALL:
        return "CALL";

    case AST_IDENTIFIER:
        return "IDENTIFIER";

    case AST_INTEGER:
        return "INTEGER";

    case AST_FLOAT:
        return "FLOAT";

    case AST_STRING:
        return "STRING";

    case AST_BOOLEAN:
        return "BOOLEAN";

    default:
        return "UNKNOWN";
    }
}

void ast_print(const ASTNode *node, int depth)
{
    if (node == NULL)
        return;

    for (int i = 0; i < depth; i++)
    {
        printf("    ");
    }

    printf("%s", ast_type_name(node->type));

    if (node->token.start != NULL &&
        node->token.length > 0)
    {

        printf(" [%.*s]",
               (int)node->token.length,
               node->token.start);
    }

    printf("\n");

    if (node->inferred_type != TYPE_UNKNOWN)
    {
        printf(" : %s",
               type_name(node->inferred_type));
    }

    ast_print(node->left, depth + 1);
    ast_print(node->right, depth + 1);
    ast_print(node->third, depth + 1);

    const ASTNode *child = node->children;

    while (child != NULL)
    {
        ast_print(child, depth + 1);
        child = child->next;
    }
}

void ast_arena_free(ASTArena *arena)
{
    ASTNode *current = arena->allocated;

    while (current != NULL)
    {
        ASTNode *next = current->allocated_next;

        free(current);

        current = next;
    }

    arena->allocated = NULL;
}
