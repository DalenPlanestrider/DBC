#ifndef DBC_XML_H
#define DBC_XML_H

#include "dbc/core/allocator.h"
#include "dbc/core/string.h"
#include "dbc/core/stream.h"

CPPGUARD

struct DBCXMLNode_t;
typedef struct DBCXMLNode_t DBCXMLNode;

struct DBCXMLNode_t {
    DBCAllocator* alloc;
    str* name;
    str* text;
    str* tail;

    DBCXMLNode* children;
    size_t childCount;
    size_t childCap;

    str** attribKeys;
    str** attribValues;
    size_t attribCount;
    size_t attribCap;    
};

typedef struct DBCOptXML {
    bool valid;
    ErrorCode code;
    size_t line, col;
    DBCXMLNode root;
} DBCOptXML;

typedef struct DBCXMLCTX {
    DBCAllocator* allocator;    // An allocator to use for the all the nodes/text. Default: dbc_globalAllocator()
    const char* errFilePath;    // A path to output with errors, for IDE link generation convenience. Default: NULL
    size_t bufCap;              // A cap to the size of any individual node's name/content/etc, for safety reasons. Default: SIZE_MAX
    size_t depthCap;            // A cap to the depth of the nodes, for safety reasons. Default: SIZE_MAX
} DBCXMLCTX;

/**
 * @returns ERR_SUCCESS - on success
 * @returns ERR_PARSE_FAIL - if the input XML is determined to be invalid
 * @returns ERR_ALLOC_FAIL - if the allocator fails
 * @returns ERR_STACK_OVERFLOW - if one of the caps is set, and violated
 * @returns ERR_LOGIC_TRAP - if the state machine or driver code gets into an invalid state
 * @returns ERR_ILLEGAL_PARAMS - if a NULL stream is passed
 * @returns ERR_INVALID_OPT - if the stream is in an invalid state
*/
DBCOptXML dbc_xmlParseStream(DBCOptStream* stream, DBCXMLCTX* nullable ctx);
void dbc_xmlDeinit(DBCOptXML* xml);

CPPEND
#endif //DBC_XML_H
