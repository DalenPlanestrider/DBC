#include "dbc/format/bmp.h"
#include "dbc/math/math.h"


ErrorCode dbc_bmpWrite(DBCOptFile* file, const void* data, size_t width, size_t height, size_t channels) {
    PARAM_CHECK(data && width > 0 && height > 0 && channels >= 1 && channels <= 4, return ERR_ILLEGAL_PARAMS; );
    if (!file->valid) { return ERR_OPT_INVALID; }

    size_t realChan = CLAMP(channels, 3, 4);
    size_t imgSizeBytes = width * height * realChan;
    size_t rowSize = (width * realChan + 3) & ~3;

    DBCBMPFileHeader fheader = {
        .header = { 'B', 'M' },
        .fileSize = sizeof(DBCBMPFileHeader) + sizeof(DBCBMPDIBHeader) + imgSizeBytes,
        .imgDataOffset = sizeof(DBCBMPFileHeader) + sizeof(DBCBMPDIBHeader),
    };

    DBCBMPDIBHeader dheader = {
        .headerSize = sizeof(DBCBMPDIBHeader),
        .imgWidthPix = width,
        .imgHeightPix = height,
        .colorPlanes = 1,
        .bitsPerPixel = realChan * 8,
        .imgSizeBytes = imgSizeBytes,
    };

    dbc_fileWrite(file, &fheader, sizeof(fheader));
    dbc_fileWrite(file, &dheader, sizeof(dheader));

    char padding[3] = {0};
    size_t paddingSize = rowSize - width * realChan;
    char zero = 0;

    for (size_t y = height; y > 0; y--) {
        size_t rowStartIndex = (y - 1) * width * channels;

        for (size_t x = 0; x < width; x++) {
            const char* p = ((const char*)data) + (rowStartIndex + x * channels);

            if (channels == 4) {
                dbc_fileWrite(file, p + 2, 1);
                dbc_fileWrite(file, p + 1, 1);
                dbc_fileWrite(file, p, 1);
                dbc_fileWrite(file, p + 3, 1);
            } else if (channels == 3) {
                dbc_fileWrite(file, p + 2, 1);
                dbc_fileWrite(file, p + 1, 1);
                dbc_fileWrite(file, p, 1);
            } else if (channels == 2) {
                dbc_fileWrite(file, &zero, 1);
                dbc_fileWrite(file, p + 1, 1);
                dbc_fileWrite(file, p, 1);
            } else if (channels == 1) {
                dbc_fileWrite(file, p, 1);
                dbc_fileWrite(file, p, 1);
                dbc_fileWrite(file, p, 1);
            }
        }
        if (paddingSize > 0) {
            dbc_fileWrite(file, padding, paddingSize);
        }
    }

    return ERR_SUCCESS;
}