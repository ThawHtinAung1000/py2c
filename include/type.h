#ifndef TYPE_H
#define TYPE_H

#include <stdbool.h>

typedef enum {
    TYPE_UNKNOWN,
    TYPE_INT,
    TYPE_FLOAT,
    TYPE_STRING,
    TYPE_BOOL,
    TYPE_VOID,
    TYPE_ERROR
} DataType;

const char *type_name(DataType type);

const char *type_c_name(DataType type);

bool type_is_numeric(DataType type);

bool type_is_assignable(
    DataType target,
    DataType source
);

DataType type_promote(
    DataType left,
    DataType right
);

#endif
