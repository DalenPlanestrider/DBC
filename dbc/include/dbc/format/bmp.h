#ifndef DBC_BMP_H
#define DBC_BMP_H

#include "dbc/core/core.h"
#include "dbc/system/file.h"

CPPGUARD

PACKED_STRUCT(DBCBMPFileHeader, {
    char header[2];
    uint32_t fileSize;
    uint16_t reserved1;
    uint16_t reserved2;
    uint32_t imgDataOffset;
});


static_assert(sizeof(DBCBMPFileHeader) == 14, "Invalid size BMP file header");

// Uses the BITMAPINFOHEADER format: https://en.wikipedia.org/wiki/BMP_file_format
PACKED_STRUCT(DBCBMPDIBHeader, {
    uint32_t headerSize;
    uint32_t imgWidthPix;
    uint32_t imgHeightPix;
    uint16_t colorPlanes;
    uint16_t bitsPerPixel;
    uint32_t compressionMethod;
    uint32_t imgSizeBytes;
    int32_t horizPPM;
    int32_t vertPPM;
    uint32_t colorsInPalette;
    uint32_t importantColors;
});


ErrorCode dbc_bmpWrite(DBCOptFile* file, const void* data, size_t width, size_t height, size_t channels);

CPPEND

static_assert(sizeof(DBCBMPDIBHeader) == 40, "Invalid size BMP DIB header");

#endif // DBC_BMP_H