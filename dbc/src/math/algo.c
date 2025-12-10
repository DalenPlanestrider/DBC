#include "dbc/math/algo.h"
#include "dbc/math/math.h"
#include "dbc/core/log.h"
#include "dbc/core/optionals.h"

typedef enum {
    UNINIT,
    EXHAUSTED,
} DBCDeflateState;

typedef struct {
    DBCDeflateState state;
    DBCAllocator* alloc;

    DBCOptStream* source;
    uint32_t bitBuffer;
    uint32_t bitCount;

    uint8_t* blockBuffer;
    size_t blockBufferSize;
    size_t blockBufferAvailable;
    size_t blockBufferPos;
    ssize_t maxAllowedBlockBuffer;
} DBCDeflateData;

typedef struct {
    uint16_t code;
    uint16_t bits;
    int32_t value;
} DBCHuffmanCode;

typedef struct {
    size_t size;
    DBCHuffmanCode* values;
} DBCHuffmanTree;

typedef struct {
    DBCHuffmanTree lengthsLiterals;
    DBCHuffmanTree distances;
} DBCHuffmanDynamicTable;

#define leftChild(x) (2 * (x) + 1)
#define rightChild(x) (2 * (x) + 2)

#define TREESIZE(n) (1u << (n))


static const uint16_t canonicalOrder[] = {
    16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15
};

#define CANONICAL_CODE_COUNT 19
#define MAX_CANONICAL_CODE_LEN 7
#define MAX_CODE_BITS 15
#define MAX_LENGTH_CODES 286
#define MAX_DIST_CODES 30
#define MAX_CODES (MAX_LENGTH_CODES + MAX_DIST_CODES)

//#define DEF_TRACE DBC_TRACE
#define DEF_TRACE(...)

static void buildCanonicalCodes(DBCHuffmanCode* codes, size_t count) {
    uint16_t bl_count[MAX_CODE_BITS + 1] = {0};
    uint16_t next_code[MAX_CODE_BITS + 1] = {0};

    for(size_t i = 0; i < count; i++) {
        uint16_t codeLength = codes[i].bits;
        bl_count[codeLength]++;
    }

    uint16_t code = 0;
    bl_count[0] = 0;
    for(size_t bits = 1; bits <= MAX_CODE_BITS; bits++) {
        code = (code + bl_count[bits - 1]) << 1;
        next_code[bits] = code;
    }

    for(size_t i = 0; i < count; i++) {
        uint16_t len = codes[i].bits;
        if (len != 0) {
            codes[i].code = next_code[len];
            next_code[len]++;
        }
        else {
            codes[i] = (DBCHuffmanCode){ .value = -1 };
        }
    }
}

/** Read [0-20] bits from the input, preserving the order they appear in
 *
 * @param data
 * @param count
 * @return
 */
static DBCOptNumber bits(DBCDeflateData* data, uint32_t count) {
    if (count == 0) {
        return (DBCOptNumber){ .valid = true, .type = DBC_NUMBER_BIT };
    }

    if (count > 20) {
        DBC_ERROR("Tried to read {uint32_t} bits from the buffer, more than allowed", count);
        return (DBCOptNumber){.code = ERR_INSUFFICIENT_SPACE };
    }

    DBCOptNumber onum;

    while(count > data->bitCount) {
        uint32_t byte = 0;
        if (!((onum = dbc_streamRead(data->source, &byte, 1))).valid) { return onum; }

        //DEF_TRACE("BEFORE: bitbuffer: {uint32_t:b}", data->bitBuffer);
        data->bitBuffer |= (byte << data->bitCount);
        //DEF_TRACE("AFTER: bitbuffer: {uint32_t:b}", data->bitBuffer);

        data->bitCount += 8;

        if (data->bitCount <= 8) {
            DEF_TRACE("Byte: {uint8_t:b} - bitbuffer: {uint8_t:b}", (uint8_t)byte, (uint8_t)data->bitBuffer);
        }
        else if (data->bitCount <= 16) {
            DEF_TRACE("Byte: {uint8_t:b} - bitbuffer: {uint16_t:b}", (uint8_t)byte, (uint16_t)data->bitBuffer);
        }
        else if (data->bitCount <= 32) {
            DEF_TRACE("Byte: {uint8_t:b} - bitbuffer: {uint32_t:b}", (uint8_t)byte, data->bitBuffer);
        }

    }


    uint32_t mask = (1u << count) - 1;
    uint32_t ret = data->bitBuffer & mask;

    uint32_t orig = data->bitBuffer;

    data->bitBuffer >>= count;
    data->bitCount -= count;

    //DEF_TRACE("Shift {uint32_t}: {uint32_t:b} -> {uint32_t:b}", count, orig, data->bitBuffer);

    DBCNumberType type = count == 1 ? DBC_NUMBER_BIT : DBC_NUMBER_U32;

    return (DBCOptNumber){
        .valid = true,
        .type = type,
        .val.u32 = ret
    };
}

static DBCOptPointer decode(DBCDeflateData* data, DBCHuffmanTree* tree) {
    size_t pos = 0;
    DBCOptNumber onum;

    while(true) {
        if (!((onum = bits(data, 1))).valid) { return (DBCOptPointer){ .code = onum.code }; }

        pos = onum.val.bit ? rightChild(pos) : leftChild(pos);

        if (pos >= tree->size) {
            DBC_ERROR("Position {size_t} outside tree", pos);
            return (DBCOptPointer){ .code = ERR_PARSE_FAIL };
        }

        DEF_TRACE("Walk: (b: {uint8_t}, p: {size_t}, v: {int32_t})", onum.val.bit, pos, tree->values[pos].value);

        if (tree->values[pos].value != -1) {
            return (DBCOptPointer){
                .valid = true,
                .pointer = &tree->values[pos]
            };
        }
    }
}

static ErrorCode readStored(DBCDeflateData* data) {
    // Discard any remaining bits to byte align
    data->bitCount = 0;
    data->bitBuffer = 0;

    DBCOptNumber onum;
    uint16_t len, nlen;

    if (!((onum = dbc_streamRead(data->source, &len, sizeof(len))).valid)) { return onum.code; }
    if (!((onum = dbc_streamRead(data->source, &nlen, sizeof(nlen))).valid)) { return onum.code; }

    if (len != ((uint16_t)~nlen)) {
        return ERR_PARSE_FAIL;
    }

    if (data->blockBufferSize < len) {
        if (data->blockBufferPos != data->blockBufferAvailable) { return ERR_LOGIC_TRAP; }

        void* newBuf = dbc_allocOrResize(
            data->alloc,
            data->blockBuffer,
            data->blockBufferSize,
            len
        );

        if (!newBuf) { return ERR_ALLOC_FAIL; }

        data->blockBuffer = newBuf;
        data->blockBufferSize = len;
    }

    onum = dbc_streamRead(data->source, data->blockBuffer, len);
    if (onum.valid) { data->blockBufferAvailable = len; }

    return onum.code;
}

static ErrorCode readStatic(DBCDeflateData* data) {
    return ERR_NOT_IMPLEMENTED;
}

/** Read the encoded huffman trees from the beginning of the dynamic block
 *
 * @param data The data
 * @return
 */
static DBCOptPointer readDynamicTable(DBCDeflateData* data) {
    ErrorCode error = ERR_SUCCESS;
    void* retTree = NULL;

    DBC_SCRATCH_PUSH();

    DEF_TRACE("OP: Table Header");
    DBCOptNumber oheaders[] = {
        bits(data, 5),
        bits(data, 5),
        bits(data, 4),
    };

    for(int i = 0; i < arraylen(oheaders); i++) {
        if (!oheaders[i].valid) { error = oheaders[i].code; goto end; }
    }

    uint32_t
        nlen = oheaders[0].val.u32 + 257,
        ndist = oheaders[1].val.u32 + 1,
        ncode = oheaders[2].val.u32 + 4;

    DEF_TRACE("[nlen: {uint32_t}, ndist: {uint32_t}, ncode: {uint32_t}]", nlen, ndist, ncode);

    if (nlen > MAX_LENGTH_CODES || ndist > MAX_DIST_CODES) {
        DBC_ERROR("Invalid number of length or distance codes read");
        error = ERR_PARSE_FAIL;
        goto end;
    }

    DEF_TRACE("OP: Read CLCL's");
    DBCHuffmanCode clcl[CANONICAL_CODE_COUNT];
    for(size_t i = 0; i < CANONICAL_CODE_COUNT; i++) {
        if (i >= ncode) { clcl[canonicalOrder[i]] = (DBCHuffmanCode){ .value = -1 }; continue; }

        DBCOptNumber onum;
        DBCHuffmanCode* hfc = &clcl[canonicalOrder[i]];

        if (!((onum = bits(data, 3)).valid)) { error = onum.code; goto end; }

        hfc->value = (int32_t)i;
        hfc->bits = 3;
        hfc->code = onum.val.u8;
    }

    // Populates the actual codes
    buildCanonicalCodes(clcl, CANONICAL_CODE_COUNT);

    // Build the tree for traversal by decode
    DBCHuffmanTree clTree = {
        .size = TREESIZE(4),
        .values = (DBCHuffmanCode[TREESIZE(4)]){0},
    };

    for(size_t i = 0; i < clTree.size; i++) { clTree.values[i] = (DBCHuffmanCode){ .value = -1 }; }

    for(size_t i = 0; i < CANONICAL_CODE_COUNT; i++) {
        DBCHuffmanCode* code = &clcl[i];
        if (code->bits == 0) { continue; }

        size_t pos = 0;

        for(size_t j = 0; j < code->bits; j++) {
            pos = code->code & (1u << j) ? rightChild(pos) : leftChild(pos);
        }

        DBC_ASSERT(pos < clTree.size, "Pos outside bounds");

        clTree.values[pos] = *code;
    }

    // Now that we have the cl table, we can read the actual encoding table values
    // This stores the length/literal codes in the first nlen spaces,
    // then the distance codes in the following ndist spaces
    DBCHuffmanCode* allCodes = dbc_alloc(dbc_scratchAllocator(), MAX_CODES * sizeof(DBCHuffmanCode));
    if (!allCodes) { error = ERR_ALLOC_FAIL; goto end; }

    for(size_t i = 0; i < MAX_CODES; i++) { allCodes[i] = (DBCHuffmanCode){ .value = -1 }; }

    DEF_TRACE("OP: Read LLD");
    int32_t index = 0;
    while(index < nlen + ndist) {
        DBCOptPointer optr = decode(data, &clTree);
        if (!optr.valid) { error = optr.code; goto end; }

        DBCHuffmanCode* code = optr.pointer;
        DEF_TRACE("CLCL: {int32_t}", code->value);

        if (code->value < 0) {
            DBC_ERROR("Got an invalid symbol");
            error = ERR_PARSE_FAIL;
            goto end;
        }

        if (code->value < 16) {
            if (code->value != 0) {
                allCodes[index].bits = code->value;
                allCodes[index].value = index;
            }

            index++;
        }
        else {
            DBCOptNumber onum;

            switch(code->value) {
                case 16: {
                    if (index == 0) { DBC_ERROR("No prev length to copy"); error = ERR_PARSE_FAIL; goto end; }

                    if (!((onum = bits(data, 2)).valid)) { error = onum.code; goto end; }
                    uint8_t repeat = 3 + onum.val.u8;

                    uint8_t prevLength = allCodes[index - 1].bits;
                    for(uint8_t i = 0; i < repeat; i++) {
                        if (index + i >= MAX_CODES) { error = ERR_INSUFFICIENT_SPACE; goto end; }

                        allCodes[index + i].bits = prevLength;
                    }
                    index += repeat;
                }
                break;

                case 17: {
                    if (!((onum = bits(data, 3)).valid)) { error = onum.code; goto end; }
                    uint8_t repeat = 3 + onum.val.u8;

                    for(uint8_t i = 0; i < repeat; i++) {
                        if (index + i >= MAX_CODES) { error = ERR_INSUFFICIENT_SPACE; goto end; }

                        allCodes[index + i].bits = 0;
                    }
                    index += repeat;
                }
                break;

                case 18: {
                    if (!((onum = bits(data, 7)).valid)) { error = onum.code; goto end; }
                    uint8_t repeat = 11 + onum.val.u8;

                    for(uint8_t i = 0; i < repeat; i++) {
                        if (index + i >= MAX_CODES) { error = ERR_INSUFFICIENT_SPACE; goto end; }

                        allCodes[index + i].bits = 0;
                    }
                    index += repeat;
                }
                break;

                default:
                    error = ERR_LOGIC_TRAP;
                    goto end;
            }
        }
    }

    if (allCodes[256].bits == 0) {
        DBC_ERROR("Expected end of block code, didn't see one");
        error = ERR_PARSE_FAIL;
        goto end;
    }

    // Build the canonical codes for both code ranges
    buildCanonicalCodes(allCodes, nlen);
    buildCanonicalCodes(allCodes + nlen, ndist);


end:
    DBC_SCRATCH_POP();
    if (error) { goto fail; }

    // Convert the combined code array into two trees, ready for walking
    size_t lengthLitTreeSize = TREESIZE(nlen);
    DBCHuffmanCode* lengthLitTreeValues = dbc_alloc(dbc_scratchAllocator(), lengthLitTreeSize * sizeof(DBCHuffmanCode));
    if (!lengthLitTreeValues) { error = ERR_ALLOC_FAIL; goto fail; }

    size_t distTreeSize = TREESIZE(ndist);
    DBCHuffmanCode* distTreeValues = dbc_alloc(dbc_scratchAllocator(), distTreeSize * sizeof(DBCHuffmanCode));
    if (!distTreeValues) { error = ERR_ALLOC_FAIL; goto fail; }

    for(size_t i = 0; i < lengthLitTreeSize; i++) { lengthLitTreeValues[i] = (DBCHuffmanCode){ .value = -1 }; }
    for(size_t i = 0; i < distTreeSize; i++) { distTreeValues[i] = (DBCHuffmanCode){ .value = -1 }; }

    for(size_t i = 0; i < nlen; i++) {
        DBCHuffmanCode* code = &allCodes[i];
        if (code->bits == 0) { continue; }

        size_t pos = 0;
        for(size_t j = 0; j < code->bits; j++) {
            pos = code->code & (1u << j) ? rightChild(pos) : leftChild(pos);
        }

        if (pos >= lengthLitTreeSize) {
            error = ERR_PARSE_FAIL;
            goto end;
        }

        lengthLitTreeValues[pos] = *code;
    }

    for(size_t i = nlen; i < nlen + ndist; i++) {
        DBCHuffmanCode* code = &allCodes[i];
        if (code->bits == 0) { continue; }

        size_t pos = 0;
        for(size_t j = 0; j < code->bits; j++) {
            pos = code->code & (1u << j) ? rightChild(pos) : leftChild(pos);
        }

        if (pos >= distTreeSize) {
            error = ERR_PARSE_FAIL;
            goto end;
        }

        distTreeValues[pos] = *code;
    }

    DBCHuffmanDynamicTable* table = dbc_alloc(dbc_scratchAllocator(), sizeof(DBCHuffmanDynamicTable));
    if (!table) { error = ERR_ALLOC_FAIL; goto fail; }

    *table = (DBCHuffmanDynamicTable){
        .lengthsLiterals = {
            .size = lengthLitTreeSize,
            .values = lengthLitTreeValues
        },
        .distances = {
            .size = distTreeSize,
            .values = distTreeValues
        }
    };

    retTree = table;

fail:
    return (DBCOptPointer){
        .valid = error == ERR_SUCCESS,
        .code = error,
        .pointer = retTree
    };
}

static ErrorCode doubleBlockBuffer(DBCDeflateData* data) {
    size_t target = 2 * data->blockBufferSize;

    if (data->maxAllowedBlockBuffer > 0 && target > data->maxAllowedBlockBuffer) {
        DBC_ERROR("Max deflate block buffer size hit");
        return ERR_INSUFFICIENT_SPACE;
    }

    void* newMem = dbc_realloc(data->alloc, data->blockBuffer, target);
    if (!newMem) { return ERR_ALLOC_FAIL; }

    data->blockBuffer = newMem;
    data->blockBufferSize = target;

    return ERR_SUCCESS;
}

/** Read an entire dynamic block into the block buffer. First constructs
 * the required encoding trees, then reads all the data and handles LZ77
 *
 * @param data The data
 * @return
 */
static ErrorCode readDynamic(DBCDeflateData* data) {
    DEF_TRACE("OP: Dynamic");
    ErrorCode error = ERR_SUCCESS;

    static const uint16_t baseLengths[29] = {
        3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31,
        35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258,
    };

    static const uint16_t extraLengthBits[29] = {
        0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2,
        3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0,
    };

    static const uint16_t baseDistances[30] = {
        1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193,
        257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145,
        8193, 12289, 16385, 24577,
    };

    static const uint16_t extraDistanceBits[30] = {
        0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8,
        9, 9, 10, 10, 11, 11, 12, 12, 13, 13,
    };

    DBC_SCRATCH_PUSH();
    DBCOptPointer otable = readDynamicTable(data);
    if (!otable.valid) { error = otable.code; goto end; }

    DBCHuffmanDynamicTable* table = otable.pointer;

    DBCHuffmanCode* code;
    do {
        DBCOptPointer ocode = decode(data, &table->lengthsLiterals);
        if (!ocode.valid) { error = ocode.code; goto end; }
        code = ocode.pointer;

        DEF_TRACE("Data Symbol: {int32_t}", code->value);

        if (code->value < 256) {
            data->blockBuffer[data->blockBufferPos++] = code->value;

            // Should be impossible, but just in case
            if (data->blockBufferPos >= data->blockBufferSize) {
                if ((error = doubleBlockBuffer(data))) { goto end; }
            }
        }
        else if (code->value > 256) {
            DBCOptNumber oextraBits = bits(data, extraLengthBits[code->value - 257]);
            if (!oextraBits.valid) { error = oextraBits.code; goto end; }

            uint32_t realLength = baseLengths[code->value - 257] + oextraBits.val.u32;

            DBCOptPointer odist = decode(data, &table->distances);
            if (!odist.valid) { error = odist.code; goto end; }
            DBCHuffmanCode* dist = odist.pointer;

            if (dist->value >= sizeof(extraDistanceBits) / sizeof(extraDistanceBits[0])) {
                DBC_ERROR("Read a distance code of {int32_t}, which is outside the extraDistanceBits array bounds", dist->value);
                error = ERR_PARSE_FAIL;
                goto end;
            }

            oextraBits = bits(data, extraDistanceBits[dist->value]);
            if (!oextraBits.valid) { error = oextraBits.code; goto end; }

            uint32_t realDistance = baseDistances[dist->value]  + oextraBits.val.u32;

            if (realLength == 0 || realDistance == 0) {
                DBC_ERROR("Read an invalid 0 length/distance LZ77 pair");
                error = ERR_PARSE_FAIL;
                goto end;
            }

            if (realDistance > data->blockBufferPos) {
                DBC_ERROR("Insufficient data in the block buffer for reading {size_t} back", realDistance);
                error = ERR_INVALID_STATE;
                goto end;
            }

            while (data->blockBufferPos + realLength > data->blockBufferSize) {
                if ((error = doubleBlockBuffer(data))) { goto end; }
            }

            uint8_t* writePos = data->blockBuffer + data->blockBufferPos;
            uint8_t* readPos = writePos - realDistance;

            if (realLength > realDistance) {
                for(uint32_t i = 0; i < realLength; i++) {
                    writePos[i] = readPos[i % realDistance];
                }
            }
            else {
                memcpy(writePos, readPos, realLength);
            }

            data->blockBufferPos += realLength;
        }

    } while(code->value != 256);

end:
    DBC_SCRATCH_POP();
    return error;
}

static ErrorCode readBlock(DBCDeflateData* data) {
    DBCOptNumber obit;

    bool last;
    uint8_t type;

    if (!((obit = bits(data, 1))).valid) { return obit.code; }
    last = obit.val.bit;

    if (!((obit = bits(data, 2))).valid) { return obit.code; }
    type = obit.val.u8;

    ErrorCode code;

    switch(type) {
        case 0: if ((code = readStored(data))) { return code; } break;
        case 1: if ((code = readStatic(data))) { return code; } break;
        case 2: if ((code = readDynamic(data))) { return code; } break;
        default: return ERR_INVALID_STATE;
    }

    data->blockBufferPos = 0;

    if (last) {
        data->state = EXHAUSTED;
    }

    return ERR_SUCCESS;
}

static DBCOptNumber deflateRead(DBCOptStream* stream, void* buffer, size_t size) {
    DBCDeflateData* data = stream->data.pointer;
    ErrorCode code;

    size_t readAmt = 0;
    uint8_t* writePos = buffer;
    size_t passes = 0;

    while(readAmt < size) {
        if (data->blockBufferPos >= data->blockBufferAvailable) {
            if (data->state == EXHAUSTED) {
                if (passes == 0) { return (DBCOptNumber){ .code = ERR_END_OF_STREAM }; }
                break;
            }

            if ((code = readBlock(data))) { return (DBCOptNumber){ .code = code }; }
        }

        size_t available = data->blockBufferAvailable - data->blockBufferPos;
        size_t toCopy = MIN(available, size);

        memcpy(writePos, data->blockBuffer + data->blockBufferPos, toCopy);

        writePos += toCopy;
        data->blockBufferPos += toCopy;
        readAmt += toCopy;

        passes++;
    }

    return (DBCOptNumber){
        .valid = true,
        .type = DBC_NUMBER_SIZE,
        .val.size = readAmt
    };
}

static void deflateClose(DBCOptStream* self) {
    DBCDeflateData* data = self->data.pointer;

    dbc_free(data->alloc, data->blockBuffer);
    dbc_free(data->alloc, data);

    memset(self, 0, sizeof(DBCOptDeflateStream));
}

DBCOptDeflateStream dbc_deflateDecompress(DBCOptStream* stream, DBCDeflateContext* nullable ctx) {
    DBCAllocator* a = ctx && ctx->alloc ? ctx->alloc : dbc_globalAllocator();

    DBCDeflateData* data = dbc_alloc(a, sizeof(DBCDeflateData));
    if (!data) { return (DBCOptDeflateStream){ .code = ERR_ALLOC_FAIL }; }

    size_t bytes = KILOBYTES(32) + 1;
    uint8_t* blockBuffer = dbc_alloc(a, bytes);
    if (!blockBuffer) {
        dbc_free(a, data);
        return (DBCOptDeflateStream){ .code = ERR_ALLOC_FAIL };
    }

    *data = (DBCDeflateData){
        .alloc = a,
        .source = stream,
        .blockBuffer = blockBuffer,
        .blockBufferSize = bytes,
        .maxAllowedBlockBuffer = ctx && ctx->maxBlockSize != 0 ? ctx->maxBlockSize : MEGABYTES(4),
    };

    return (DBCOptDeflateStream){
        .valid = true,
        .data.pointer = data,
        .read = deflateRead,
        .close = deflateClose,
    };
}

























void dbc_tansTable(uint8_t* symbols, uint32_t* frequencies, size_t tableSize, DBCTANSEntry* entriesOut) {

}

DBCOptStream dbc_tansEncoder(DBCOptStream* stream, DBCTANSEntry* table, size_t tableSize) {
    return (DBCOptStream){ .code = ERR_NOT_IMPLEMENTED };
}

DBCOptStream dbc_tansDecode(DBCOptStream* stream, DBCTANSEntry* table, size_t tableSize) {
    return (DBCOptStream){ .code = ERR_NOT_IMPLEMENTED };
}

