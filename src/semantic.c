
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <math.h>

#include "semantic.h"

static DataType analyze_expression(
    SemanticAnalyzer *analyzer,
    ASTNode *node
);

static void analyze_statement(
    SemanticAnalyzer *analyzer,
    ASTNode *node
);

static void analyze_block(
    SemanticAnalyzer *analyzer,
    ASTNode *node
);

void semantic_init(
    SemanticAnalyzer *analyzer
)
{
    *analyzer = (SemanticAnalyzer){0};

    symbol_table_init(&analyzer->symbols);
}

void semantic_destroy(
    SemanticAnalyzer *analyzer
)
{
    symbol_table_free(&analyzer->symbols);
}

static void semantic_error(
    SemanticAnalyzer *analyzer,
    Token token,
    const char *message
)
{
    analyzer->error_count++;

    fprintf(
        stderr,
        "[Semantic Error] Line %d, Column %d: %s",
        token.line,
        token.column,
        message
    );

    if (token.start && token.length > 0) {
        fprintf(
            stderr,
            " [%.*s]",
            (int)token.length,
            token.start
        );
    }

    fprintf(stderr, "\n");
}

static DataType annotate(
    ASTNode *node,
    DataType type
)
{
    node->inferred_type = type;

    return type;
}

static bool token_equals(
    Token token,
    const char *text
)
{
    return strlen(text) == token.length &&
           memcmp(
               token.start,
               text,
               token.length
           ) == 0;
}


static DataType analyze_number(
    SemanticAnalyzer *analyzer,
    ASTNode *node
)
{
    size_t length = node->token.length;

    char *text = malloc(length + 1);

    if (text == NULL) {
        fprintf(stderr, "Out of memory\n");
        exit(EXIT_FAILURE);
    }

    memcpy(text, node->token.start, length);
    text[length] = '\0';

    char *end = NULL;

    errno = 0;

    DataType type = TYPE_ERROR;

    if (node->type == AST_INTEGER) {

        /* Reject unsupported leading zeros. */

        bool valid = true;

        if (length > 1 && text[0] == '0') {

            for (size_t i = 1; i < length; i++) {

                if (text[i] != '0') {
                    valid = false;
                    break;
                }
            }
        }

        strtoll(text, &end, 10);

        if (valid &&
            errno == 0 &&
            end == text + length) {

            type = TYPE_INT;
        }

    } else {

        double value = strtod(text, &end);

        if (errno == 0 &&
            end == text + length &&
            isfinite(value)) {

            type = TYPE_FLOAT;
        }
    }

    free(text);

    if (type == TYPE_ERROR) {

        semantic_error(
            analyzer,
            node->token,
            "Unsupported or out-of-range numeric literal"
        );
    }

    return annotate(node, type);
}


static DataType analyze_identifier(
    SemanticAnalyzer *analyzer,
    ASTNode *node
)
{
    Symbol *symbol = symbol_lookup_current(
        &analyzer->symbols,
        node->token
    );

    if (symbol == NULL) {

        semantic_error(
            analyzer,
            node->token,
            "Undefined variable"
        );

        return annotate(node, TYPE_ERROR);
    }

    if (symbol->kind == SYMBOL_FUNCTION) {

        semantic_error(
            analyzer,
            node->token,
            "Function values are not supported"
        );

        return annotate(node, TYPE_ERROR);
    }

    if (!symbol->initialized) {

        semantic_error(
            analyzer,
            node->token,
            "Variable may be uninitialized"
        );

        return annotate(node, TYPE_ERROR);
    }

    return annotate(node, symbol->type);
}


static DataType analyze_binary(
    SemanticAnalyzer *analyzer,
    ASTNode *node
)
{
    DataType left = analyze_expression(
        analyzer,
        node->left
    );

    DataType right = analyze_expression(
        analyzer,
        node->right
    );

    if (left == TYPE_ERROR ||
        right == TYPE_ERROR) {

        return annotate(node, TYPE_ERROR);
    }

    DataType result = TYPE_ERROR;

    bool numeric =
        type_is_numeric(left) &&
        type_is_numeric(right);

    switch (node->token.type) {

        case TOKEN_PLUS:
        case TOKEN_MINUS:
        case TOKEN_STAR:
        case TOKEN_FLOOR_DIV:
        case TOKEN_PERCENT:

            result = type_promote(left, right);
            break;

        case TOKEN_SLASH:
        case TOKEN_POWER:

            if (numeric)
                result = TYPE_FLOAT;

            break;

        case TOKEN_EQUAL:
        case TOKEN_NOT_EQUAL:

            if (numeric ||
                (left == TYPE_BOOL &&
                 right == TYPE_BOOL)) {

                result = TYPE_BOOL;
            }

            break;

        case TOKEN_GREATER:
        case TOKEN_LESS:
        case TOKEN_GREATER_EQUAL:
        case TOKEN_LESS_EQUAL:

            if (numeric)
                result = TYPE_BOOL;

            break;

        case TOKEN_AND:
        case TOKEN_OR:

            if (left == TYPE_BOOL &&
                right == TYPE_BOOL) {

                result = TYPE_BOOL;
            }

            break;

        default:
            break;
    }

    if (result == TYPE_ERROR) {

        semantic_error(
            analyzer,
            node->token,
            "Unsupported operand types"
        );
    }

    return annotate(node, result);
}


static DataType analyze_unary(
    SemanticAnalyzer *analyzer,
    ASTNode *node
)
{
    DataType operand = analyze_expression(
        analyzer,
        node->left
    );

    if (operand == TYPE_ERROR) {
        return annotate(node, TYPE_ERROR);
    }

    switch (node->token.type) {

        case TOKEN_PLUS:
        case TOKEN_MINUS:

            if (type_is_numeric(operand)) {
                return annotate(node, operand);
            }

            break;

        case TOKEN_NOT:

            if (operand == TYPE_BOOL) {
                return annotate(node, TYPE_BOOL);
            }

            break;

        default:
            break;
    }

    semantic_error(
        analyzer,
        node->token,
        "Invalid unary operand"
    );

    return annotate(node, TYPE_ERROR);
}


static DataType analyze_print(
    SemanticAnalyzer *analyzer,
    ASTNode *node
)
{
    ASTNode *argument = node->children;

    bool valid = true;

    while (argument != NULL) {

        DataType type = analyze_expression(
            analyzer,
            argument
        );

        if (type == TYPE_VOID ||
            type == TYPE_ERROR ||
            type == TYPE_UNKNOWN) {

            semantic_error(
                analyzer,
                argument->token,
                "Invalid print argument"
            );

            valid = false;
        }

        argument = argument->next;
    }

    node->left->inferred_type = TYPE_VOID;

    return annotate(
        node,
        valid ? TYPE_VOID : TYPE_ERROR
    );
}


static DataType analyze_call(
    SemanticAnalyzer *analyzer,
    ASTNode *node
)
{
    Token name = node->left->token;

    if (token_equals(name, "print")) {
        return analyze_print(analyzer, node);
    }

    if (token_equals(name, "range")) {

        semantic_error(
            analyzer,
            name,
            "range() is only supported in for loops"
        );

        return annotate(node, TYPE_ERROR);
    }

    Symbol *function = symbol_lookup(
        &analyzer->symbols,
        name
    );

    if (function == NULL ||
        function->kind != SYMBOL_FUNCTION) {

        semantic_error(
            analyzer,
            name,
            "Undefined function"
        );

        return annotate(node, TYPE_ERROR);
    }

    if (!function->initialized) {

        semantic_error(
            analyzer,
            name,
            "Recursive or unresolved function call"
        );

        return annotate(node, TYPE_ERROR);
    }

    ASTNode *argument = node->children;

    int index = 0;

    bool valid = true;

    while (argument != NULL) {

        DataType actual = analyze_expression(
            analyzer,
            argument
        );

        if (index < function->parameter_count) {

            DataType expected =
                function->parameter_types[index];

            if (!type_is_assignable(
                    expected,
                    actual
                )) {

                semantic_error(
                    analyzer,
                    argument->token,
                    "Function argument type mismatch"
                );

                valid = false;
            }
        }

        index++;

        argument = argument->next;
    }

    if (index != function->parameter_count) {

        semantic_error(
            analyzer,
            name,
            "Incorrect number of arguments"
        );

        valid = false;
    }

    node->left->inferred_type =
        function->type;

    return annotate(
        node,
        valid ? function->type : TYPE_ERROR
    );
}


static DataType analyze_expression(
    SemanticAnalyzer *analyzer,
    ASTNode *node
)
{
    if (node == NULL)
        return TYPE_VOID;

    switch (node->type) {

        case AST_INTEGER:
        case AST_FLOAT:

            return analyze_number(
                analyzer,
                node
            );

        case AST_STRING:

            return annotate(node, TYPE_STRING);

        case AST_BOOLEAN:

            return annotate(node, TYPE_BOOL);

        case AST_IDENTIFIER:

            return analyze_identifier(
                analyzer,
                node
            );

        case AST_BINARY:

            return analyze_binary(
                analyzer,
                node
            );

        case AST_UNARY:

            return analyze_unary(
                analyzer,
                node
            );

        case AST_CALL:

            return analyze_call(
                analyzer,
                node
            );

        default:

            semantic_error(
                analyzer,
                node->token,
                "Invalid expression"
            );

            return annotate(node, TYPE_ERROR);
    }
}


static void analyze_assignment(
    SemanticAnalyzer *analyzer,
    ASTNode *node
)
{
    Token name = node->left->token;

    DataType value_type = analyze_expression(
        analyzer,
        node->right
    );

    if (value_type == TYPE_ERROR)
        return;

    if (value_type == TYPE_VOID ||
        value_type == TYPE_UNKNOWN) {

        semantic_error(
            analyzer,
            name,
            "Assignment requires a value"
        );

        return;
    }

    Symbol *symbol = symbol_lookup_current(
        &analyzer->symbols,
        name
    );

    if (symbol == NULL) {

        if (analyzer->control_depth > 0) {

            semantic_error(
                analyzer,
                name,
                "Declare variable before control block"
            );

            return;
        }

        symbol = symbol_define(
            &analyzer->symbols,
            name,
            SYMBOL_VARIABLE,
            value_type
        );

    } else {

        if (symbol->kind == SYMBOL_FUNCTION) {

            semantic_error(
                analyzer,
                name,
                "Cannot overwrite function"
            );

            return;
        }

        if (!type_is_assignable(
                symbol->type,
                value_type
            )) {

            semantic_error(
                analyzer,
                name,
                "Variable type cannot change"
            );

            return;
        }

        if (!symbol->initialized &&
            analyzer->control_depth > 0) {

            semantic_error(
                analyzer,
                name,
                "Variable may not be assigned on every path"
            );

            return;
        }
    }

    symbol->initialized = true;

    node->left->inferred_type = symbol->type;

    node->inferred_type = symbol->type;
}


static void analyze_condition(
    SemanticAnalyzer *analyzer,
    ASTNode *node
)
{
    DataType type = analyze_expression(
        analyzer,
        node
    );

    if (type == TYPE_ERROR)
        return;

    if (type != TYPE_BOOL &&
        !type_is_numeric(type)) {

        semantic_error(
            analyzer,
            node->token,
            "Condition must be boolean or numeric"
        );
    }
}

static void analyze_if(
    SemanticAnalyzer *analyzer,
    ASTNode *node
)
{
    analyze_condition(
        analyzer,
        node->left
    );

    analyzer->control_depth++;

    analyze_block(
        analyzer,
        node->right
    );

    if (node->third != NULL) {

        if (node->third->type == AST_IF) {

            analyze_if(
                analyzer,
                node->third
            );

        } else {

            analyze_block(
                analyzer,
                node->third
            );
        }
    }

    analyzer->control_depth--;

    node->inferred_type = TYPE_VOID;
}


static void analyze_while(
    SemanticAnalyzer *analyzer,
    ASTNode *node
)
{
    analyze_condition(
        analyzer,
        node->left
    );

    analyzer->loop_depth++;
    analyzer->control_depth++;

    analyze_block(
        analyzer,
        node->right
    );

    analyzer->control_depth--;
    analyzer->loop_depth--;

    node->inferred_type = TYPE_VOID;
}


static void analyze_for(
    SemanticAnalyzer *analyzer,
    ASTNode *node
)
{
    ASTNode *iterable = node->right;

    if (iterable->type != AST_CALL ||
        !token_equals(
            iterable->left->token,
            "range"
        )) {

        semantic_error(
            analyzer,
            iterable->token,
            "Only range() iteration is supported"
        );

        return;
    }

    int count = 0;

    bool valid = true;

    ASTNode *argument = iterable->children;

    while (argument != NULL) {

        DataType type = analyze_expression(
            analyzer,
            argument
        );

        if (type != TYPE_INT) {

            semantic_error(
                analyzer,
                argument->token,
                "range() requires integer arguments"
            );

            valid = false;
        }

        count++;

        argument = argument->next;
    }

    if (count < 1 || count > 3) {

        semantic_error(
            analyzer,
            iterable->token,
            "range() requires 1 to 3 arguments"
        );

        valid = false;
    }

    if (!valid)
        return;

    Token name = node->left->token;

    Symbol *symbol = symbol_lookup_current(
        &analyzer->symbols,
        name
    );

    if (symbol == NULL) {

        symbol = symbol_define(
            &analyzer->symbols,
            name,
            SYMBOL_VARIABLE,
            TYPE_INT
        );

    } else if (
        symbol->kind == SYMBOL_FUNCTION ||
        symbol->type != TYPE_INT
    ) {

        semantic_error(
            analyzer,
            name,
            "Invalid loop variable type"
        );

        return;
    }

    bool previously_initialized =
        symbol->initialized;

    symbol->initialized = true;

    node->left->inferred_type = TYPE_INT;

    analyzer->loop_depth++;
    analyzer->control_depth++;

    analyze_block(
        analyzer,
        node->third
    );

    analyzer->control_depth--;
    analyzer->loop_depth--;

    /*
     * A range may be empty.
     * A new loop variable is therefore not
     * guaranteed to exist after the loop.
     */

    symbol->initialized =
        previously_initialized;

    node->inferred_type = TYPE_VOID;
}


static void analyze_return(
    SemanticAnalyzer *analyzer,
    ASTNode *node
)
{
    if (analyzer->current_function == NULL) {

        semantic_error(
            analyzer,
            node->token,
            "return outside function"
        );

        return;
    }

    DataType type = TYPE_VOID;

    if (node->left != NULL) {

        type = analyze_expression(
            analyzer,
            node->left
        );

        if (type == TYPE_VOID) {

            semantic_error(
                analyzer,
                node->token,
                "Return expression requires a value"
            );

            return;
        }
    }

    if (type == TYPE_ERROR)
        return;

    Symbol *function =
        analyzer->current_function;

    if (function->type == TYPE_UNKNOWN) {

        function->type = type;

    } else if (function->type != type) {

        semantic_error(
            analyzer,
            node->token,
            "Inconsistent function return types"
        );

        return;
    }

    node->inferred_type = type;
}


static bool definitely_returns(
    const ASTNode *node
)
{
    if (node == NULL)
        return false;

    if (node->type == AST_RETURN)
        return true;

    if (node->type == AST_IF) {

        return node->third != NULL &&
               definitely_returns(node->right) &&
               definitely_returns(node->third);
    }

    if (node->type == AST_BLOCK) {

        const ASTNode *statement =
            node->children;

        while (statement != NULL) {

            if (definitely_returns(statement))
                return true;

            statement = statement->next;
        }
    }

    return false;
}


static void analyze_function(
    SemanticAnalyzer *analyzer,
    ASTNode *node
)
{
    Token name = node->left->token;

    if (analyzer->current_function != NULL ||
        analyzer->control_depth > 0) {

        semantic_error(
            analyzer,
            name,
            "Nested function definitions are unsupported"
        );

        return;
    }

    Symbol *function = symbol_define(
        &analyzer->symbols,
        name,
        SYMBOL_FUNCTION,
        TYPE_UNKNOWN
    );

    if (function == NULL) {

        semantic_error(
            analyzer,
            name,
            "Function already defined"
        );

        return;
    }

    int previous_errors =
        analyzer->error_count;

    analyzer->current_function = function;

    symbol_enter_scope(&analyzer->symbols);

    ASTNode *parameter = node->children;

    int count = 0;

    while (parameter != NULL) {

        if (count >= MAX_PARAMETERS) {

            semantic_error(
                analyzer,
                parameter->token,
                "Too many parameters"
            );

            break;
        }

        Symbol *symbol = symbol_define(
            &analyzer->symbols,
            parameter->token,
            SYMBOL_PARAMETER,
            TYPE_INT
        );

        if (symbol == NULL) {

            semantic_error(
                analyzer,
                parameter->token,
                "Duplicate parameter name"
            );

        } else {

            symbol->initialized = true;

            parameter->inferred_type =
                TYPE_INT;
        }

        function->parameter_types[count] =
            TYPE_INT;

        count++;

        parameter = parameter->next;
    }

    function->parameter_count = count;

    analyze_block(
        analyzer,
        node->right
    );

    if (function->type == TYPE_UNKNOWN) {

        function->type = TYPE_VOID;
    }

    if (function->type != TYPE_VOID &&
        !definitely_returns(node->right)) {

        semantic_error(
            analyzer,
            name,
            "Function may finish without returning a value"
        );
    }

    node->inferred_type = function->type;

    node->left->inferred_type =
        function->type;

    function->initialized =
        analyzer->error_count == previous_errors;

    symbol_exit_scope(&analyzer->symbols);

    analyzer->current_function = NULL;
}


static void analyze_loop_control(
    SemanticAnalyzer *analyzer,
    ASTNode *node
)
{
    if (analyzer->loop_depth == 0) {

        semantic_error(
            analyzer,
            node->token,
            "Loop control statement outside loop"
        );

        return;
    }

    node->inferred_type = TYPE_VOID;
}


static void analyze_block(
    SemanticAnalyzer *analyzer,
    ASTNode *node
)
{
    if (node == NULL)
        return;

    ASTNode *statement = node->children;

    while (statement != NULL) {

        analyze_statement(
            analyzer,
            statement
        );

        statement = statement->next;
    }

    node->inferred_type = TYPE_VOID;
}


static void analyze_statement(
    SemanticAnalyzer *analyzer,
    ASTNode *node
)
{
    if (node == NULL)
        return;

    switch (node->type) {

        case AST_PROGRAM:
        case AST_BLOCK:

            analyze_block(analyzer, node);
            break;

        case AST_ASSIGNMENT:

            analyze_assignment(analyzer, node);
            break;

        case AST_EXPRESSION_STMT:

            analyze_expression(
                analyzer,
                node->left
            );

            node->inferred_type = TYPE_VOID;
            break;

        case AST_IF:

            analyze_if(analyzer, node);
            break;

        case AST_WHILE:

            analyze_while(analyzer, node);
            break;

        case AST_FOR:

            analyze_for(analyzer, node);
            break;

        case AST_FUNCTION:

            analyze_function(analyzer, node);
            break;

        case AST_RETURN:

            analyze_return(analyzer, node);
            break;

        case AST_BREAK:
        case AST_CONTINUE:

            analyze_loop_control(
                analyzer,
                node
            );

            break;

        case AST_PASS:

            node->inferred_type = TYPE_VOID;
            break;

        default:

            semantic_error(
                analyzer,
                node->token,
                "Unsupported statement"
            );

            break;
    }
}


bool semantic_analyze(
    SemanticAnalyzer *analyzer,
    ASTNode *program
)
{
    if (program == NULL ||
        program->type != AST_PROGRAM) {

        return false;
    }

    analyze_block(
        analyzer,
        program
    );

    return analyzer->error_count == 0;
}



