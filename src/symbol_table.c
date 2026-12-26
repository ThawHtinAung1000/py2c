
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "symbol_table.h"

void symbol_table_init(SymbolTable *table)
{
    table->head = NULL;
    table->scope_depth = 0;
}

static bool name_equals(
    const char *name,
    Token token
)
{
    return strlen(name) == token.length &&
           memcmp(
               name,
               token.start,
               token.length
           ) == 0;
}

static char *copy_name(Token token)
{
    char *name = malloc(token.length + 1);

    if (name == NULL) {
        fprintf(stderr, "Out of memory\n");
        exit(EXIT_FAILURE);
    }

    memcpy(name, token.start, token.length);

    name[token.length] = '\0';

    return name;
}


Symbol *symbol_lookup(
    SymbolTable *table,
    Token name
)
{
    Symbol *current = table->head;

    while (current != NULL) {

        if (name_equals(current->name, name)) {
            return current;
        }

        current = current->next;
    }

    return NULL;
}

Symbol *symbol_lookup_current(
    SymbolTable *table,
    Token name
)
{
    Symbol *current = table->head;

    while (current != NULL) {

        if (current->scope_depth ==
            table->scope_depth &&
            name_equals(current->name, name)) {

            return current;
        }

        current = current->next;
    }

    return NULL;
}


Symbol *symbol_define(
    SymbolTable *table,
    Token name,
    SymbolKind kind,
    DataType type
)
{
    if (symbol_lookup_current(table, name)) {
        return NULL;
    }

    Symbol *symbol = calloc(
        1,
        sizeof(Symbol)
    );

    if (symbol == NULL) {
        fprintf(stderr, "Out of memory\n");
        exit(EXIT_FAILURE);
    }

    symbol->name = copy_name(name);

    symbol->kind = kind;
    symbol->type = type;

    symbol->scope_depth =
        table->scope_depth;

    symbol->initialized = false;

    symbol->next = table->head;

    table->head = symbol;

    return symbol;
}


void symbol_enter_scope(SymbolTable *table)
{
    table->scope_depth++;
}

void symbol_exit_scope(SymbolTable *table)
{
    if (table->scope_depth == 0)
        return;

    while (
        table->head != NULL &&
        table->head->scope_depth ==
            table->scope_depth
    ) {

        Symbol *symbol = table->head;

        table->head = symbol->next;

        free(symbol->name);
        free(symbol);
    }

    table->scope_depth--;
}


static const char *symbol_kind_name(
    SymbolKind kind
)
{
    switch (kind) {
        case SYMBOL_VARIABLE:
            return "VARIABLE";

        case SYMBOL_FUNCTION:
            return "FUNCTION";

        case SYMBOL_PARAMETER:
            return "PARAMETER";

        default:
            return "UNKNOWN";
    }
}

void symbol_table_print(
    const SymbolTable *table
)
{
    printf(
        "%-18s %-12s %-10s %-8s %s\n",
        "NAME",
        "KIND",
        "TYPE",
        "SCOPE",
        "INITIALIZED"
    );

    printf(
        "--------------------------------------------------------\n"
    );

    const Symbol *current = table->head;

    while (current != NULL) {

        printf(
            "%-18s %-12s %-10s %-8d %s\n",
            current->name,
            symbol_kind_name(current->kind),
            type_name(current->type),
            current->scope_depth,
            current->initialized ? "yes" : "no"
        );

        current = current->next;
    }
}

void symbol_table_free(SymbolTable *table)
{
    Symbol *current = table->head;

    while (current != NULL) {

        Symbol *next = current->next;

        free(current->name);
        free(current);

        current = next;
    }

    table->head = NULL;
    table->scope_depth = 0;
}


