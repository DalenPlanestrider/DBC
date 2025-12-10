#define DBC_INTERNAL
#include "dbc/experimental/c/parser.h"
#include "dbc/experimental/c/compiler.h"
#include "dbc/math/math.h"
#include "dbc/core/log.h"

ErrorCode __dbc_ctokParseSrcAdvance(void* self, size_t amount, DBCCTokenArray* tokensOut) {
    DBCCTokenParseSource* src = self;

    if (!src->skipWhitespace) {
        return src->original->advance(src->original, amount, tokensOut);
    }

    ErrorCode code = ERR_SUCCESS;
    DBCCToken* tok = NULL;

    do {
        tok = src->original->peek(src->original, 0);

        if (dbc_ctokenIsWhitespace(tok)) {
            src->original->discard(src->original, 1);
        }
        else if (tok->type != DBC_CTOK_INVALID) {
            code = src->original->advance(src->original, 1, tokensOut);
            amount--;
        }
    } while(tok->type != DBC_CTOK_INVALID && !code && amount > 0);

    return code;
}

void __dbc_ctokParseSrcDiscard(void* self, size_t amount) {
    DBCCTokenParseSource* src = self;

    if (!src->skipWhitespace) {
        src->original->discard(src->original, amount);
        return;
    }

    DBCCToken* tok = NULL;

    do {
        tok = src->original->peek(src->original, 0);
        src->original->discard(src->original, 1);

        if (!dbc_ctokenIsWhitespace(tok) && tok->type != DBC_CTOK_INVALID) {
            amount--;
        }
    } while(tok->type != DBC_CTOK_INVALID && amount > 0);
}

DBCCToken* __dbc_ctokParseSrcPeek(void* self, ssize_t dist) {
    DBCCTokenParseSource* src = self;

    if (!src->skipWhitespace) {
        return src->original->peek(src->original, dist);
    }

    ssize_t step = 1;

    if (dist < 0) {
        step = -1;
    }

    ssize_t realDist = 0;
    DBCCToken* cur = src->original->peek(src->original, realDist);

    while(dist > 0 && cur->type != DBC_CTOK_INVALID) {
        while(dbc_ctokenIsWhitespace(cur)) {
            realDist += step;
            cur = src->original->peek(src->original, realDist);
        }

        if (dist > 0) {
            realDist += step;
        }

        dist -= step;
        cur = src->original->peek(src->original, realDist);
    }

    if (dbc_ctokenIsWhitespace(cur)) {
        while(dbc_ctokenIsWhitespace(cur)) {
            realDist += step;
            cur = src->original->peek(src->original, realDist);
        }
    }

    return cur;
}









ErrorCode dbc_cshapeFunction(DBCCParser* parser) {
    DBCCASTNode* decl = dbc_cparPrevDecl(parser);
    size_t idx = decl - parser->nodes;

    if (!decl) {
        return dbc_cparErr(parser, ERR_INVALID_STATE, "Read a function declaration but no preceding declaration?");
    }

    if (decl->type == DBC_CAST_UNKNOWN_DECL) {
        decl->type = DBC_CAST_FUNC_DECL;
    }
    else if (decl->type != DBC_CAST_FUNC_DECL) {
        return dbc_cparErr(parser, ERR_INVALID_STATE, "Read a function declaration after a different declaration?");
    }

    if (parser->nodes[idx + 1].type == DBC_CAST_TYPE && parser->nodes[idx + 2].type == DBC_CAST_POINTER) {
        dbc_cparSwapNodes(parser, idx + 1, idx + 2);

        DBCCASTNode* pointer = &parser->nodes[idx + 1];
        while(pointer->childCount && pointer->children[0].type == DBC_CAST_POINTER) {
            pointer = &pointer->children[0];
        }

        dbc_cparSpliceChildren(parser, idx + 2, 1, pointer);
    }

    size_t children = parser->nodeCount - idx - 1;
    dbc_cparPopChildren(parser, children, decl);

    return ERR_SUCCESS;
}

ErrorCode dbc_cshapeTypedef(DBCCParser* parser) {
    DBCCASTNode* end = &parser->nodes[parser->nodeCount - 1];
    if (end->type != DBC_CAST_IDENTIFIER) {
        return dbc_cparErr(parser, ERR_PARSE_FAIL, "While shaping typedef: A typedef must end with an identifier");
    }

    size_t index = parser->nodeCount - 2;
    DBCCASTNode* maybeType = &parser->nodes[index];
    while(maybeType->type != DBC_CAST_TYPE && maybeType->type != DBC_CAST_TYPEDEF_DECL) {
        maybeType = &parser->nodes[--index];
    }

    if (maybeType->type == DBC_CAST_TYPEDEF_DECL) {
        return dbc_cparErr(parser, ERR_PARSE_FAIL, "While shaping typedef: A typedef must include at least a type node");
    }

    if (index == parser->nodeCount - 2) { // we didn't move, so it's [type][ident], good
        DBCCASTNode* typedefdecl = dbc_cparPrevDecl(parser);
        DBC_ASSERT(typedefdecl->type == DBC_CAST_TYPEDEF_DECL, "Shaped a typedef decl without preceding typedef decl?");

        dbc_cparPopChildren(parser, 2, typedefdecl);
        return ERR_SUCCESS;
    }

    DBCCASTNode* maybePointer = maybeType + 1;

    if (maybePointer->type == DBC_CAST_POINTER) {

        size_t typePos = maybeType - parser->nodes;
        dbc_cparSpliceChildren(parser, typePos, 1, maybePointer);

        DBCCASTNode* typedefdecl = dbc_cparPrevDecl(parser);
        DBC_ASSERT(typedefdecl->type == DBC_CAST_TYPEDEF_DECL, "Shaped a typedef decl without preceding typedef decl?");

        dbc_cparPopChildren(parser, 2, typedefdecl);
        return ERR_SUCCESS;
    }

    return dbc_cparErr(parser, ERR_PARSE_FAIL, "Don't know how to shape this typedef");
}

ErrorCode dbc_cshapeVarOrParam(DBCCParser* parser) {
    DBCCASTNode* decl = dbc_cparPrevDecl(parser);
    size_t idx = decl - parser->nodes;

    DBCCASTNode* maybePointer = dbc_cparPreceding(parser, 2);
    if (maybePointer->type == DBC_CAST_POINTER) {
        while(maybePointer->childCount && maybePointer->children[0].type == DBC_CAST_POINTER) {
            maybePointer = &maybePointer->children[0];
        }

        dbc_cparPopChildren(parser, 1, maybePointer);
    }

    size_t children = parser->nodeCount - idx - 1;
    if (children != 2) {
        return dbc_cparErr(parser, ERR_INVALID_STATE, "A var, param, or typedef declaration must have a type and an identifier");
    }

    dbc_cparPopChildren(parser, children, decl);

    // We need to disambiguate, so it's a var decl. If it were a param,
    // the parent would have already known and set it by this point
    if (decl->type == DBC_CAST_UNKNOWN_DECL) {
        decl->type = DBC_CAST_VAR_DECL;
    }

    /*
    if (decl->type == DBC_CAST_TYPEDEF_DECL) {
        DBC_ASSERT(decl->childCount >= 2, "Insufficient children for a typedef");
        DBC_ASSERT(decl->children[1].type == DBC_CAST_IDENTIFIER, "Second child of a typedef not an identifier")

        DBCCASTNode* ident = &decl->children[1];
        str* name = ident->data.identifier.identifier->content;
        dbc_cparMakeType(parser, dbc_strviewFrom(name));
    }
    */

    return ERR_SUCCESS;
}

ErrorCode dbc_cshapeType(DBCCParser* parser) {
    size_t end = parser->nodeCount - 1;
    size_t start = end;

    static const DBCCASTNodeType options[] = {
        DBC_CAST_TYPE,
        DBC_CAST_TYPE_NUM_MOD,
        DBC_CAST_TYPE_QUAL
    };

    bool matches;
    dbc_matches(parser->nodes[start].type, options, matches);

    while(matches && start > 0) {
        start--;
        dbc_matches(parser->nodes[start].type, options, matches);
    }

    // The range is off by 1, slide it forward one, so it's for(i = start; i < end)
    start++;
    end++;

    size_t count = end - start;
    if (count == 0) {
        return dbc_cparErr(parser, ERR_PARSE_FAIL, "No nodes in range of type while shaping type");
    }

    // No shaping required if it's a single type node
    if (count == 1 && parser->nodes[start].type == DBC_CAST_TYPE) {
        return ERR_SUCCESS;
    }

    uint32_t qualifiers = 0;
    uint32_t numeric = 0;
    DBCCASTNode* type = NULL;

    for(size_t i = start; i < end; i++) {
        DBCCASTNode* node = &parser->nodes[i];

        switch(node->type) {
            case DBC_CAST_TYPE: {
                if (type) { return dbc_cparErr(parser, ERR_PARSE_FAIL, "Two types in tokens stream?"); }
                type = node;
                break;
            }
            case DBC_CAST_TYPE_QUAL: {
                qualifiers |= node->flags;
                break;
            }
            case DBC_CAST_TYPE_NUM_MOD: {
                if (node->data.typeflags.flags == DBC_CTYPE_FLAG_LONG) {
                    if (numeric & DBC_CTYPE_FLAG_LONG) {
                        numeric &= ~DBC_CTYPE_FLAG_LONG;
                        numeric |= DBC_CTYPE_FLAG_LONG_LONG;
                    }
                    else {
                        numeric |= DBC_CTYPE_FLAG_LONG;
                    }
                }
                else {
                    numeric |= node->data.typeflags.flags;
                }
                break;
            }
        }
    }

    DBCCASTNode typenode = type ? *type : (DBCCASTNode){ .type = DBC_CAST_TYPE };
    typenode.flags |= qualifiers;

    strview typeName =
        type ?
            dbc_strviewFrom(parser->types[type->data.type.typeno].name) :
            dbc_sv("int");

    dbc_cparDiscardNodes(parser, count);

    uint64_t typeno = UINT64_MAX;
    for(size_t i = 0; i < parser->typeCount; i++) {
        DBCCTypeInfo* tinfo = &parser->types[i];
        DBCCTypeFlags tflags = dbc_ctypeNumericComp(tinfo->flags);

        if (dbc_strequal(tinfo->name, &typeName) && tflags == numeric) {
            typeno = i;
            break;
        }
    }

    if (typeno == UINT64_MAX) {
        return dbc_cparErr(parser, ERR_PARSE_FAIL, "Couldn't find type with flags: {uint32_t} {strview*}", (uint32_t)numeric, &typeName);
    }

    typenode.data.type.typeno = typeno;

    ssize_t newType = dbc_cparMakeNode(parser, DBC_CAST_TYPE);
    parser->nodes[newType] = typenode;

    return ERR_SUCCESS;
}

ErrorCode dbc_cshapePointer(DBCCParser* parser) {
    size_t end = parser->nodeCount - 1;
    size_t start = end;

    while(start > 0 && parser->nodes[start].type == DBC_CAST_TYPE_QUAL) {
        start--;
    }

    if (parser->nodes[start].type != DBC_CAST_POINTER) {
        return dbc_cparErr(parser, ERR_PARSE_FAIL, "Shaping operation on pointer, but range doesn't start with pointer?");
    }

    size_t count = end - start;
    if (count == 0) { return ERR_SUCCESS; } // No qualifiers present

    DBCCASTNode* pointer = &parser->nodes[start];

    start++;
    end++;

    for(size_t i = start; i < end; i++) {
        pointer->flags |= parser->nodes[i].flags;
    }

    dbc_cparDiscardNodes(parser, count);

    return ERR_SUCCESS;
}



void dbc_cparseFunctionAbstractDeclarator(DBCCParser* parser);
void dbc_cparseArrayAbstractDeclarator(DBCCParser* parser);
void dbc_cparseDirectAbstractDeclarator(DBCCParser* parser);
void dbc_cparseAbstractDeclarator(DBCCParser* parser);


void dbc_cparseTypeName(DBCCParser* parser);
void dbc_cparseParameterDeclaration(DBCCParser* parser);
void dbc_cparseParameterList(DBCCParser* parser);
void dbc_cparseParameterTypeList(DBCCParser* parser);
void dbc_cparseArrayDeclarator(DBCCParser* parser);
void dbc_cparseFunctionDeclarator(DBCCParser* parser);
void dbc_cparseTypeQualifierList(DBCCParser* parser);
void dbc_cparseDirectDeclarator(DBCCParser* parser);
void dbc_cparsePointer(DBCCParser* parser);
void dbc_cparseInitializer(DBCCParser* parser);
void dbc_cparseDeclarator(DBCCParser* parser);
void dbc_cparseInitDeclarator(DBCCParser* parser);
void dbc_cparseInitDeclaratorList(DBCCParser* parser);
void dbc_cparseAlignmentSpec(DBCCParser* parser);
void dbc_cparseTypeQual(DBCCParser* parser);
void dbc_cparseTypeSpec(DBCCParser* parser);
void dbc_cparseFunctionSpec(DBCCParser* parser);
void dbc_cparseTypeSpecQual(DBCCParser* parser);
void dbc_cparseStorageClassSpec(DBCCParser* parser);
void dbc_cparseDeclSpec(DBCCParser* parser);
void dbc_cparseDeclSpecs(DBCCParser* parser);
void dbc_cparseAttribSpecSeq(DBCCParser* parser);
void dbc_cparseFunctionDefinition(DBCCParser* parser);
void dbc_cparseDeclaration(DBCCParser* parser);
void dbc_cparseExternalDecl(DBCCParser* parser);
void dbc_cparseTranslationUnit(DBCCParser* parser);



/* Legend
 *
 * Speculative - This is a speculative function. Calling it can't produce an error directly (though
 * its children may). Instead, it backtracks.
 *
 * Partial - This is a partial commit function. It may backtrack early, but after some
 * threshold has passed, it has locked into that rule, and any failure after that point
 * is treated as an error.
 *
 * Commit - This function assumes an exact series of rules/tokens. Any deviation is considered an error.
 *
 * [0] - This function produces no nodes under any circumstances
 * [0, 1] - This function produces zero or one nodes
 * [1] - etc
 * [0, n] - This function produces between zero and an arbitrary number of nodes
*/

void dbc_cparseStructOrUnion(DBCCParser* parser) {
    DBCCToken* tok = parser->input->peek(parser->input, 0);

    if (tok->type != DBC_CTOK_IDENTIFIER) {
        parser->matched = false;
        parser->produced = 0;
        return;
    }

    if (dbc_strequal(tok->content, "struct")) {

    }
    else if (dbc_strequal(tok->content, "union")) {
        
    }
}

void dbc_cparseFunctionAbstractDeclarator(DBCCParser* parser) {

}

void dbc_cparseArrayAbstractDeclarator(DBCCParser* parser) {
    dbc_cparErr(parser, ERR_NOT_IMPLEMENTED, "Array abstract declarator not implemented");
}

void dbc_cparseDirectAbstractDeclarator(DBCCParser* parser) {
    dbc_cparCheckpoint(parser);
    size_t initial = parser->nodeCount;

    DBCCToken* tok = parser->input->peek(parser->input, 0);

    if (tok->type == DBC_CTOK_LPAREN) {
        parser->input->discard(parser->input, 1);

        dbc_cparseAbstractDeclarator(parser);
        if (!parser->matched) {
            dbc_cparRollback(parser);
            parser->matched = false;
            parser->produced = 0;
            return;
        }

        tok = parser->input->peek(parser->input, 0);
        if (tok->type != DBC_CTOK_RPAREN) {
            dbc_cparErr(parser, ERR_PARSE_FAIL, "Missing closing parentheses on the abstract declarator");
            return;
        }

        parser->input->discard(parser->input, 1);

        parser->matched = true;
        parser->produced = parser->nodeCount - initial;
        dbc_cparCheckDone(parser);
        return;
    }

    dbc_cparseArrayAbstractDeclarator(parser);
    if (parser->matched) {
        dbc_cparseAttribSpecSeq(parser);

        parser->matched = true;
        parser->produced = parser->nodeCount - initial;
        dbc_cparCheckDone(parser);
        return;
    }

    dbc_cparseFunctionAbstractDeclarator(parser);
    if (parser->matched) {
        dbc_cparseAttribSpecSeq(parser);

        parser->matched = true;
        parser->produced = parser->nodeCount - initial;
        dbc_cparCheckDone(parser);
        return;
    }

    dbc_cparRollback(parser);
    parser->matched = false;
    parser->produced = 0;
}

void dbc_cparseAbstractDeclarator(DBCCParser* parser) {
    size_t initial = parser->nodeCount;

    bool either = false;

    dbc_cparsePointer(parser);
    either = either || parser->matched;

    dbc_cparseDirectAbstractDeclarator(parser);
    either = either || parser->matched;

    parser->matched = either;
    parser->produced = either ? parser->nodeCount - initial : 0;
}

// Speculative [0, n]
void dbc_cparseSpecQualList(DBCCParser* parser) {
    size_t initial = parser->nodeCount;

    dbc_cparseTypeSpecQual(parser);
    if (!parser->matched) {
        parser->matched = false;
        parser->produced = 0;
        return;
    }

    dbc_cparseAttribSpecSeq(parser);

    while (true){
        dbc_cparseTypeSpecQual(parser);
        if (!parser->matched) { break; }

        dbc_cparseAttribSpecSeq(parser);
    }

    parser->matched = true;
    parser->produced = parser->nodeCount - initial;
}

void dbc_cparseTypeName(DBCCParser* parser) {
    size_t initial = parser->nodeCount;

    dbc_cparseSpecQualList(parser);
    if (!parser->matched) {
        parser->matched = false;
        parser->produced = 0;
        return;
    }

    // Optional
    dbc_cparseAbstractDeclarator(parser);

    parser->matched = true;
    parser->produced = parser->nodeCount - initial;
}

// Partial [0, 1]
void dbc_cparseAtomicTypeSpec(DBCCParser* parser) {
    DBCCToken* tok = parser->input->peek(parser->input, 0);
    if (!dbc_strequal(tok->content, dbc_sv("_Atomic"))) {
        parser->matched = false;
        parser->produced = 0;
        return;
    }

    dbc_cparCheckpoint(parser);
    parser->input->discard(parser->input, 1);

    tok = parser->input->peek(parser->input, 0);

    if (tok->type != DBC_CTOK_LPAREN) {
        dbc_cparRollback(parser);
        parser->matched = false;
        parser->produced = 0;
        return;
    }

    parser->input->discard(parser->input, 1);


    dbc_cparseTypeName(parser);

    tok = parser->input->peek(parser->input, 0);

    if (tok->type != DBC_CTOK_RPAREN) {
        dbc_cparErr(parser, ERR_PARSE_FAIL, "_Atomic() type specifier must have a terminating left parentheses");
        return;
    }

    parser->input->discard(parser->input, 1);

    DBCCASTNode* prev = dbc_cparPreceding(parser, 1);
    if (!prev->type == DBC_CAST_TYPE) {
        dbc_cparErr(parser, ERR_PARSE_FAIL, "_Atomic() type specifier must contain a type name");
        return;
    }

    dbc_cparCheckDone(parser);

    prev->flags |= DBC_CAST_FLAG_ATOMIC;
    parser->matched = true;
    // parser.produced forward from parseTypeName
}


void dbc_cparseStructOrUnionSpec(DBCCParser* parser) {

}

void dbc_cparseParameterDeclaration(DBCCParser* parser) {
    ErrorCode code;
    dbc_cparMakeNode(parser, DBC_CAST_PARAM_DECL);

    dbc_cparseAttribSpecSeq(parser);

    dbc_cparseDeclSpecs(parser);
    if (parser->matched) {
        try(dbc_cshapeType(parser)) {
            dbc_cparErr(parser, code, "Failed to shape parameter type");
            return;
        }
    }


    dbc_cparseDeclarator(parser);
    if (parser->matched) { return; }

    //dbc_cparseAbstractDeclarator(parser);
}

// Speculative [1, N]
void dbc_cparseParameterList(DBCCParser* parser) {
    size_t initial = parser->nodeCount;

    dbc_cparseParameterDeclaration(parser);
    if (!parser->matched) { return; }

    while(true) {
        dbc_cparCheckpoint(parser);
        DBCCToken* tok = parser->input->peek(parser->input, 0);
        if (tok->type != DBC_CTOK_COMMA) { break; }

        parser->input->discard(parser->input, 1);
        dbc_cparseParameterDeclaration(parser);

        if (parser->matched) { dbc_cparCheckDone(parser); }
        else { dbc_cparRollback(parser); break; }
    }

    parser->produced = parser->nodeCount - initial;
    parser->matched = parser->produced > 0;
}

// Commit [0] - appends all to parent paramlist
void dbc_cparseParameterTypeList(DBCCParser* parser) {
    DBCCASTNode* prev = dbc_cparPreceding(parser, 1);

    if (!prev || prev->type != DBC_CAST_PARAMLIST) {
        dbc_cparErr(parser, ERR_LOGIC_TRAP, "Parameter with no paramlist?");
        return;
    }

    DBCCToken* tok = parser->input->peek(parser->input, 0);
    if (tok->type == DBC_CTOK_VARARG) {
        dbc_cparMakeNode(parser, DBC_CAST_VARARG);

        dbc_cparPopChildren(parser, 1, prev);
        parser->matched = true;
        parser->produced = 0;
        return;
    }

    size_t initial = parser->nodeCount;
    dbc_cparseParameterList(parser);

    DBCCToken* possibleComma = parser->input->peek(parser->input, 0);
    DBCCToken* possibleVar = parser->input->peek(parser->input, 1);

    if (possibleComma->type == DBC_CTOK_COMMA && possibleVar->type == DBC_CTOK_VARARG) {
        parser->input->discard(parser->input, 2);
        dbc_cparMakeNode(parser, DBC_CAST_VARARG);
    }

    parser->matched = true;
    parser->produced = parser->nodeCount - initial;
}

void dbc_cparseArrayDeclarator(DBCCParser* parser) {
    parser->matched = false;
    parser->produced = 0;
}

// Speculative [0, 1]
void dbc_cparseFunctionDeclarator(DBCCParser* parser) {

    DBCCToken* lparen = parser->input->peek(parser->input, 0);
    if (lparen->type != DBC_CTOK_LPAREN) {
        parser->matched = false;
        parser->produced = 0;
        return;
    }

    dbc_cparCheckpoint(parser);

    parser->input->discard(parser->input, 1);
    DBCCToken* next = parser->input->peek(parser->input, 0);

    if (next->type == DBC_CTOK_RPAREN) {
        dbc_cparCheckDone(parser);
        parser->input->discard(parser->input, 1);
        parser->matched = true;
        parser->produced = 0;
        return;
    }

    ssize_t paramlist = dbc_cparMakeNode(parser, DBC_CAST_PARAMLIST);
    size_t initial = parser->nodeCount;

    dbc_cparseParameterTypeList(parser);
    if (!parser->matched) {
        dbc_cparRollback(parser);
        parser->matched = false;
        parser->produced = 0;
        return;
    }

    next = parser->input->peek(parser->input, 0);

    if (next->type != DBC_CTOK_RPAREN) {
        dbc_cparRollback(parser);
        parser->matched = false;
        parser->produced = 0;
        return;
    }
    else {
        parser->input->discard(parser->input, 1);
    }

    dbc_cparCheckDone(parser);
    size_t children = parser->nodeCount - initial;
    dbc_cparPopChildren(parser, children, &parser->nodes[paramlist]);

    parser->matched = true;
    parser->produced = 1;
}

// Produces [0], sets state.typeQualifiers
void dbc_cparseTypeQualifierList(DBCCParser* parser) {
    size_t initial = 0;

    do {
        dbc_cparseTypeQual(parser);
    } while(parser->matched);

    parser->produced = parser->nodeCount - initial;
    parser->matched = parser->produced > 0;
}

// Partial [0], disambiguates parent declaration, appends children to that node
void dbc_cparseDirectDeclarator(DBCCParser* parser) {
    ErrorCode code;
    DBCCToken* tok = parser->input->peek(parser->input, 0);

    bool matchedAny = false;

    if (tok->type == DBC_CTOK_IDENTIFIER) {
        ssize_t declid = dbc_cparMakeNode(parser, DBC_CAST_IDENTIFIER);
        parser->nodes[declid].data.identifier.identifier = tok;
        parser->input->discard(parser->input, 1);

        matchedAny = parser->matched = true;
        parser->produced = 1;
    }
    else if (tok->type == DBC_CTOK_LPAREN) { // ( declarator )
        dbc_cparCheckpoint(parser);
        parser->input->discard(parser->input, 1);

        dbc_cparseDeclarator(parser);
        if (!parser->matched) {
            dbc_cparRollback(parser);
        }
        else {
            tok = parser->input->peek(parser->input, 0);
            if (tok->type != DBC_CTOK_RPAREN) {
                dbc_cparRollback(parser);
            }
            else {
                parser->input->discard(parser->input, 1);
                dbc_cparCheckDone(parser);
                matchedAny = true;
                // produced forwarded from declarator
            }
        }
    }

    if (!matchedAny) {
        parser->matched = false;
        parser->produced = 0;
        return;
    }

    DBCCASTNode* prevDecl = dbc_cparPrevDecl(parser);
    if (!prevDecl) {
        dbc_cparErr(parser, ERR_LOGIC_TRAP, "No previous declaration before parsing direct declarator");
        return;
    }

    static const DBCCASTNodeType allowedDeclKinds[] = {
        DBC_CAST_TYPEDEF_DECL,
        DBC_CAST_UNKNOWN_DECL,
        DBC_CAST_PARAM_DECL
    };

    bool matches;
    dbc_matches(prevDecl->type, allowedDeclKinds, matches);

    if (!matches) {
        dbc_cparErr(parser, ERR_INVALID_STATE, "Declaration preceding direct declarator is of invalid type");
        return;
    }

    if (prevDecl->type == DBC_CAST_TYPEDEF_DECL) {
        try(dbc_cshapeTypedef(parser)) {
            dbc_cparErr(parser, code, "Failed to shape typedef");
            return;
        }

        parser->matched = true;
        parser->produced = 0;
        return;
    }

    tok = parser->input->peek(parser->input, 0);

    if (tok->type == DBC_CTOK_LSQUARE) { // array decl!
        dbc_cparseArrayDeclarator(parser);
        // TODO
    }
    else if (tok->type == DBC_CTOK_LPAREN) { // func decl!
        dbc_cparseFunctionDeclarator(parser);
        try(dbc_cshapeFunction(parser)) {
            dbc_cparErr(parser, code, "Failed to shape typedef");
            return;
        }
    }
    else { // var or param decl!
        try(dbc_cshapeVarOrParam(parser)) {
            dbc_cparErr(parser, code, "Failed to shape var/param");
            return;
        }
    }

    parser->matched = true;
    parser->produced = 0;
}

// produces [0, 1] - 0 if parent is pointer, 1 otherwise
void dbc_cparsePointer(DBCCParser* parser) {
    DBCCToken* possiblePointer = parser->input->peek(parser->input, 0);

    if (possiblePointer->type != DBC_CTOK_ASTERISK) {
        parser->matched = false;
        parser->produced = 0;
        return;
    }

    parser->input->discard(parser->input, 1);
    ssize_t ptr = dbc_cparMakeNode(parser, DBC_CAST_POINTER);

    dbc_cparseAttribSpecSeq(parser);
    if (parser->matched) {
        // TODO: how are attributes bubbled?
    }

    dbc_cparseTypeQualifierList(parser);
    dbc_cshapePointer(parser);
    dbc_cparsePointer(parser);

    DBCCASTNode* parent = dbc_cparPreceding(parser, 2);

    if (parent->type == DBC_CAST_POINTER) {
        dbc_cparPopChildren(parser, 1, parent);
        parser->produced = 0;
    }
    else {
        parser->produced = 1;
    }

    parser->matched = true;
}

void dbc_cparseInitializer(DBCCParser* parser) {
    // TODO: initializer
    parser->matched = false;
    parser->produced = 0;
}

void dbc_cparseDeclarator(DBCCParser* parser) {
    dbc_cparsePointer(parser); // optional
    dbc_cparseDirectDeclarator(parser);
}

void dbc_cparseInitDeclarator(DBCCParser* parser) {
    size_t initial = parser->nodeCount;

    dbc_cparseDeclarator(parser);
    if (!parser->matched) { return; }

    DBCCToken* tok = parser->input->peek(parser->input, 0);

    if (tok->type == DBC_CTOK_EQUAL) {
        parser->input->discard(parser->input, 1);

        // TODO: this probably shouldn't forward the nodes, and instead construct an assigment node
        dbc_cparseInitializer(parser);
        if (!parser->matched) {
            dbc_cparErr(parser, ERR_PARSE_FAIL, "Declaration followed by assignment, but no initializer");
            return;
        }
    }

    parser->matched = true;
    parser->produced = parser->nodeCount - initial;
}

void dbc_cparseInitDeclaratorList(DBCCParser* parser) {
    size_t initial = parser->nodeCount;

    dbc_cparseInitDeclarator(parser);
    if (!parser->matched) { return; }

    DBCCToken* tok = NULL;

    while(true) {
        tok = parser->input->peek(parser->input, 0);
        if (tok->type != DBC_CTOK_COMMA) { break; }

        parser->input->discard(parser->input, 1);
        dbc_cparseInitDeclarator(parser);
        if (!parser->matched) { break; }
    }

    parser->matched = true;
    parser->produced = parser->nodeCount - initial;
}

void dbc_cparseAlignmentSpec(DBCCParser* parser) {
    // TODO: alignment spcefiers
    parser->matched = false;
    parser->produced = 0;
}

void dbc_cparseTypeQual(DBCCParser* parser) {
    static const strview vals[] = {
        dbc_static_sv("const"),
        dbc_static_sv("restrict"),
        dbc_static_sv("volatile"),
        dbc_static_sv("_Atomic"),
    };

    DBCCToken* tok = parser->input->peek(parser->input, 0);

    for(size_t i = 0; i < arraylen(vals); i++) {
        if (dbc_strequal(tok->content, vals[i])) {
            parser->input->discard(parser->input, 1);

            ssize_t id = dbc_cparMakeNode(parser, DBC_CAST_TYPE_QUAL);
            DBCCASTNode* node = &parser->nodes[id];

            switch(i) {
                case 0: node->flags |= DBC_CAST_FLAG_CONST; break;
                case 1: node->flags |= DBC_CAST_FLAG_RESTRICT; break;
                case 2: node->flags |= DBC_CAST_FLAG_VOLATILE; break;
                case 3: node->flags |= DBC_CAST_FLAG_ATOMIC; break;
            }

            parser->matched = true;
            parser->produced = 1;
            return;
        }
    }

    parser->matched = false;
    parser->produced = 0;
}

void dbc_cparseTypeSpec(DBCCParser* parser) {
    DBCCToken* tok = parser->input->peek(parser->input, 0);

    static const strview numericmodifiers[] = {
        dbc_static_sv("signed"),
        dbc_static_sv("unsigned"),
        dbc_static_sv("short"),
        dbc_static_sv("long"),
        dbc_static_sv("_Complex"),
        dbc_static_sv("_Imaginary"),
    };

    for(size_t i = 0; i < arraylen(numericmodifiers); i++) {
        if (dbc_strequal(tok->content, numericmodifiers[i])) {
            ssize_t id = dbc_cparMakeNode(parser, DBC_CAST_TYPE_NUM_MOD);
            DBCCASTNode* node = &parser->nodes[id];
            switch(i) {
                case 0: {
                    node->data.typeflags.flags |= DBC_CTYPE_FLAG_SIGNED;
                    break;
                }
                case 1: {
                    node->data.typeflags.flags |= DBC_CTYPE_FLAG_UNSIGNED;
                    break;
                }
                case 2: {
                    node->data.typeflags.flags |= DBC_CTYPE_FLAG_SHORT;
                    break;
                }
                case 3: {
                    if (node->data.typeflags.flags & DBC_CTYPE_FLAG_LONG) {
                        node->data.typeflags.flags &= DBC_CTYPE_FLAG_LONG;
                        node->data.typeflags.flags |= DBC_CTYPE_FLAG_LONG_LONG;
                    }
                    else {
                        node->data.typeflags.flags |= DBC_CTYPE_FLAG_LONG;
                    }
                    break;
                }
                case 4: {
                    node->data.typeflags.flags |= DBC_CTYPE_FLAG_COMPLEX;
                    break;
                }
                case 5: {
                    node->data.typeflags.flags |= DBC_CTYPE_FLAG_IMAGINARY;
                    break;
                }
            }

            parser->input->discard(parser->input, 1);
            parser->matched = true;
            parser->produced = 1;
            return;
        }
    }


    // We only emit base types at this stage, modified types are fixed up later
    for(size_t i = 0; i < parser->typeCount; i++) {
        if (parser->types[i].flags & DBC_CTYPE_FLAG_BASETYPE == 0) { break; }

        if (dbc_strequal(tok->content, parser->types[i].name)) {
            parser->input->discard(parser->input, 1);

            DBCCASTNode* typenode = &parser->nodes[dbc_cparMakeNode(parser, DBC_CAST_TYPE)];
            typenode->data.type.typeno = i;

            parser->matched = true;
            parser->produced = 1;
            return;
        }
    }

    // TODO: atomics/structs/unions/enums/typedefs/typeof

    parser->matched = false;
    parser->produced = 0;
}

void dbc_cparseFunctionSpec(DBCCParser* parser) {
    static const strview vals[] = {
        dbc_static_sv("inline"),
        dbc_static_sv("_Noreturn"),
    };

    DBCCToken* tok = parser->input->peek(parser->input, 0);

    for(size_t i = 0; i < arraylen(vals); i++) {
        if (dbc_strequal(tok->content, vals[i])) {
            parser->input->discard(parser->input, 1);

            DBCCASTNode* precedingDecl = dbc_cparPrevDecl(parser);
            if (!precedingDecl) {
                dbc_cparErr(parser, ERR_LOGIC_TRAP, "No preceding decl before function spec?");
            }

            switch(i) {
                case 0: precedingDecl->flags |= DBC_CAST_FLAG_INLINE; break;
                case 1: precedingDecl->flags |= DBC_CAST_FLAG_NORETURN; break;
            }

            parser->matched = true;
            parser->produced = 0;
            return;
        }
    }

    parser->matched = false;
    parser->produced = 0;
}

void dbc_cparseTypeSpecQual(DBCCParser* parser) {
    dbc_cparseTypeSpec(parser);
    if (parser->matched) { return; }

    dbc_cparseTypeQual(parser);
    if (parser->matched) { return; }

    dbc_cparseAlignmentSpec(parser);
    if (parser->matched) { return; }

    parser->matched = false;
    parser->produced = 0;
}

void dbc_cparseStorageClassSpec(DBCCParser* parser) {
    static const strview values[] = {
        dbc_static_sv("auto"),
        dbc_static_sv("extern"),
        dbc_static_sv("register"),
        dbc_static_sv("static"),
        dbc_static_sv("typedef"),
        dbc_static_sv("constexpr"),
        dbc_static_sv("thread_local"),
    };

    DBCCToken* tok = parser->input->peek(parser->input, 0);

    for(size_t i = 0; i < arraylen(values); i++) {
        if (dbc_strequal(tok->content, values[i])) {

            DBCCASTNode* precedingDecl = dbc_cparPrevDecl(parser);
            if (!precedingDecl) {
                dbc_cparErr(parser, ERR_LOGIC_TRAP, "No preceding decl before storage class?");
            }

            switch(i) {
                case 0: precedingDecl->flags |= DBC_CAST_FLAG_AUTO; break;
                case 1: precedingDecl->flags |= DBC_CAST_FLAG_EXTERN; break;
                case 2: precedingDecl->flags |= DBC_CAST_FLAG_REGISTER; break;
                case 3: precedingDecl->flags |= DBC_CAST_FLAG_STATIC; break;
                case 4: precedingDecl->type = DBC_CAST_TYPEDEF_DECL; break;;
                case 5: precedingDecl->flags |= DBC_CAST_FLAG_CONSTEXPR; break;
                case 6: precedingDecl->flags |= DBC_CAST_FLAG_THREAD_LOCAL; break;
            }

            parser->input->discard(parser->input, 1);
            parser->matched = true;
            parser->produced = 0;
            return;
        }
    }

    parser->matched = false;
    parser->produced = 0;
}

void dbc_cparseDeclSpec(DBCCParser* parser) {
    dbc_cparseStorageClassSpec(parser);
    if (parser->matched) { return; }

    dbc_cparseTypeSpecQual(parser);
    if (parser->matched) { return; }

    dbc_cparseFunctionSpec(parser);
    if (parser->matched) { return; }

    parser->matched = false;
    parser->produced = 0;
}

void dbc_cparseDeclSpecs(DBCCParser* parser) {
    size_t initial = parser->nodeCount;

    dbc_cparseDeclSpec(parser);
    if (!parser->matched || parser->code) {
        parser->matched = false;
        parser->produced = 0;
        return;
    }

    while(true) {
        dbc_cparseAttribSpecSeq(parser);
        if (parser->code) { break;}

        dbc_cparseDeclSpec(parser);
        if (!parser->matched || parser->code) { break;}
    }

    parser->matched = true;
    parser->produced = parser->nodeCount - initial;
}

void dbc_cparseAttribSpecSeq(DBCCParser* parser) {
    parser->matched = false; // TODO: implement this
}

void dbc_cparseFunctionDefinition(DBCCParser* parser) {
    parser->matched = false; // TODO: implement this
}

void dbc_cparseDeclaration(DBCCParser* parser) {
    ErrorCode code;
    size_t initial = parser->nodeCount;

    dbc_cparCheckpoint(parser);

    DBCCToken* maybeDoc = parser->input->peek(parser->input, 0);

    ssize_t decl = dbc_cparMakeNode(parser, DBC_CAST_UNKNOWN_DECL);

    if (maybeDoc->type == DBC_CTOK_DOCCOMMENT) {
        parser->doccomment = maybeDoc;
        parser->nodes[decl].metadata.doccomment = maybeDoc;
        parser->input->discard(parser->input, 1);
    }

    dbc_cparseDeclSpecs(parser);
    if (parser->matched) {
        try(dbc_cshapeType(parser)) {
            dbc_cparErr(parser, code, "Failed to shape type");
            return;
        }

        dbc_cparseInitDeclaratorList(parser); // optional on this path

        DBCCToken* tok = parser->input->peek(parser->input, 0);
        if (tok->type != DBC_CTOK_SEMICOLON) {
            dbc_cparErr(parser, ERR_PARSE_FAIL, "Unterminated declaration");
            return;
        }
        else {
            parser->input->discard(parser->input, 1);
        }

        dbc_cparCheckDone(parser);
        parser->matched = true;
        parser->produced = parser->nodeCount - initial;
        return;
    }

    dbc_cparseAttribSpecSeq(parser);
    if (parser->matched) {
        dbc_cparseDeclSpecs(parser);

        if (!parser->matched) {
            dbc_cparRollback(parser);
            parser->matched = false;
            parser->produced = 0;
            return;
        }

        try(dbc_cshapeType(parser)) {
            dbc_cparErr(parser, code, "Failed to shape type");
            return;
        }

        dbc_cparseInitDeclaratorList(parser);
        if (!parser->matched) {
            dbc_cparRollback(parser);
            parser->matched = false;
            parser->produced = 0;
            return;
        }

        DBCCToken* tok = parser->input->peek(parser->input, 0);
        if (tok->type != DBC_CTOK_SEMICOLON) {
            dbc_cparErr(parser, ERR_PARSE_FAIL, "Unterminated declaration");
            return;
        }
        else {
            parser->input->discard(parser->input, 1);
        }

        dbc_cparCheckDone(parser);
        parser->matched = true;
        parser->produced = parser->nodeCount - initial;
        return;
    }


    // TODO: static_asert decl, attribute-declaration

}

void dbc_cparseExternalDecl(DBCCParser* parser) {
    dbc_cparseFunctionDefinition(parser);
    if (parser->matched || parser->code) { return; }

    dbc_cparseDeclaration(parser);
    if (parser->matched || parser->code) { return; }

    parser->matched = false;
    parser->produced = 0;
}


void dbc_cparseTranslationUnit(DBCCParser* parser) {
    ssize_t tu = dbc_cparMakeNode(parser, DBC_CAST_TRANSLATION_UNIT);
    size_t initial = parser->nodeCount;

    do {
        dbc_cparCheckpoint(parser);

        dbc_cparseExternalDecl(parser);

        if (parser->matched) {
            dbc_cparCheckDone(parser);
        }
        else {
            dbc_cparRollback(parser);
            parser->matched = false;
        }
    } while(parser->matched);

    dbc_cparPopChildren(parser, parser->nodeCount - initial, &parser->nodes[tu]);

    parser->matched = true;
    parser->produced = 1;
}



DBCOptCASTNode dbc_cparParseTokens(DBCCParser* parser, const DBCCTokenArray* tokens) {
    ErrorCode code;

    dbc_cparReset(parser);

    try(dbc_ctokensExtend(&parser->srcStream.tokens, tokens)) {
        return (DBCOptCASTNode){ .code = code };
    }

    if (dbc_setjmp(parser->jmpbuf) == 0) {
        dbc_cparseTranslationUnit(parser);
    }

    if (parser->code && !parser->config.partialOutput) {
        // Can't really free the nodes, so
        return (DBCOptCASTNode){ .code = parser->code };
    }

    if (parser->nodeCount == 0) {
        return (DBCOptCASTNode){
            .code = dbc_cparErr(parser, ERR_INVALID_STATE, "Production rules didn't leave any nodes on the stack")
        };
    }
    else if (parser->nodeCount > 1) {
        DBC_WARN("More than one node produced, dropping all but the first");
    }

    DBCCASTNode* root = dbc_alloc(parser->outputAlloc, sizeof(DBCCASTNode));
    memcpy(root, parser->nodes, sizeof(*parser->nodes));

    return (DBCOptCASTNode){
        .valid = true,
        .value = root
    };
}

typedef struct {
    const char* name;
    size_t width, alignment;
    DBCCTypeFlags flags;
} statictypeinfo;

ErrorCode dbc_cparGenx86LinuxTypes(DBCCParser* parser) {
    static const statictypeinfo infos[] = {
        { "int", 4, 4 },
        { "void" },
        { "char", 1, 1 },
        { "bool", 1, 1, },
        { "_Bool", 1, 1, },
        { "float", 4, 4, },
        { "double", 8, 8, },
        { "_Decimal32", 4, 4 },
        { "_Decimal64", 8, 8 },
        { "_Decimal128", 16, 16 },
        { "char", 1, 1, DBC_CTYPE_FLAG_SIGNED },
        { "char", 1, 1, DBC_CTYPE_FLAG_UNSIGNED },
        { "int", 2, 2, DBC_CTYPE_FLAG_SHORT },
        { "int", 8, 8, DBC_CTYPE_FLAG_LONG },
        { "int", 8, 8, DBC_CTYPE_FLAG_LONG_LONG },
        { "int", 4, 4, DBC_CTYPE_FLAG_SIGNED },
        { "int", 4, 4, DBC_CTYPE_FLAG_UNSIGNED },
        { "int", 2, 2, DBC_CTYPE_FLAG_SHORT | DBC_CTYPE_FLAG_UNSIGNED },
        { "int", 8, 8, DBC_CTYPE_FLAG_LONG | DBC_CTYPE_FLAG_UNSIGNED },
        { "int", 8, 8, DBC_CTYPE_FLAG_LONG_LONG | DBC_CTYPE_FLAG_UNSIGNED },
        { "int", 2, 2, DBC_CTYPE_FLAG_SHORT | DBC_CTYPE_FLAG_SIGNED },
        { "int", 8, 8, DBC_CTYPE_FLAG_LONG | DBC_CTYPE_FLAG_SIGNED },
        { "int", 8, 8, DBC_CTYPE_FLAG_LONG_LONG | DBC_CTYPE_FLAG_SIGNED },
        { "float", 4, 4, DBC_CTYPE_FLAG_COMPLEX },
        { "float", 4, 4, DBC_CTYPE_FLAG_IMAGINARY },
        { "double", 8, 8, DBC_CTYPE_FLAG_COMPLEX },
        { "double", 8, 8, DBC_CTYPE_FLAG_IMAGINARY },
        { "double", 8, 8, DBC_CTYPE_FLAG_LONG },
        { "double", 8, 8, DBC_CTYPE_FLAG_LONG | DBC_CTYPE_FLAG_COMPLEX },
        { "double", 8, 8, DBC_CTYPE_FLAG_LONG | DBC_CTYPE_FLAG_IMAGINARY },
    };

    for(size_t i = 0; i < arraylen(infos); i++) {
        if (parser->typeCount >= parser->typeCap) {
            dbc_vecExpand(parser->a, parser->types, parser->typeCap) else {
                return ERR_ALLOC_FAIL;
            }
        }

        DBCCTypeInfo* tinfo = &parser->types[parser->typeCount++];

        tinfo->kind = DBC_CTYPE_PRIMITIVE;
        tinfo->alignment = infos[i].alignment;
        tinfo->width = infos[i].width;
        tinfo->flags = infos[i].flags | (infos[i].flags == 0 ? DBC_CTYPE_FLAG_BASETYPE : DBC_CTYPE_FLAG_EXTTYPE);
        tinfo->name = dbc_strdup(parser->a, infos[i].name);
    }

    return ERR_SUCCESS;
}

ErrorCode dbc_cparInit(DBCCParser* parser, DBCCCompiler* comp, const DBCCContext* ctx) {
    memset(parser, 0, sizeof(*parser));

    parser->a = ctx && ctx->alloc ? ctx->alloc : dbc_globalAllocator();
    parser->outputAlloc = comp->outputAllocator;
    parser->compiler = comp;

    parser->srcStream = dbc_ctokenStreamInit(parser->a);

    ErrorCode code;
    try(dbc_cparGenx86LinuxTypes(parser)) {
        return code;
    }

    dbc_cparReset(parser);
    return ERR_SUCCESS;
}

void dbc_cparReset(DBCCParser* parser) {
    dbc_ctokensClear(&parser->srcStream.tokens);
    parser->srcStream.pos = 0;

    parser->srcAPI = dbc_ctokenParseSourceInit(&parser->srcStream.base);
    parser->input = &parser->srcAPI.base;

    size_t i = 0;
    for(; i < parser->typeCount; i++) {
        if (!dbc_ctypeIsCompGen(parser->types[i].flags)) { break; }
    }

    for(size_t j = i; j < parser->typeCount; j++) {
        if (parser->types[j].name) {
            dbc_free(parser->types[j].name->allocator, parser->types[j].name);
            parser->types[j].name = NULL;
        }
    }
    parser->typeCount = i;

    parser->nodeCount = 0;
    memset(parser->nodes, 0, parser->nodeCap * sizeof(*parser->nodes));

    parser->chkCount = 0;
    memset(parser->checkpoints, 0, parser->chkCap * sizeof(*parser->checkpoints));
}

void dbc_cparDeinit(DBCCParser* parser) {
    dbc_ctokenStreamDeinit(&parser->srcStream);
    memset(parser, 0, sizeof(*parser));
}

ssize_t dbc_cparMakeNode(DBCCParser* parser, DBCCASTNodeType type) {
    if (parser->nodeCount >= parser->nodeCap) {
        dbc_vecExpand(parser->a, parser->nodes, parser->nodeCap) else {
            dbc_cparErr(parser, ERR_ALLOC_FAIL, "Failed to resize node array");
            return -1;
        }
    }

    ssize_t id = parser->nodeCount++;

    DBCCASTNode* node = &parser->nodes[id];
    memset(node, 0, sizeof(*node));
    node->type = type;

    return id;
}

DBCCTypeInfo* dbc_cparMakeType(DBCCParser* parser, strview name) {
    if (parser->typeCount >= parser->typeCap) {
        dbc_vecExpand(parser->a, parser->types, parser->typeCap) else {
            dbc_cparErr(parser, ERR_ALLOC_FAIL, "Failed to resize type array");
            return NULL;
        }
    }

    DBCCTypeInfo* tinfo = &parser->types[parser->typeCount++];

    if (!((tinfo->name = dbc_strdup(parser->a, name)))) {
        parser->typeCount--;
        dbc_cparErr(parser, ERR_ALLOC_FAIL, "Failed to duplicate type name");
        return NULL;
    }

    return tinfo;
}

ErrorCode dbc_cparPopChildren(DBCCParser* parser, size_t count, DBCCASTNode* parent) {
    PARAM_CHECK(parser && parent, return dbc_cparErr(parser, ERR_ILLEGAL_PARAMS, "Pop children null parser || null parent"); )

    if (count == 0) {
        parent->children = NULL;
        parent->childCount = 0;
        return ERR_SUCCESS;
    }

    if (count > parser->nodeCount) {
        return dbc_cparErr(parser, ERR_INVALID_STATE, "Pop children requested {size_t} nodes, but only {size_t} are available", count, parser->nodeCount);
    }

    DBCCASTNode* children = dbc_alloc(parser->outputAlloc, count * sizeof(DBCCASTNode));
    if (!children) {
        return dbc_cparErr(parser, ERR_ALLOC_FAIL, "Failed to allocate children array");
    }

    memcpy(children, &parser->nodes[parser->nodeCount - count], count * sizeof(*children));
    memset(&parser->nodes[parser->nodeCount - count], 0, count * sizeof(*parser->nodes));

    parser->nodeCount -= count;

    parent->children = children;
    parent->childCount = count;

    return ERR_SUCCESS;
}

ErrorCode dbc_cparErr(DBCCParser* parser, ErrorCode code, const char* msg, ...) {
    DBC_SCRATCH_PUSH();
    strbuf buf = dbc_strbufInit(dbc_scratchAllocator());

    va_list args;
    va_start(args, msg);
    dbc_vstrbufFormat(&buf, msg, &args);
    va_end(args);

    parser->matched = false;
    parser->produced = 0;
    parser->code = code;

    __dbc_ccompilerMakeError(parser->compiler, DBC_CERR_PARSE, dbc_strviewFrom(&buf));
    DBC_SCRATCH_POP();

    dbc_longjmp(parser->jmpbuf, 1);
    return ERR_UNREACHABLE;
}

void dbc_cparDiscardNodes(DBCCParser* parser, size_t count) {
    size_t toRemove = MIN(count, parser->nodeCount);

    if (toRemove > 0) {
        memset(&parser->nodes[parser->nodeCount - toRemove], 0, toRemove * sizeof(*parser->nodes));
        parser->nodeCount -= toRemove;
    }
}




ErrorCode dbc_cparCheckpoint(DBCCParser* parser) {
    if (parser->chkCount >= parser->chkCap) {
        dbc_vecExpand(parser->a, parser->checkpoints, parser->chkCap) else {
            return dbc_cparErr(parser, ERR_ALLOC_FAIL, "Failed to resize checkpoint array");
        }
    }

    parser->checkpoints[parser->chkCount++] = (DBCCParsingCheckpoint){
        .pos = parser->srcStream.pos,
        .nodeCount = parser->nodeCount,
        .produced = parser->produced,
        .matched = parser->matched
    };

    return ERR_SUCCESS;
}

void dbc_cparRollback(DBCCParser* parser) {
    if (parser->chkCount) {
        DBCCParsingCheckpoint* chk = &parser->checkpoints[parser->chkCount - 1];

        parser->nodeCount = chk->nodeCount;
        parser->srcStream.pos = chk->pos;
        parser->produced = chk->produced;
        parser->matched = chk->matched;

        parser->chkCount--;
    }
}

void dbc_cparCheckDone(DBCCParser* parser) {
    if (parser->chkCount) { parser->chkCount--; }
}


const char* dbc_castNodeTypeName(DBCCASTNodeType type) {
    switch(type) {
        case DBC_CAST_NONE: return "DBC_CAST_NONE";
        case DBC_CAST_TRANSLATION_UNIT: return "DBC_CAST_TRANSLATION_UNIT";
        case DBC_CAST_FUNCTION_DECL: return "DBC_CAST_FUNCTION_DECL";

        case DBC_CAST_STORAGE_SPEC: return "DBC_CAST_STORAGE_SPEC";
        case DBC_CAST_TYPE_QUAL: return "DBC_CAST_TYPE_QUAL";
        case DBC_CAST_TYPE_NUM_MOD: return "DBC_CAST_TYPE_NUM_MOD";

        case DBC_CAST_TYPE: return "DBC_CAST_TYPE";
        case DBC_CAST_POINTER: return "DBC_CAST_POINTER";
        case DBC_CAST_BLOCK: return "DBC_CAST_BLOCK";
        case DBC_CAST_PARAMETER: return "DBC_CAST_PARAMETER";
        case DBC_CAST_PARAMLIST: return "DBC_CAST_PARAMLIST";
        case DBC_CAST_IDENTIFIER: return "DBC_CAST_IDENTIFIER";
        case DBC_CAST_VARARG: return "DBC_CAST_VARARG";
        case DBC_CAST_PARAM_DECL: return "DBC_CAST_PARAMDECL";

        case DBC_CAST_UNKNOWN_DECL: return "DBC_CAST_UNKNOWN_DECL";
        case DBC_CAST_TYPEDEF_DECL: return "DBC_CAST_TYPEDEF_DECL";
        case DBC_CAST_VAR_DECL: return "DBC_CAST_VAR_DECL";
        case DBC_CAST_FUNC_DECL: return "DBC_CAST_FUNC_DECL";
        default: return "Unknown node type";
    }
}

void dbc_castPrintFlags(DBCCParser* parser, DBCCASTNode* node) {
    /* TODO: make this prettier
    size_t flagCount = 0;

    for(size_t i = 0; i < sizeof(node->flags) * 8; i++) {
        if (node->flags && (1u << i)) { flagCount++; }
    }

    for(size_t i = 0; i < sizeof(node->flags) * 8; i++) {

    }
    */

    if (node->flags & DBC_CAST_FLAG_CONST) { dbc_print("const !\\n"); }
    if (node->flags & DBC_CAST_FLAG_RESTRICT) { dbc_print("restrict !\\n"); }
    if (node->flags & DBC_CAST_FLAG_VOLATILE) { dbc_print("volatile !\\n"); }
    if (node->flags & DBC_CAST_FLAG_ATOMIC) { dbc_print("_Atomic !\\n"); }
    if (node->flags & DBC_CAST_FLAG_AUTO) { dbc_print("auto !\\n"); }
    if (node->flags & DBC_CAST_FLAG_EXTERN) { dbc_print("extern !\\n"); }
    if (node->flags & DBC_CAST_FLAG_REGISTER) { dbc_print("register !\\n"); }
    if (node->flags & DBC_CAST_FLAG_STATIC) { dbc_print("static !\\n"); }
    if (node->flags & DBC_CAST_FLAG_THREAD_LOCAL) { dbc_print("thread_local !\\n"); }
    if (node->flags & DBC_CAST_FLAG_CONSTEXPR) { dbc_print("constexpr !\\n"); }
    if (node->flags & DBC_CAST_FLAG_INLINE) { dbc_print("inline !\\n"); }
    if (node->flags & DBC_CAST_FLAG_NORETURN) { dbc_print("_Noreturn !\\n"); }
}

void dbc_castPrintTypeFlags(const DBCCTypeInfo* tinfo) {
    if (tinfo->flags & DBC_CTYPE_FLAG_SIGNED) { dbc_print("signed !\\n"); }
    if (tinfo->flags & DBC_CTYPE_FLAG_UNSIGNED) { dbc_print("unsigned !\\n"); }
    if (tinfo->flags & DBC_CTYPE_FLAG_SHORT) { dbc_print("short !\\n"); }
    if (tinfo->flags & DBC_CTYPE_FLAG_LONG) { dbc_print("long !\\n"); }
    if (tinfo->flags & DBC_CTYPE_FLAG_LONG_LONG) { dbc_print("long long !\\n"); }
    if (tinfo->flags & DBC_CTYPE_FLAG_COMPLEX) { dbc_print("complex !\\n"); }
    if (tinfo->flags & DBC_CTYPE_FLAG_IMAGINARY) { dbc_print("imaginary !\\n"); }
}

void dbc_castPrintRecurse(DBCCParser* parser, DBCCASTNode* node, size_t depth) {
    if (node->metadata.doccomment) {
        strtoken tok = dbc_strtok(node->metadata.doccomment->content, "\n");

        while(tok.data) {
            for(size_t i = 0; i < depth; i++) { dbc_print("\t!\\n"); }
            dbc_print("{strview*}", &tok);

            tok = dbc_strtokNext("\n", &tok);
        }
    }

    for(size_t i = 0; i < depth; i++) { dbc_print("\t!\\n"); }
    dbc_print("{char*} !\\n", dbc_castNodeTypeName(node->type));
    dbc_castPrintFlags(parser, node);

    switch(node->type) {
        case DBC_CAST_TYPE: {
            if (node->data.type.displayName) {
                dbc_print("{str*}!\\n", node->data.type.displayName);
            }
            else {
                DBCCTypeInfo* tinfo = &parser->types[node->data.type.typeno];
                dbc_castPrintTypeFlags(tinfo);
                dbc_print("{str*}!\\n", tinfo->name);
            }

            break;
        }
        case DBC_CAST_IDENTIFIER: {
            dbc_print("{str*}!\\n", node->data.identifier.identifier->content);
            break;
        }
        default: break;
    }

    dbc_print("");

    for(size_t i = 0; i < node->childCount; i++) {
        dbc_castPrintRecurse(parser, &node->children[i], depth + 1);
    }
}

void dbc_castPrint(DBCCCompiler* compiler, DBCCASTNode* node) {
    dbc_castPrintRecurse(&compiler->parser, node, 0);
}

DBCCASTNode* dbc_cparPreceding(DBCCParser* parser, size_t amountBack) {
    if (amountBack > parser->nodeCount) { return NULL; }
    return &parser->nodes[parser->nodeCount - amountBack];
}

DBCCASTNode* dbc_cparFirstOfType(DBCCParser* parser, DBCCASTNodeType type) {
    for(ssize_t i = parser->nodeCount - 1; i >= 0; i--) {
        if (parser->nodes[i].type == type) {
            return &parser->nodes[i];
        }
    }

    return NULL;
}

ssize_t dbc_cpareMakeDefaultType(DBCCParser* parser) {
    ssize_t id = dbc_cparMakeNode(parser, DBC_CAST_TYPE);
    parser->nodes[id].data.type.typeno = 3;
    return id;
}

bool dbc_castNodeIsDeclKind(DBCCASTNodeType type) {
    return
        type == DBC_CAST_UNKNOWN_DECL ||
        type == DBC_CAST_VAR_DECL ||
        type == DBC_CAST_FUNC_DECL ||
        type == DBC_CAST_STRUCT_DECL ||
        type == DBC_CAST_PARAM_DECL ||
        type == DBC_CAST_TYPEDEF_DECL;
}

DBCCASTNode* dbc_cparPrevDecl(DBCCParser* parser) {
    for(size_t i = 1; i <= parser->nodeCount; i++) {
        DBCCASTNode* node = &parser->nodes[parser->nodeCount - i];
        if (dbc_castNodeIsDeclKind(node->type)) {
            return node;
        }
    }

    return NULL;
}

ErrorCode dbc_cparSpliceChildren(DBCCParser* parser, size_t start, size_t count, DBCCASTNode* parent) {
    PARAM_CHECK(parser && parent, return dbc_cparErr(parser, ERR_ILLEGAL_PARAMS, "Splice children null parser || null parent"); )

    if (count == 0) {
        parent->children = NULL;
        parent->childCount = 0;
        return ERR_SUCCESS;
    }

    size_t remain = dbc_satSubus(parser->nodeCount, start);

    if (count > remain) {
        return dbc_cparErr(parser, ERR_INVALID_STATE, "Splice children requested {size_t} nodes, but only {size_t} are available after position {size_t}", count, remain, start);
    }

    DBCCASTNode* children = dbc_alloc(parser->outputAlloc, count * sizeof(DBCCASTNode));
    if (!children) {
        return dbc_cparErr(parser, ERR_ALLOC_FAIL, "Failed to allocate children array");
    }


    size_t trailing = parser->nodeCount - start - 1; // -1 because we just consumed 1

    // Set up children array
    memcpy(children, &parser->nodes[start], count * sizeof(*children));
    parent->children = children;
    parent->childCount = count;

    // Slide over trailing, to close the hole
    memcpy(&parser->nodes[start], &parser->nodes[start + 1], trailing * sizeof(*parser->nodes));

    // Set the now duplicated slots to zero to mark unsused
    memset(&parser->nodes[parser->nodeCount - count], 0, count * sizeof(*parser->nodes));
    parser->nodeCount -= count;

    return ERR_SUCCESS;
}

void dbc_cparSwapNodes(DBCCParser* parser, size_t first, size_t second) {
    DBC_ASSERT(first < parser->nodeCount && second < parser->nodeCount, "Swapping out of range, would break contiguity");
    DBCCASTNode temp = parser->nodes[first];
    parser->nodes[first] = parser->nodes[second];
    parser->nodes[second] = temp;
}

bool dbc_castEqual(DBCCASTNode* ast1, DBCCASTNode* ast2, DBCCASTNode** nullable mismatchOut) {
    if (!ast1 || !ast2) { return ast1 == ast2; }

    if (ast1->type != ast2->type) {
        if (mismatchOut) { mismatchOut[0] = ast1; mismatchOut[1] = ast2; }
        return false;
    }
    if (ast1->flags != ast2->flags) {
        if (mismatchOut) { mismatchOut[0] = ast1; mismatchOut[1] = ast2; }
        return false;
    }
    if (ast1->childCount != ast2->childCount) {
        if (mismatchOut) { mismatchOut[0] = ast1; mismatchOut[1] = ast2; }
        return false;
    }

    if (ast1->type == DBC_CAST_TYPE && ast1->data.type.typeno != ast2->data.type.typeno) {
        if (mismatchOut) { mismatchOut[0] = ast1; mismatchOut[1] = ast2; }
        return false;
    }
    else if (ast1->type == DBC_CAST_IDENTIFIER) {
        DBC_ASSERT(ast1->data.identifier.identifier, "AST1 doesn't have an identifier, despite being labeled as one");
        DBC_ASSERT(ast2->data.identifier.identifier, "AST2 doesn't have an identifier, despite being labeled as one");
        DBC_ASSERT(ast1->data.identifier.identifier->content, "AST1's identifier has null content");
        DBC_ASSERT(ast2->data.identifier.identifier->content, "AST2's identifier has null content");
        DBC_ASSERT(ast1->data.identifier.identifier->content->data, "AST1's identifier has null content.data");
        DBC_ASSERT(ast2->data.identifier.identifier->content->data, "AST2's identifier has null content.data");
        DBC_ASSERT(ast1->data.identifier.identifier->content->len, "AST1's identifier has zero length");
        DBC_ASSERT(ast2->data.identifier.identifier->content->len, "AST2's identifier has zero length");

        if (!dbc_strequal(ast1->data.identifier.identifier->content, ast2->data.identifier.identifier->content)) {
            if (mismatchOut) { mismatchOut[0] = ast1; mismatchOut[1] = ast2; }
            return false;
        }
    }

    for(size_t i = 0; i < ast1->childCount; i++) {
        if (!dbc_castEqual(&ast1->children[i], &ast2->children[i], mismatchOut)) {
            return false;
        }
    }

    return true;
}

typedef struct { strview text; uint32_t flag; } kwflagpair;
DBCCTypeFlags dbc_castDSLTypeFlags(strview* view) {
    static const kwflagpair pairs[] = {
        { dbc_static_sv("signed"), DBC_CTYPE_FLAG_SIGNED },
        { dbc_static_sv("unsigned"), DBC_CTYPE_FLAG_UNSIGNED },
        { dbc_static_sv("short"), DBC_CTYPE_FLAG_SHORT },
        { dbc_static_sv("long") },
        { dbc_static_sv("complex"), DBC_CTYPE_FLAG_COMPLEX },
        { dbc_static_sv("imaginary"), DBC_CTYPE_FLAG_IMAGINARY },
    };

    DBCCTypeFlags flags = 0;

    for(size_t i = 0; i < arraylen(pairs); i++) {
        if (dbc_strprefix(view, pairs[i].text)) {
            if (i == 3) {
                if (flags & DBC_CTYPE_FLAG_LONG) {
                    flags &= ~DBC_CTYPE_FLAG_LONG;
                    flags |= DBC_CTYPE_FLAG_LONG_LONG;
                }
                else {
                    flags |= DBC_CTYPE_FLAG_LONG;
                }
            }
            else {
                flags |= pairs[i].flag;
            }



            dbc_strviewAdvanceBy(view, dbc_strlen(pairs[i].text));

            while(dbc_strprefix(view, " ")) {
                dbc_strviewAdvanceBy(view, 1);
            }

            i = 0;
        }
    }

    return flags;
}


DBCCASTNodeFlags dbc_castDSLFlags(strview* view) {
    while(dbc_isWhitespace(view->data[0])) { dbc_strviewAdvanceBy(view, 1); }
    DBCCASTNodeFlags flags = 0;

    static const kwflagpair pairs[] = {
        { dbc_static_sv("const"),       DBC_CAST_FLAG_CONST },
        { dbc_static_sv("volatile"),    DBC_CAST_FLAG_VOLATILE },
        { dbc_static_sv("restrict"),    DBC_CAST_FLAG_RESTRICT },
        { dbc_static_sv("atomic"),      DBC_CAST_FLAG_ATOMIC },
        { dbc_static_sv("auto"),        DBC_CAST_FLAG_AUTO },
        { dbc_static_sv("extern"),      DBC_CAST_FLAG_EXTERN },
        { dbc_static_sv("register"),    DBC_CAST_FLAG_REGISTER },
        { dbc_static_sv("static"),      DBC_CAST_FLAG_STATIC },
        { dbc_static_sv("constexpr"),   DBC_CAST_FLAG_CONSTEXPR },
        { dbc_static_sv("thread_local"), DBC_CAST_FLAG_THREAD_LOCAL },
        { dbc_static_sv("inline"),      DBC_CAST_FLAG_INLINE },
        { dbc_static_sv("noreturn"),    DBC_CAST_FLAG_NORETURN },
    };

    for(size_t i = 0; i < arraylen(pairs); i++) {
        if (dbc_strprefix(view, pairs[i].text)) {
            flags |= pairs[i].flag;
            dbc_strviewAdvanceBy(view, dbc_strlen(pairs[i].text));

            while(dbc_strprefix(view, " ")) {
                dbc_strviewAdvanceBy(view, 1);
            }

            i = 0;
        }
    }

    while(dbc_isWhitespace(view->data[0])) { dbc_strviewAdvanceBy(view, 1); }
    return flags;
}

typedef struct { strview name; DBCCASTNodeType type; } dslnametypepair;
DBCCASTNode dbc_castDSLNode(DBCCCompiler* comp, DBCAllocator* a, strview text) {
    DBCCASTNode ret;
    memset(&ret, 0, sizeof(ret));

    if (dbc_notScratch(a)) { DBC_SCRATCH_PUSH(); }
    strbuf wordbuf = dbc_strbufInit(dbc_scratchAllocator());

    while(dbc_isWhitespace(text.data[0])) { dbc_strviewAdvanceBy(&text, 1); }

    while(text.len && !dbc_isWhitespace(text.data[0])) {
        dbc_strbufAppend(&wordbuf, text.data[0]);
        dbc_strviewAdvanceBy(&text, 1);
    }

    while(dbc_isWhitespace(text.data[0])) { dbc_strviewAdvanceBy(&text, 1); }

    static const dslnametypepair types[] = {
         { dbc_static_sv("TRANSLATION_UNIT"),   DBC_CAST_TRANSLATION_UNIT },
         { dbc_static_sv("VAR_DECL"),           DBC_CAST_VAR_DECL },
         { dbc_static_sv("TYPE"),                    DBC_CAST_TYPE },
         { dbc_static_sv("IDENTIFIER"),         DBC_CAST_IDENTIFIER },
         { dbc_static_sv("POINTER"),            DBC_CAST_POINTER },
         { dbc_static_sv("FUNC_DECL"),          DBC_CAST_FUNC_DECL },
         { dbc_static_sv("PARAMLIST"),          DBC_CAST_PARAMLIST },
         { dbc_static_sv("PARAM_DECL"),         DBC_CAST_PARAM_DECL },
         { dbc_static_sv("VARARG"),             DBC_CAST_VARARG },
         { dbc_static_sv("TYPEDEF_DECL"),       DBC_CAST_TYPEDEF_DECL },
         { dbc_static_sv("STRUCT_DECL"),        DBC_CAST_STRUCT_DECL },
         { dbc_static_sv("STRUCT_FIELD_LIST"),  DBC_CAST_STRUCT_FIELD_LIST },
         { dbc_static_sv("STRUCT_FIELD"),       DBC_CAST_STRUCT_FIELD },
    };

    for(size_t i = 0; i < arraylen(types); i++) {
        if (dbc_strequal(&wordbuf, types[i].name)) {
            ret.type = types[i].type;
            break;
        }
    }

    DBC_ASSERT(ret.type != DBC_CAST_NONE, "Unknown node type for DSL: {strbuf*}", &wordbuf);

    switch(ret.type) {
        case DBC_CAST_POINTER:
        case DBC_CAST_FUNC_DECL:
        case DBC_CAST_VAR_DECL:
        case DBC_CAST_TYPEDEF_DECL:
            ret.flags = dbc_castDSLFlags(&text);
            break;
        case DBC_CAST_TYPE: {
            DBCCASTNodeFlags qualifiers = dbc_castDSLFlags(&text);
            DBCCTypeFlags numeric = dbc_castDSLTypeFlags(&text);
            uint64_t typeid = UINT64_MAX;

            const strview defaultName = dbc_sv("int");
            const strview* toCheck = text.len ? &text : &defaultName;

            for(size_t i = 0; i < comp->parser.typeCount; i++) {
                DBCCTypeInfo* tinfo = &comp->parser.types[i];
                DBCCTypeFlags tinfoNumeric = dbc_ctypeNumericComp(tinfo->flags);
                if (dbc_strequal(toCheck, tinfo->name) && tinfoNumeric == numeric) {
                    typeid = i;
                    break;
                }
            }

            DBC_ASSERT(typeid != UINT64_MAX, "Unknown type: {strview}", text);


            ret.flags = qualifiers;
            ret.data.type.typeno = typeid;
            break;
        }
        case DBC_CAST_IDENTIFIER: {
            DBCCASTNodeFlags flags = dbc_castDSLFlags(&text);

            DBCCToken* tok = dbc_alloc(a, sizeof(DBCCToken));
            memset(tok, 0, sizeof(*tok));
            tok->a = a;
            tok->content = dbc_strdup(a, text);
            tok->type = DBC_CTOK_IDENTIFIER;

            ret.flags = flags;
            ret.data.identifier.identifier = tok;
            break;
        }
        default:
            break;
    }

    if (dbc_notScratch(a)) { DBC_SCRATCH_POP(); }

    return ret;

    DBC_ASSERT(false, "Unknown node type: {strview}", text);
}

DBCCASTNode* dbc_castDSL(DBCCCompiler* comp, DBCAllocator* a , ...) {
    if (!comp) { return NULL; }
    if (!a) { a = comp->outputAllocator; }

    if (dbc_notScratch(a)) { DBC_SCRATCH_PUSH(); }

    va_list args;
    va_start(args, a);

    DBCCASTNode* stack = NULL;
    size_t count = 0, cap = 0;

    size_t* depths = NULL;
    size_t depthCap = 0;


    while(true) {
        const char* text = va_arg(args, const char*);
        if (!text) { break; }

        if (count >= cap) {
            {
                dbc_vecExpand(dbc_scratchAllocator(), stack, cap) else {
                    DBC_ASSERT(false, "Failed to allocate");
                }
            }
            {
                dbc_vecExpand(dbc_scratchAllocator(), depths, depthCap) else {
                    DBC_ASSERT(false, "Failed to allocate");
                }
            }
        }

        strview line = dbc_strviewFrom(text);
        size_t depth = 0;

        while(dbc_strprefix(line, " ")) {
            depth++;
            dbc_strviewAdvanceBy(&line, 1);
        }

        while (count > 0 && depth < depths[count - 1]) {
            size_t parentIndex = count - 1;
            while(parentIndex > 0 && depths[parentIndex] == depths[count - 1]) {
                parentIndex--;
            }

            size_t childCount = count - 1 - parentIndex;
            stack[parentIndex].children = dbc_alloc(a, childCount * sizeof(DBCCASTNode));
            stack[parentIndex].childCount = childCount;
            memcpy(stack[parentIndex].children, &stack[parentIndex + 1], childCount * sizeof(DBCCASTNode));

            count -= childCount;
            memset(&stack[parentIndex + 1], 0, childCount * sizeof(DBCCASTNode));
        }

        stack[count] = dbc_castDSLNode(comp, a, line);
        depths[count] = depth;

        count++;
    }

    va_end(args);

    if (count > 1) {
        size_t deepest = depths[count - 1];
        ssize_t index = count - 1;

        while(index >= 0) {
            if (depths[index] < deepest) {
                size_t childCount = count - 1 - index;
                stack[index].children = dbc_alloc(a, childCount * sizeof(DBCCASTNode));
                stack[index].childCount = childCount;
                memcpy(stack[index].children, &stack[index + 1], childCount * sizeof(DBCCASTNode));

                count -= childCount;
                deepest = depths[index];
                memset(&stack[index + 1], 0, childCount * sizeof(DBCCASTNode));
            }

            index--;
        }
    }

    DBCCASTNode* root = dbc_alloc(a, sizeof(DBCCASTNode));
    *root = stack[0];

    if (dbc_notScratch(a)) { DBC_SCRATCH_POP(); }
    return root;
}
