#include "dbc/format/xml.h"
#include "dbc/core/log.h"
#include "dbc/math/hash.h"

CPPGUARD

#define XML_CHUNK_SIZE 512

typedef enum XMLParseState {
    XML_START,              // start -> lbracket 
    XML_LBRACKET,           // lbracket -> comment | prolog | tag_open
    XML_COMMENT,            // comment -> start | (whatever the last state was)
    XML_PROLOG,             // prolog -> prolog_maybe_term
    XML_PROLOG_MAYBE_TERM,  // prolog_maybe_term -> prolog | start
    XML_TAG,                // tag -> tag open | tag_close
    XML_TAG_OPEN,           // tag_open -> tag_name
    XML_TAG_NAME,           // tag_name -> tag_attribs | tag_body | tag_empty
    XML_TAG_ATTRIBS,        // tag_attribs -> tag_attrib_name | tag_body | tag_empty
    XML_TAG_ATTRIB_NAME,    // tag_attrib_name -> tag_attrib_value
    XML_TAG_ATTRIB_VALUE,   // tag_attrib_value -> tag_attrib_body
    XML_TAG_BODY,           // tag_body -> tag_open | tag_close
    XML_TAG_CLOSE,          // tag_close -> (last state) | (end)
    XML_TAG_EMPTY,          // tag_empty -> (last state) | (end)
} XMLParseState;

typedef struct XMLNodeState {
    DBCXMLNode node;
    XMLParseState state;
} XMLNodeState;

typedef struct XMLState {
    DBCAllocator* alloc;
    DBCOptStream* stream;
    XMLParseState pstate;
    strbuf buf;
    strbuf keybuf;
    size_t line;
    size_t col;

    char xml[XML_CHUNK_SIZE];
    bool ungot;
    size_t dashCount;
    char attribStartChar;
    ErrorCode retcode;
    bool running;

    XMLNodeState* stateStack;
    size_t stateStackSize;
    size_t stateStackCap;

    size_t maxDepth;
    size_t maxWidth;

    DBCXMLCTX* ctx;
} XMLState;

#define XML_ERROR(state, msg) \
if (state->ctx && state->ctx->errFilePath) { \
    DBC_ERROR("XML: {char*}:{size_t}:{size_t}: {char*}", state->ctx->errFilePath, state->line, state->col, msg); \
} \
else { \
    DBC_ERROR("XML: {size_t}:{size_t}: {char*}", state->line, state->col, msg); \
}

static void dbc_xmlNodeDeinit(DBCXMLNode* node) {
    if (!node->alloc) { return; }
    
    dbc_free(node->alloc, node->name);
    dbc_free(node->alloc, node->text);
    dbc_free(node->alloc, node->tail);

    for(size_t i = 0; i < node->attribCap; i++) {
        if (node->attribKeys[i]) {
            dbc_free(node->alloc, node->attribKeys[i]);
            dbc_free(node->alloc, node->attribValues[i]);
        }
    }

    for(size_t i = 0; i < node->childCount; i++) {
        dbc_xmlNodeDeinit(&node->children[i]);
    }

    memset(node, 0, sizeof(DBCXMLNode));
}

void dbc_xmlStateDeinit(XMLState* state) {
    if (!state->alloc) { return; }
    dbc_strbufDeinit(&state->buf);
    dbc_strbufDeinit(&state->keybuf);
    
    for(size_t i = 0; i < state->stateStackSize; i++) {
        dbc_xmlNodeDeinit(&state->stateStack[i].node);
    }

    dbc_free(state->alloc, state->stateStack);
    memset(state, 0, sizeof(XMLState));
}

static ErrorCode dbc_xmlStart(XMLState* state, char xml) {
    if (xml == '<') {
        state->pstate = XML_LBRACKET; 
    }
    else if (!dbc_isWhitespace(xml)) {
        XML_ERROR(state, "malformed xml");
        return ERR_PARSE_FAIL;
    }
    
    return ERR_SUCCESS;
}

static ErrorCode dbc_xmlLBracket(XMLState* state, char xml) {
    if (xml == '!') {
        state->pstate = XML_COMMENT;
    }
    else if (xml == '?') {
        state->pstate = XML_PROLOG;
    }
    else if (!dbc_isWhitespace(xml)) {
        state->ungot = true;
        state->pstate = XML_TAG;
    }
    else {
        XML_ERROR(state, "Illegal whitespace");
        return ERR_PARSE_FAIL;
    }

    return ERR_SUCCESS;
}

static ErrorCode dbc_xmlComment(XMLState* state, char xml) {
    if (xml == '-') {
        state->dashCount++;
    }
    else if (xml == '>' && state->dashCount > 2) {
        state->dashCount = 0;

        if (state->stateStackSize > 0) {
            state->pstate = state->stateStack[state->stateStackSize - 1].state;
        }
        else {
            state->pstate = XML_START;
        }

    }
    else {
        state->dashCount = 0;
    }

    return ERR_SUCCESS;
}

static ErrorCode dbc_xmlProlog(XMLState* state, char xml) {
    ErrorCode code = ERR_SUCCESS;

    if (xml == '?') {
        state->pstate = XML_PROLOG_MAYBE_TERM;
        if ((code = dbc_strbufAppendChar(&state->buf, xml))) {
            XML_ERROR(state, "Failed to insert char");
        }
    }
    else if ((code = dbc_strbufAppendChar(&state->buf, xml))) {
        XML_ERROR(state, "Failed to insert char");
    }

    return code;
}

static ErrorCode dbc_xmlPrologMaybeTerm(XMLState* state, char xml) {
    if (xml == '>') {
        // If we were actually gonna use the prolog, we'd want to remove
        // the previous ?
        //dbc_strbufRemove(&state->buf, 1);
        dbc_strbufClear(&state->buf);
        state->pstate = XML_START;
    }
    else {
        state->pstate = XML_PROLOG;
    }

    return ERR_SUCCESS;
}

static ErrorCode dbc_xmlTag(XMLState* state, char xml) {
    if (xml == '/') {
        state->pstate = XML_TAG_CLOSE;
    }
    else if (!dbc_isWhitespace(xml)) {
        state->ungot = true;
        state->pstate = XML_TAG_OPEN;
    }
    else {
        XML_ERROR(state, "Illegal whitespace");
        return ERR_PARSE_FAIL;
    }

    return ERR_SUCCESS;
}

static ErrorCode dbc_xmlTagOpen(XMLState* state, char xml) {
    ErrorCode code = ERR_SUCCESS;

    if (!dbc_isWhitespace(xml)) {
        if ((code = dbc_strbufAppendChar(&state->buf, xml))) {
            XML_ERROR(state, "Failed to insert char");
            return code;
        }

        XMLNodeState nodestate = {
            .node = (DBCXMLNode){
                .alloc = state->alloc
            },
            .state = state->pstate
        };

        if (state->stateStackSize >= state->stateStackCap - 1) {
            size_t newSize = state->stateStackCap == 0 ? 10 : state->stateStackCap * 2;
            XMLNodeState* newStack = dbc_realloc(state->alloc, state->stateStack, newSize * sizeof(XMLNodeState));
            if (!newStack) {
                return ERR_ALLOC_FAIL;
            }

            state->stateStackCap = newSize;
        }

        state->stateStack[state->stateStackSize] = nodestate;
        state->stateStackSize++;

        state->pstate = XML_TAG_NAME;
    }

    return code;
}

static ErrorCode dbc_xmlTagName(XMLState* state, char xml) {
    if (dbc_isWhitespace(xml) || xml == '>' || xml == '/') {
        DBCXMLNode* curNode = &state->stateStack[state->stateStackSize - 1].node;

        curNode->name = dbc_strdupStrbuf(curNode->alloc, &state->buf);
        
        if (!curNode->name) {
            XML_ERROR(state, "Failed to allocate node name");
            return ERR_ALLOC_FAIL;
        }

        dbc_strbufClear(&state->buf);

        switch(xml) {
            case '>': state->pstate = XML_TAG_BODY; break;
            case '/': state->pstate = XML_TAG_EMPTY; break;
            default: state->pstate = XML_TAG_ATTRIBS; break;
        }
    }
    else {
        dbc_strbufAppendChar(&state->buf, xml);
    }
    
    return ERR_SUCCESS;
}

static ErrorCode dbc_xmlTagAttribs(XMLState* state, char xml) {
    ErrorCode code = ERR_SUCCESS;

    if (!dbc_isWhitespace(xml)) {
        if (xml == '>') {
            state->pstate = XML_TAG_BODY;
        }
        else {
            if ((code = dbc_strbufAppendChar(&state->keybuf, xml))) {
                XML_ERROR(state, "Failed to insert char");
                return code;
            }

            state->pstate = XML_TAG_ATTRIB_NAME; 
        }
    }

    return code;
}

static ErrorCode dbc_xmlTagAttribName(XMLState* state, char xml) {
    ErrorCode code = ERR_SUCCESS;

    if (!dbc_isWhitespace(xml)) {
        if (xml == '=') {
            state->pstate = XML_TAG_ATTRIB_VALUE;
        }
        else if ((code = dbc_strbufAppendChar(&state->keybuf, xml))) {
            XML_ERROR(state, "Failed to insert char");
            return code;
        }
    }
    
    return code;
}

static ErrorCode dbc_xmlTagAttribValue(XMLState* state, char xml) {
    ErrorCode code;

    if (state->attribStartChar == '\0') {
        if (xml == '"') {
            state->attribStartChar = '"';
        }
        else if (xml == '\'') {
            state->attribStartChar = '\'';
        }
        else {
            XML_ERROR(state, "Invalid char for starting attribute");
            return ERR_ALLOC_FAIL;
        }
    }
    else if (xml == state->attribStartChar) {
        DBCXMLNode* curNode = &state->stateStack[state->stateStackSize - 1].node;

        if (curNode->attribCap == 0) {
            str** keys = dbc_alloc(curNode->alloc, 10 * sizeof(str*));
            if (!keys) {
                return ERR_ALLOC_FAIL;
            }

            str** vals = dbc_alloc(curNode->alloc, 10 * sizeof(str*));
            if (!vals) {
                dbc_free(curNode->alloc, keys);
                return ERR_ALLOC_FAIL;
            }

            curNode->attribKeys = keys;
            curNode->attribValues = vals;
            curNode->attribCap = 10;
        }
        else if (curNode->attribCount >= curNode->attribCap - 1) {
            size_t newSize = curNode->attribCap * 2;

            str** newKeys = dbc_realloc(curNode->alloc, curNode->attribKeys, newSize * sizeof(str*));
            if (!newKeys) { return ERR_ALLOC_FAIL; }

            str** newVals = dbc_realloc(curNode->alloc, curNode->attribValues, newSize * sizeof(str*));
            if (!newVals) { return ERR_ALLOC_FAIL; }

            curNode->attribKeys = newKeys;
            curNode->attribValues = newVals;
            curNode->attribCap = newSize;
        }

        str* key = dbc_strdupStrbuf(curNode->alloc, &state->keybuf);
        str* value = dbc_strdupStrbuf(curNode->alloc, &state->buf);

        curNode->attribKeys[curNode->attribCount] = key;
        curNode->attribValues[curNode->attribCount] = value;
        curNode->attribCount++;
        
        dbc_strbufClear(&state->buf);
        dbc_strbufClear(&state->keybuf);

        state->pstate = XML_TAG_ATTRIBS;
        state->attribStartChar = '\0';
    }
    else if ((code = dbc_strbufAppendChar(&state->buf, xml))) {
        XML_ERROR(state, "Failed to insert char");
        return code;
    }
 
    return ERR_SUCCESS;
}

static ErrorCode dbc_xmlTagBody(XMLState* state, char xml) {
    ErrorCode code;
    
    if (xml == '<') {
        state->pstate = XML_TAG;

        DBCXMLNode* curNode = &state->stateStack[state->stateStackSize - 1].node;

        // We skip any tag texts that are only whitespace
        bool anyNonWhitespace = false;

        for(size_t i = 0; i < dbc_strlenStrbuf(&state->buf); i++) {
            if (!dbc_isWhitespace(state->buf.data[i])) {
                anyNonWhitespace = true;
                break;
            }
        }

        if (curNode->childCount == 0 && dbc_strlenStrbuf(&state->buf) && anyNonWhitespace) {
            curNode->text = dbc_strdupStrbuf(curNode->alloc, &state->buf);
            if (!curNode->text) {
                return ERR_ALLOC_FAIL;
            }
        }
        else if (dbc_strlenStrbuf(&state->buf) > 0 && anyNonWhitespace) {
            DBCXMLNode* lastChild = &curNode->children[curNode->childCount - 1];
            lastChild->tail = dbc_strdupStrbuf(curNode->alloc, &state->buf);
            if (!lastChild->tail) {
                return ERR_ALLOC_FAIL;
            }
        }

        dbc_strbufClear(&state->buf);
    }
    else if ((code = dbc_strbufAppendChar(&state->buf, xml))) {
        XML_ERROR(state, "Failed to insert char");
        return code;
    }

    return ERR_SUCCESS;    
}

static ErrorCode dbc_xmlTagClose(XMLState* state, char xml) {
    ErrorCode code;

    if (xml == '>') {
        DBCXMLNode* curNode = &state->stateStack[state->stateStackSize - 1].node;

        if (!dbc_strequalStrbufToStr(&state->buf, curNode->name))  {
            XML_ERROR(state, "Invalid closing tag, doesn't match");
            return ERR_PARSE_FAIL;
        }

        // Keep the last node top, as the return value
        if (state->stateStackSize > 1) {
            DBCXMLNode* prevNode = &state->stateStack[state->stateStackSize - 2].node;

            if (prevNode->childCount == 0) {
                size_t newSize = 10;
                DBCXMLNode* newArray = dbc_alloc(prevNode->alloc, newSize * sizeof(DBCXMLNode));

                if (!newArray) {
                    return ERR_ALLOC_FAIL;
                }

                prevNode->children = newArray;
                prevNode->childCap = newSize;
                
            } else if (prevNode->childCount >= prevNode->childCap - 1) {
                size_t newSize = prevNode->childCap == 0 ? 10 : prevNode->childCap * 2;
                DBCXMLNode* newArray = dbc_realloc(prevNode->alloc, prevNode->children, newSize * sizeof(DBCXMLNode));

                if (!newArray) {
                    return ERR_ALLOC_FAIL;
                }

                prevNode->children = newArray;
                prevNode->childCap = newSize;
            }

            prevNode->children[prevNode->childCount] = *curNode;
            prevNode->childCount++;


            dbc_strbufClear(&state->buf);
            state->stateStackSize--;

            state->pstate = XML_TAG_BODY;
        }
        else {
            state->retcode = ERR_SUCCESS;
            state->running = false;
            return ERR_SUCCESS;
        }
    }
    else if ((code = dbc_strbufAppendChar(&state->buf, xml))) {
        XML_ERROR(state, "Failed to insert char");
        return code;
    }

    return ERR_SUCCESS;
}

static ErrorCode dbc_xmlTagEmpty(XMLState* state, char xml) {
     if (xml == '>') {
        // Keep the last node top, as the return value
        if (state->stateStackSize > 1) {
            DBCXMLNode* curNode = &state->stateStack[state->stateStackSize - 1].node;
            DBCXMLNode* prevNode = &state->stateStack[state->stateStackSize - 2].node;

            if (prevNode->childCount == 0) {
                size_t newSize = 10;
                DBCXMLNode* newArray = dbc_alloc(prevNode->alloc, newSize * sizeof(DBCXMLNode));

                if (!newArray) {
                    return ERR_ALLOC_FAIL;
                }

                prevNode->children = newArray;
                prevNode->childCap = newSize;
                
            } else if (prevNode->childCount >= prevNode->childCap - 1) {
                size_t newSize = prevNode->childCap == 0 ? 10 : prevNode->childCap * 2;
                DBCXMLNode* newArray = dbc_realloc(prevNode->alloc, prevNode->children, newSize * sizeof(DBCXMLNode));

                if (!newArray) {
                    return ERR_ALLOC_FAIL;
                }

                prevNode->children = newArray;
                prevNode->childCap = newSize;
            }

            prevNode->children[prevNode->childCount] = *curNode;
            prevNode->childCount++;


            dbc_strbufClear(&state->buf);
            state->stateStackSize--;

            state->pstate = XML_TAG_BODY;
        }
        else {
            state->retcode = ERR_SUCCESS;
            state->running = false;
            return ERR_SUCCESS;
        }

    }
    else {
        XML_ERROR(state, "Invalid symbol following / in tag");
        return ERR_PARSE_FAIL;
    }

    return ERR_SUCCESS;
}

ErrorCode dbc_xmlParse(XMLState* state) {
    ErrorCode code;
    DBCOptNumber streamResult;

    state->running = true;
    state->col = 1;
    state->line = 1;

    do {
        streamResult = dbc_streamRead(state->stream, state->xml, XML_CHUNK_SIZE);

        if (state->stateStackSize >= state->maxDepth) {
            return ERR_STACK_OVERFLOW;
        }

        if (dbc_strlenStrbuf(&state->buf) >= state->maxWidth || dbc_strlenStrbuf(&state->keybuf) >= state->maxWidth) {
            return ERR_STACK_OVERFLOW;
        }

        for(ssize_t i = 0; i < (ssize_t)streamResult.val.size; i++) {
            if (!state->running) { return state->retcode; }

            state->ungot = false;

            switch(state->pstate) {
                case XML_START: code = dbc_xmlStart(state, state->xml[i]); break;
                case XML_LBRACKET: code = dbc_xmlLBracket(state, state->xml[i]); break;
                case XML_COMMENT: code = dbc_xmlComment(state, state->xml[i]); break;
                case XML_PROLOG: code = dbc_xmlProlog(state, state->xml[i]); break;
                case XML_PROLOG_MAYBE_TERM: code = dbc_xmlPrologMaybeTerm(state, state->xml[i]); break;
                case XML_TAG: code = dbc_xmlTag(state, state->xml[i]); break;
                case XML_TAG_OPEN: code = dbc_xmlTagOpen(state, state->xml[i]); break;
                case XML_TAG_NAME: code = dbc_xmlTagName(state, state->xml[i]); break;
                case XML_TAG_ATTRIBS: code = dbc_xmlTagAttribs(state, state->xml[i]); break;
                case XML_TAG_ATTRIB_NAME: code = dbc_xmlTagAttribName(state, state->xml[i]); break;
                case XML_TAG_ATTRIB_VALUE: code = dbc_xmlTagAttribValue(state, state->xml[i]); break;
                case XML_TAG_BODY: code = dbc_xmlTagBody(state, state->xml[i]); break;
                case XML_TAG_CLOSE: code = dbc_xmlTagClose(state, state->xml[i]); break;
                case XML_TAG_EMPTY: code = dbc_xmlTagEmpty(state, state->xml[i]); break;
                default:
                    XML_ERROR(state, "Parser state machine in invalid state");
                    code = ERR_LOGIC_TRAP;
                    break;
           }

            if (!state->ungot) {
                if (state->xml[i] == '\n') {
                    state->line++;
                    state->col = 1;
                }
                else {
                    state->col++;
                }
            }
            else {
                i--;
            }

            if (code) { break; }
        }
    } while(dbc_streamValidRead(streamResult) && code == ERR_SUCCESS);

    if (!dbc_streamValidClose(streamResult) || code != ERR_SUCCESS) {
        dbc_xmlStateDeinit(state);
        return code;
    }

    return ERR_SUCCESS;
}



DBCOptXML dbc_xmlParseStream(DBCOptStream* stream, DBCXMLCTX* nullable ctx) {
    PARAM_CHECK(stream,
        return (DBCOptXML){ .code = ERR_ILLEGAL_PARAMS };
    )

    if (!stream->valid) { return (DBCOptXML){ .code = ERR_OPT_INVALID }; }

    ErrorCode code;
    DBCAllocator* a = ctx && ctx->allocator ? ctx->allocator : dbc_globalAllocator();

    XMLState state = {
        .alloc = a,
        .stream = stream,
        .buf = dbc_strbufInit(a),
        .keybuf = dbc_strbufInit(a),
        .pstate = XML_START,
        .stateStackCap = 20,
        .stateStack = dbc_alloc(a, 20 * sizeof(XMLNodeState)),
        .maxDepth = ctx && ctx->depthCap != 0 ? ctx->depthCap : SIZE_MAX,
        .maxWidth = ctx && ctx->bufCap != 0 ? ctx->bufCap : SIZE_MAX,
        .ctx = ctx
    };

    code = dbc_strbufReserve(&state.buf, XML_CHUNK_SIZE);

    if (code) {
        dbc_xmlStateDeinit(&state);
        return (DBCOptXML){ .code = code };
    }

    code = dbc_xmlParse(&state);

    if (code) {
        dbc_xmlStateDeinit(&state);
        return (DBCOptXML){ .code = code };
    }
    else if (state.stateStackSize != 1) {
        dbc_xmlStateDeinit(&state);
        return (DBCOptXML){ .code = ERR_LOGIC_TRAP };
    }
    else {
        XMLNodeState* top = &state.stateStack[0];

        return (DBCOptXML){
            .valid = true,
            .code = ERR_SUCCESS,
            .root = top->node
        };
    }
}

/*
DBCOptXML dbc_xmlParseText(const strview* string, DBCAllocator* nullable alloc) {
    DBCOptSStream sstream = dbc_sstreamFromStrviewPtr(string);
    return dbc_xmlParseStream((DBCStream*)&sstream, alloc);
}
*/

void dbc_xmlDeinit(DBCOptXML* xml) {
    PARAM_CHECK(xml,
        return;
    )
    
    if (!xml->valid) { return; }

    dbc_xmlNodeDeinit(&xml->root);
    memset(xml, 0, sizeof(DBCOptXML));
    xml->code = ERR_INVALID_STATE;
}

CPPEND