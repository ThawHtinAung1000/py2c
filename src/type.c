#include <stddef.h>
#include "type.h"

const char *type_name(DataType type)
{
    switch (type) {
        case TYPE_INT:     return "int";
        case TYPE_FLOAT:   return "float";
        case TYPE_STRING:  return "str";
        case TYPE_BOOL:    return "bool";
        case TYPE_VOID:    return "void";
        case TYPE_UNKNOWN: return "unknown";
        case TYPE_ERROR:   return "error";

        default:
            return "unknown";
    }
}

const char *type_c_name(DataType type)
{
    switch (type) {
        case TYPE_INT:    return "long long";
        case TYPE_FLOAT:  return "double";
        case TYPE_STRING: return "const char *";
        case TYPE_BOOL:   return "bool";
        case TYPE_VOID:   return "void";

        default:
            return NULL;
    }
}

bool type_is_numeric(DataType type)
{
    return type == TYPE_INT ||
           type == TYPE_FLOAT;
}

bool type_is_assignable(
    DataType target,
    DataType source
)
{
    if (target == TYPE_ERROR ||
        source == TYPE_ERROR ||
        target == TYPE_UNKNOWN ||
        source == TYPE_UNKNOWN ||
        target == TYPE_VOID ||
        source == TYPE_VOID) {

        return false;
    }

    return target == source;
}

DataType type_promote(
    DataType left,
    DataType right
)
{
    if (!type_is_numeric(left) ||
        !type_is_numeric(right)) {

        return TYPE_ERROR;
    }

    if (left == TYPE_FLOAT ||
        right == TYPE_FLOAT) {

        return TYPE_FLOAT;
    }

    return TYPE_INT;
}
