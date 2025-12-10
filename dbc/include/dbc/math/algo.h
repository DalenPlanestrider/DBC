#ifndef DBC_ALGO_H
#define DBC_ALGO_H

#include "dbc/core/stream.h"
#include "dbc/core/allocator.h"

CPPGUARD

typedef DBCOptStream DBCOptDeflateStream;

typedef struct DBCDeflateContext {
    DBCAllocator* alloc;

    // If set, the deflate stream takes ownership of the parent stream,
    // meaning that closing the deflate stream closes the passed in stream as well
    //
    // Default: false
    bool takeOwnership;

    // The maximum size of a block in the stream. Should be large enough to handle
    // reasonable files and data, but small enough to prevent malicious files
    // from exhausting resources. 0 defaults it, -1 disables it.
    //
    // Default: 4mb
    ssize_t maxBlockSize;
} DBCDeflateContext;

DBCOptDeflateStream dbc_deflateDecompress(DBCOptStream* stream, DBCDeflateContext* nullable ctx);


typedef struct {
    uint8_t symbol;
    uint32_t nextState;
} DBCTANSEntry;

void dbc_tansTable(uint8_t* symbols, uint32_t* frequencies, size_t tableSize, DBCTANSEntry* entriesOut);

DBCOptStream dbc_tansEncoder(DBCOptStream* stream, DBCTANSEntry* table, size_t tableSize);
DBCOptStream dbc_tansDecode(DBCOptStream* stream, DBCTANSEntry* table, size_t tableSize);

CPPEND

#endif // DBC_ALGO_H