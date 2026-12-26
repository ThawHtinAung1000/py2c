
#ifndef SYMBOL_TABLE_H
#define SYMBOL_TABLE_H

#include <stdbool.h>

#include "type.h"
#include "token.h"

#define MAX_PARAMETERS 32

typedef enum {
    SYMBOL_VARIABLE,
    SYMBOL_FUNCTION,
    SYMBOL_PARAMETER
} SymbolKind;

typedef struct Symbol Symbol;

struct Symbol {
    char *name;

    SymbolKind kind;

    DataType type;

    int scope_depth;

    bool initialized;

    /* Function information */

    int parameter_count;

    DataType parameter_types[MAX_PARAMETERS];

    /* Linked list */

    Symbol *next;
};

typedef struct {
    Symbol *head;

    int scope_depth;
} SymbolTable;

void symbol_table_init(SymbolTable *table);

void symbol_table_free(SymbolTable *table);

void symbol_enter_scope(SymbolTable *table);

void symbol_exit_scope(SymbolTable *table);

Symbol *symbol_define(
    SymbolTable *table,
    Token name,
    SymbolKind kind,
    DataType type
);

Symbol *symbol_lookup(
    SymbolTable *table,
    Token name
);

Symbol *symbol_lookup_current(
    SymbolTable *table,
    Token name
);

void symbol_table_print(
    const SymbolTable *table
);

#endif
