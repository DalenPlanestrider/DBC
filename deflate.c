#include "dbc/experimental/zip.h"
#include "dbc/system/file.h"
#include "dbc/util/entrypoint.h"
#include "dbc/math/algo.h"
#include "dbc/core/log.h"

void test1() {
    DBC_TRACE("Deflate test 1");
    const char* text = "Hello world!";
    uint16_t len = dbc_strlenCstr(text);
    uint16_t nlen = ~len;
    uint8_t header = 0b00000001;

    char data[17] = {0};
    memcpy(data, &header, 1);
    memcpy(data + 1, &len, sizeof(len));
    memcpy(data + 3, &nlen, sizeof(nlen));
    memcpy(data + 5, text, len);


    DBCOptStream dataStream = dbc_dataStream(data, sizeof(data), DBC_STREAM_FLAG_READABLE);
    DBC_ASSERT(dataStream.valid, "Failed to create data stream: {code}", dataStream.code);
    DBCOptDeflateStream deflateStream = dbc_deflateDecompress(&dataStream, NULL);
    DBC_ASSERT(deflateStream.valid, "Failed to create deflate stream: {code}", dataStream.code);


    char buffer[32] = {0};
    DBCOptNumber osize = dbc_streamRead(&deflateStream, buffer, sizeof(buffer) - 1);
    DBC_ASSERT(osize.valid, "Failed to read from deflate stream: {code}", osize.code);

    DBC_ASSERT(dbc_strequal(buffer, text), "Read incorrect text");

    osize = dbc_streamRead(&deflateStream, buffer, sizeof(buffer) - 1);
    DBC_ASSERT(!osize.valid && osize.code == ERR_END_OF_STREAM, "Stream read past end");

    dbc_streamClose(&deflateStream);
}

void test2() {
    DBC_TRACE("Deflate test 2");
    const char* text1 = "Hello ";
    const char* text2 = "world!";
    uint16_t len1 = dbc_strlenCstr(text1);
    uint16_t len2 = dbc_strlenCstr(text2);

    // First block - not final
    uint8_t header1 = 0b00000000;  // not final, stored
    uint16_t nlen1 = ~len1;

    // Second block - final
    uint8_t header2 = 0b00000001;  // final, stored
    uint16_t nlen2 = ~len2;

    char data[32] = {0};
    size_t pos = 0;

    // Block 1
    memcpy(data + pos, &header1, 1); pos += 1;
    memcpy(data + pos, &len1, sizeof(len1)); pos += 2;
    memcpy(data + pos, &nlen1, sizeof(nlen1)); pos += 2;
    memcpy(data + pos, text1, len1); pos += len1;

    // Block 2
    memcpy(data + pos, &header2, 1); pos += 1;
    memcpy(data + pos, &len2, sizeof(len2)); pos += 2;
    memcpy(data + pos, &nlen2, sizeof(nlen2)); pos += 2;
    memcpy(data + pos, text2, len2); pos += len2;

    DBCOptStream dataStream = dbc_dataStream(data, sizeof(data), DBC_STREAM_FLAG_READABLE);
    DBC_ASSERT(dataStream.valid, "Failed to create data stream: {code}", dataStream.code);
    DBCOptDeflateStream deflateStream = dbc_deflateDecompress(&dataStream, NULL);
    DBC_ASSERT(deflateStream.valid, "Failed to create deflate stream: {code}", dataStream.code);


    char buffer[32] = {0};
    DBCOptNumber osize = dbc_streamRead(&deflateStream, buffer, sizeof(buffer) - 1);
    DBC_ASSERT(osize.valid, "Failed to read from deflate stream: {code}", osize.code);

    DBC_ASSERT(dbc_strequal(buffer, "Hello world!"), "Read incorrect text");

    osize = dbc_streamRead(&deflateStream, buffer, sizeof(buffer) - 1);
    DBC_ASSERT(!osize.valid && osize.code == ERR_END_OF_STREAM, "Stream read past end");

    dbc_streamClose(&deflateStream);
}

/*
 This test actually works fine last I checked, but it doesn't actually test deflate, lol
 Since when a zip stores a file, it does so fully without using deflate
void test3() {
    DBC_TRACE("Deflate test 3");

    DBCOptZipArchive z;
    defer(z = dbc_zipOpen("../data/zip/stored.zip", NULL), dbc_zipClose(&z)) {
        DBC_ASSERT(z.valid, "Failed to open zip archive: {code}", z.code);

        DBCOptZipFile zf;
        defer(zf = dbc_zipFileOpen(&z, "stored.txt", NULL), dbc_zipFileClose(&zf)) {
            DBC_ASSERT(zf.valid, "Failed to open zip file: {code}", zf.code);

            char buffer[32] = {0};

            DBCOptNumber osize = dbc_streamRead(&zf, buffer, sizeof(buffer) - 1);
            DBC_ASSERT(osize.valid, "Failed to read from deflate stream: {code}", osize.code);

            DBC_ASSERT(dbc_strequal(buffer, "Hello world!"), "Read incorrect text");

            osize = dbc_streamRead(&zf, buffer, sizeof(buffer) - 1);
            DBC_ASSERT(!osize.valid && osize.code == ERR_END_OF_STREAM, "Stream read past end");
        }
    }
}
*/

void test3() {
    DBC_TRACE("Deflate test 3");

    DBCOptFile f = dbc_fileOpen("../data/zip/medium.raw", "r", NULL);
    DBC_ASSERT(f.valid, "Failed to open raw file: {code}", f.code);

    DBCOptDeflateStream deflateStream = dbc_deflateDecompress(&f, NULL);

    char chunk[512] = {0};
    DBCOptNumber onum = dbc_streamRead(&deflateStream, chunk, sizeof(chunk) - 1);
    DBC_ASSERT(onum.valid, "Failed to read data from file: {code}", onum.code);

    dbc_fileClose(&f);
    dbc_streamClose(&deflateStream);
}

ErrorCode dbc_main(int argc, const char* const* argv) {
    test1();
    test2();
    test3();

    return ERR_SUCCESS;
}
