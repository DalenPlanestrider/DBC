#include "dbc/container/iterator.h"
#include "dbc/core/log.h"

bool dbc_iterEqual(DBCIter* a, DBCIter* b) {
    DBC_ASSERT(a, "Received a NULL iterator");
    DBC_ASSERT(a->equals, "Received an invalid iterator, doesn't implement equals");

    return a->equals(a, b);
}

void* dbc_iterDeref(DBCIter* iter) {
    if (!iter) { return NULL; }
    return iter->deref ? iter->deref(iter) : NULL;
}

ErrorCode dbc_iterNext(DBCIter* iter) {
    if (!iter) { return ERR_ILLEGAL_PARAMS; }
    return iter->next(iter);
}

ErrorCode dbc_iterPrev(DBCIter* iter) {
    if (!iter) { return ERR_ILLEGAL_PARAMS; }
    return iter->prev(iter);
}