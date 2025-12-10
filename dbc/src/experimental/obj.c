#if 0
#include "dbc/experimental/obj.h"
#include "dbc/util/cache.h"

typedef enum DBCOBJState {
    DBC_OBJSTATE_HALT,
    DBC_OBJSTATE_OPEN,
    DBC_OBJSTATE_COMMENT,
    DBC_OBJSTATE_VERTEX_DISAMBIGUATE,
    DBC_OBJSTATE_MATERIAL,
    DBC_OBJSTATE_OBJECT_NAME,
    DBC_OBJSTATE_GROUP_NAME,
    DBC_OBJSTATE_VERTEX,
    DBC_OBJSTATE_TEXCOORD,
    DBC_OBJSTATE_NORMAL,
    DBC_OBJSTATE_FACE,
    DBC_OBJSTATE_SMOOTHFLAG,
    DBC_OBJSTATE_MAYBE_MATERIAL,
    DBC_OBJSTATE_MAYBE_USEMTL,
    DBC_OBJSTATE_USEMTL
} DBCOBJState;

typedef struct DBCOBJVertex {
    int32_t pos, norm, tex;
} DBCOBJVertex;

typedef struct DBCOBJFace {
    DBCOBJVertex vertices[4];
    size_t indCount;
} DBCOBJFace;

typedef struct DBCOBJVertPos {
    float pos[3];
} DBCOBJVertPos;

typedef struct DBCOBJVertNorm {
    float norm[3];
} DBCOBJVertNorm;

typedef struct DBCOBJVertTex {
    float tex[2];
} DBCOBJVertTex;

typedef struct DBCOBJParser {
    DBCOBJState state;
    uint32_t metastate;

    DBCAllocator* allocator;
    DBCOptStream* stream;
    strbuf valBuf;

    bool smoothing;

    float vertex[4];
    size_t vertexPos;

    int32_t faceIndices[4];
    size_t faceIndexPos;

    DBCOBJVertex faceVerts[4];
    size_t faceVertPos;

    DBCOBJVertPos* positions;
    size_t posCount, posCap;

    DBCOBJVertTex* texcoords;
    size_t texCount, texCap;

    DBCOBJVertNorm* normals;
    size_t normalCount, normalCap;

    DBCOBJFace* faces;
    size_t faceCount, faceCap;
} DBCOBJParser;

static ErrorCode dbc_objStep(DBCOBJParser* parser) {
    ErrorCode code = ERR_SUCCESS;

    char chara;
    DBCOptNumber onum = dbc_streamRead(parser->stream, &chara, sizeof(chara));

    if (!onum.valid) {
        if (onum.code == ERR_END_OF_STREAM) {
            parser->state = DBC_OBJSTATE_HALT;
            return ERR_SUCCESS;
        }
        else {
            return onum.code;
        }
    }

    static const char* matflag = "mtllib";
    static const char* useflag = "usemtl";

    switch (parser->state) {
        case DBC_OBJSTATE_COMMENT: {
            if (chara == '\n') {
                parser->state = DBC_OBJSTATE_OPEN;
            }

            break;
        }
        case DBC_OBJSTATE_OPEN: {
            switch (chara) {
                case '\n':
                case ' ':
                case '\t':
                    break;
                case '#':
                    parser->state = DBC_OBJSTATE_COMMENT;
                    break;
                case 'v':
                    parser->state = DBC_OBJSTATE_VERTEX_DISAMBIGUATE;
                    break;
                case 'f':
                    parser->state = DBC_OBJSTATE_FACE;
                    break;
                case 's':
                    parser->state = DBC_OBJSTATE_SMOOTHFLAG;
                    break;
                case 'm':
                    parser->state = DBC_OBJSTATE_MAYBE_MATERIAL;
                    break;
                case 'o':
                    parser->state = DBC_OBJSTATE_OBJECT_NAME;
                    break;
                case 'u':
                    parser->state = DBC_OBJSTATE_MAYBE_USEMTL;
                    break;
                default:
                    code = ERR_PARSE_FAIL;
                    goto end;
            }

            break;
        }
        case DBC_OBJSTATE_VERTEX_DISAMBIGUATE: {
            switch (chara) {
                case ' ':
                case '\t':
                    parser->state = DBC_OBJSTATE_VERTEX;
                    break;
                case 't':
                    parser->state = DBC_OBJSTATE_TEXCOORD;
                    break;
                case 'n':
                    parser->state = DBC_OBJSTATE_NORMAL;
                    break;
                default:
                    code = ERR_PARSE_FAIL;
                    goto end;
            }

            break;
        }
        case DBC_OBJSTATE_VERTEX: {
            if (dbc_isNumber(chara) || chara == '.' || chara == '-') {
                code = dbc_strbufAppend(&parser->valBuf, chara);
            }
            else if (dbc_isWhitespace(chara)) {
                if (dbc_strbufEmpty(&parser->valBuf)) { goto end; } // Skip the first whitespaces

                if (parser->vertexPos >= arraylen(parser->vertex)) {
                    code = ERR_PARSE_FAIL;
                    goto end;
                }

                DBCOptNumberParse ofloat = dbc_strToFloat(dbc_strviewFrom(&parser->valBuf));
                if (!ofloat.valid) {
                    code = ofloat.code;
                    goto end;
                }

                parser->vertex[parser->vertexPos++] = ofloat.value.f32;
                dbc_strbufClear(&parser->valBuf);


                if (chara == '\n') {
                    if (parser->vertexPos != 3) {
                        code = ERR_PARSE_FAIL;
                        goto end;
                    }

                    DBCOBJVertPos pos = {
                        .pos = { parser->vertex[0], parser->vertex[1], parser->vertex[3] }
                    };

                    if (parser->posCount >= parser->posCap) {
                        dbc_vecExpand(parser->allocator, parser->positions, parser->posCap) else {
                            code = ERR_ALLOC_FAIL;
                            goto end;
                        }
                    }

                    parser->positions[parser->posCount++] = pos;
                }
            }
            else {
                code = ERR_PARSE_FAIL;
                goto end;
            }

            break;
        }
        case DBC_OBJSTATE_NORMAL: {
            if (dbc_isNumber(chara) || chara == '.' || chara == '-') {
                code = dbc_strbufAppend(&parser->valBuf, chara);
            }
            else if (dbc_isWhitespace(chara)) {
                if (dbc_strbufEmpty(&parser->valBuf)) { goto end; }

                if (parser->vertexPos >= arraylen(parser->vertex)) {
                    code = ERR_PARSE_FAIL;
                    goto end;
                }

                DBCOptNumberParse ofloat = dbc_strToFloat(dbc_strviewFrom(&parser->valBuf));
                if (!ofloat.valid) {
                    code = ofloat.code;
                    goto end;
                }

                parser->vertex[parser->vertexPos++] = ofloat.value.f32;
                dbc_strbufClear(&parser->valBuf);


                if (chara == '\n') {
                    if (parser->vertexPos != 3) {
                        code = ERR_PARSE_FAIL;
                        goto end;
                    }

                    DBCOBJVertNorm norm = {
                        .norm = { parser->vertex[0], parser->vertex[1], parser->vertex[3] }
                    };

                    if (parser->normalCount >= parser->normalCap) {
                        dbc_vecExpand(parser->allocator, parser->normals, parser->normalCap) else {
                            code = ERR_ALLOC_FAIL;
                            goto end;
                        }
                    }

                    parser->normals[parser->normalCount++] = norm;
                }
            }
            else {
                code = ERR_PARSE_FAIL;
                goto end;
            }

            break;
        }
        case DBC_OBJSTATE_TEXCOORD: {
            if (dbc_isNumber(chara) || chara == '.' || chara == '-') {
                code = dbc_strbufAppend(&parser->valBuf, chara);
            }
            else if (dbc_isWhitespace(chara)) {
                if (dbc_strbufEmpty(&parser->valBuf)) { goto end; }

                if (parser->vertexPos >= arraylen(parser->vertex)) {
                    code = ERR_PARSE_FAIL;
                    goto end;
                }

                DBCOptNumberParse ofloat = dbc_strToFloat(dbc_strviewFrom(&parser->valBuf));
                if (!ofloat.valid) {
                    code = ofloat.code;
                    goto end;
                }

                parser->vertex[parser->vertexPos++] = ofloat.value.f32;
                dbc_strbufClear(&parser->valBuf);

                if (chara == '\n') {
                    if (parser->vertexPos < 2) {
                        parser->vertexPos = 2;
                        // Spec allows for this, second should be set to 0
                    }
                    else if (parser->vertexPos > 2) {
                        DBC_WARN("Dropping extra tex coord dimension");
                        parser->vertexPos = 2;
                    }

                    DBCOBJVertTex tex = {
                        .tex = { parser->vertex[0], parser->vertex[1] }
                    };

                    if (parser->texCount >= parser->texCap) {
                        dbc_vecExpand(parser->allocator, parser->texcoords, parser->texCap) else {
                            code = ERR_ALLOC_FAIL;
                            goto end;
                        }
                    }

                    parser->texcoords[parser->texCount++] = tex;
                }
            }
            else {
                code = ERR_PARSE_FAIL;
                goto end;
            }

            break;
        }
        case DBC_OBJSTATE_FACE: {
            if (dbc_isNumber(chara)) {
                code = dbc_strbufAppend(&parser->valBuf, chara);
            }
            else if (chara == '/') {
                if (parser->faceIndexPos >= arraylen(parser->faceIndices)) {
                    code = ERR_PARSE_FAIL;
                    goto end;
                }

                DBCOptNumberParse oparse = dbc_strToI64(dbc_strviewFrom(&parser->valBuf));
                if (!oparse.valid) {
                    code = oparse.code;
                    goto end;
                }

                parser->faceIndices[parser->faceIndexPos++] = oparse.value.i64;
                dbc_strbufClear(&parser->valBuf);
            }
            else if (dbc_isWhitespace(chara)) {
                if (parser->faceIndexPos == 0) {
                    break; // Skip initial whitespaces
                }

                if (dbc_strlen(&parser->valBuf)) {
                    if (parser->faceIndexPos >= arraylen(parser->faceIndices)) {
                        code = ERR_PARSE_FAIL;
                        goto end;
                    }

                    DBCOptNumberParse oparse = dbc_strToI64(dbc_strviewFrom(&parser->valBuf));
                    if (!oparse.valid) {
                        code = oparse.code;
                        goto end;
                    }

                    parser->faceIndices[parser->faceIndexPos++] = oparse.value.i64;
                    dbc_strbufClear(&parser->valBuf);
                }

                if (parser->faceVertPos >= arraylen(parser->faceVerts)) {
                    code = ERR_PARSE_FAIL;
                    goto end;
                }

                DBCOBJVertex vert = {
                    .pos = -1,
                    .tex = -1,
                    .norm = -1,
                };

                switch (parser->faceIndexPos) {
                    case 0:
                        code = ERR_PARSE_FAIL; goto end;
                    case 1: vert.pos = parser->faceIndices[0]; break;
                    case 2:
                        vert.pos = parser->faceIndices[0];
                        vert.tex = parser->faceIndices[1];
                        break;
                    case 3:
                        vert.pos = parser->faceIndices[0];
                        vert.tex = parser->faceIndices[1];
                        vert.norm = parser->faceIndices[2];
                        break;
                    default:
                        code = ERR_PARSE_FAIL;
                        goto end;
                }


                parser->faceVerts[parser->faceVertPos++] = vert;
                parser->faceIndexPos = 0;


                if (chara == '\n') {
                    DBCOBJFace face = {0};
                    face.indCount = parser->faceVertPos;

                    for (size_t i = 0; i < arraylen(face.vertices); i++) {
                        if (i < face.indCount) {
                            face.vertices[i] = parser->faceVerts[i];
                        }
                        else {
                            face.vertices[i] = (DBCOBJVertex){ -1, -1, -1 };
                        }
                    }

                    if (parser->faceCount >= parser->faceCap) {
                        dbc_vecExpand(parser->allocator, parser->faces, parser->faceCap) else {
                            code = ERR_ALLOC_FAIL;
                            goto end;
                        }
                    }

                    parser->faces[parser->faceCount++] = face;
                }
            }
            else {
                code = ERR_PARSE_FAIL;
                goto end;
            }

            break;
        }
        case DBC_OBJSTATE_SMOOTHFLAG: {
            if (dbc_isNumber(chara)) {
                code = dbc_strbufAppend(&parser->valBuf, chara);
            }
            else if (chara == '\n') {
                parser->smoothing = dbc_strequal(&parser->valBuf, "1");
            }

            break;
        }
        case DBC_OBJSTATE_MAYBE_MATERIAL: {
            if (chara == matflag[++parser->metastate]) {
                if (parser->metastate == 5) {
                    parser->state = DBC_OBJSTATE_MATERIAL;
                }
            }
            else {
                code = ERR_PARSE_FAIL;
                goto end;
            }

            break;
        }
        case DBC_OBJSTATE_MATERIAL: {
            if (!dbc_isWhitespace(chara)) {
                code = dbc_strbufAppend(&parser->valBuf, chara);
            }
            else if (chara == '\n') {
                DBC_INFO("OBJ uses material {strbuf*}, skipping", &parser->valBuf);
            }

            break;
        }
        case DBC_OBJSTATE_OBJECT_NAME: {
            if (chara != '\n') {
                code = dbc_strbufAppend(&parser->valBuf, chara);
            }
            else {
                dbc_strbufTrim(&parser->valBuf);
                DBC_INFO("OBJ name: {strbuf*}", &parser->valBuf);
            }

            break;
        }
        case DBC_OBJSTATE_MAYBE_USEMTL: {
            if (chara == useflag[++parser->metastate]) {
                if (parser->metastate == 5) {
                    parser->state = DBC_OBJSTATE_USEMTL;
                }
            }
            else {
                code = ERR_PARSE_FAIL;
                goto end;
            }

            break;
        }
        case DBC_OBJSTATE_USEMTL: {
            if (!dbc_isWhitespace(chara)) {
                code = dbc_strbufAppend(&parser->valBuf, chara);
            }
            else if (chara == '\n') {
                DBC_INFO("OBJ activates material {strbuf*}, skipping", &parser->valBuf);
            }

            break;
        }
    }

    if (chara == '\n') {
        dbc_strbufClear(&parser->valBuf);
        parser->state = DBC_OBJSTATE_OPEN;
        parser->faceVertPos = 0;
        parser->vertexPos = 0;
        parser->metastate = 0;
        memset(parser->vertex, 0, sizeof(parser->vertex));

        for (size_t i = 0; i < arraylen(parser->faceIndices); i++) {
            parser->faceIndices[i] = -1;
        }
    }

end:
    if (code) { parser->state = DBC_OBJSTATE_HALT; }
    return code;
}

ErrorCode dbc_objReadStream(DBCOptStream* stream, DBCOBJContext* nullable ctx, DBCMeshData* dataOut) {
    PARAM_CHECK(stream && dataOut, return ERR_ILLEGAL_PARAMS; )
    if (!stream->valid) { return ERR_OPT_INVALID; }

    ErrorCode code = ERR_SUCCESS;
    DBC_SCRATCH_PUSH();

    memset(dataOut, 0, sizeof(*dataOut));

    DBCOBJParser parser = {
        .state = DBC_OBJSTATE_OPEN,
        .allocator = dbc_scratchAllocator(),
        .stream = stream,
        .valBuf = dbc_strbufInit(dbc_scratchAllocator()),
        .smoothing = true
    };

    while (parser.state != DBC_OBJSTATE_HALT) {
        try(dbc_objStep(&parser)) {
            goto end;
        }
    }

    size_t layoutPos = 0;
    if (parser.posCount) { dataOut->layout.fields[layoutPos++] = DBC_VERTEX_POS_VEC3; }
    if (parser.texCount) { dataOut->layout.fields[layoutPos++] = DBC_VERTEX_UV_VEC2; }
    if (parser.normalCount) { dataOut->layout.fields[layoutPos++] = DBC_VERTEX_NORMAL_VEC3; }


end:
    DBC_SCRATCH_POP();
    return code;
}

ErrorCode dbc_objReadFile(DBCOptFile* file, DBCOBJContext* nullable ctx, DBCMeshData* dataOut) {
    return dbc_objReadStream(file, ctx, dataOut);
}

ErrorCode dbc_objReadPath(strview path, DBCOBJContext* nullable ctx, DBCMeshData* dataOut) {
    if (!dbc_fileExists(path)) { return ERR_FILE_NOT_FOUND; }

    ErrorCode code = ERR_SUCCESS;

    DBCOptFile f;
    defer(f = dbc_fileOpen(path, "r", NULL), dbc_fileClose(&f)) {
        code = dbc_objReadFile(&f, ctx, dataOut);
    }

    return code;
}
#endif