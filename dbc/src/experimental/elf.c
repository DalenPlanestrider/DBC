#include "dbc/experimental/elf.h"

DBCOptElf64FileHeader dbc_elf64ReadFileHeader(DBCOptFile* file) {
    if (file->code) {
        return (DBCOptElf64FileHeader){ .code = ERR_INVALID_STATE };
    }

    DBCOptNumber res = dbc_fileTell(file);
    DBCElf64FileHeader header;
    size_t curPos;
    char magic[4] = { 0x7f, 'E', 'L', 'F' };

    if (res.code) {
        return (DBCOptElf64FileHeader){ .code = res.code };
    }

    curPos = res.val.size;

    res = dbc_fileRead(file, &header, sizeof(header));

    if (res.code) {
        dbc_fileSeek(file, curPos, DBC_SEEK_SET);
        return (DBCOptElf64FileHeader){ .code = res.code };
    }

    if (
        header.e_ident.ei_mag[0] != magic[0] ||
        header.e_ident.ei_mag[1] != magic[1] ||
        header.e_ident.ei_mag[2] != magic[2] ||
        header.e_ident.ei_mag[3] != magic[3]
    ) {
        dbc_fileSeek(file, curPos, DBC_SEEK_SET);
        return (DBCOptElf64FileHeader){ .code = ERR_WRONG_TYPE };
    }

    return (DBCOptElf64FileHeader){
        .valid = true,
        .code = ERR_SUCCESS,
        .header = header
    };
}

DBCOptNumber dbc_elf64ReadProgramHeaders(DBCOptFile* file, DBCElf64FileHeader* fileHeader, DBCElf64ProgHeader* progHeadersOut) {
    DBCOptNumber res = dbc_fileSeek(file, fileHeader->e_phoff, DBC_SEEK_SET);
    if (!res.valid) { return res; }

    size_t bytes = fileHeader->e_phentsize * fileHeader->e_phnum;

    return dbc_fileRead(file, progHeadersOut, bytes);
}

DBCOptNumber dbc_elf64ReadSectionHeaders(DBCOptFile* file, DBCElf64FileHeader* fileHeader, DBCElf64SectHeader* sectHeadersOut) {
    DBCOptNumber res = dbc_fileSeek(file, fileHeader->e_shoff, DBC_SEEK_SET);
    if (!res.valid) { return res; }

    size_t bytes = fileHeader->e_shentsize * fileHeader->e_shnum;

    return dbc_fileRead(file, sectHeadersOut, bytes);
}


DBCOptElfInfo dbc_elfRead(DBCOptFile* file, DBCAllocator* nullable alloc) {
    ErrorCode code;
    DBCAllocator* a = alloc ? alloc : dbc_globalAllocator();

    DBCOptElf64FileHeader ofheader = dbc_elf64ReadFileHeader(file);
    if (!ofheader.valid) { return (DBCOptElfInfo){ .code = ofheader.code }; }

    DBCOptElfInfo einfo = {
        .valid = true,
        .code = ERR_SUCCESS,
        .info = {
            .alloc = a,
            .fileHeader = ofheader.header,
            .programHeaders = dbc_alloc(a, ofheader.header.e_phnum * ofheader.header.e_phentsize),
            .sectionHeaders = dbc_alloc(a, ofheader.header.e_shnum * ofheader.header.e_shentsize)
        }
    };

    if (!einfo.info.programHeaders || !einfo.info.sectionHeaders) {
        code = ERR_ALLOC_FAIL;
        goto fail;
    }

    DBCOptNumber osize = dbc_elf64ReadProgramHeaders(file, &einfo.info.fileHeader, einfo.info.programHeaders);
    if (!osize.valid) {
        code = osize.code;
        goto fail;
    }

    osize = dbc_elf64ReadSectionHeaders(file, &einfo.info.fileHeader, einfo.info.sectionHeaders);
    if (!osize.valid) {
        code = osize.code;
        goto fail;
    }

    DBCElf64SectHeader* strtab = &einfo.info.sectionHeaders[einfo.info.fileHeader.e_shstrndx];

    size_t nameArrayBytes = einfo.info.fileHeader.e_shnum * sizeof(str*);
    einfo.info.sectionNames = dbc_alloc(einfo.info.alloc, nameArrayBytes);
    memset(einfo.info.sectionNames, 0, nameArrayBytes);

    strbuf buf = dbc_strbufStack(2048);

    for(size_t i = 0; i < einfo.info.fileHeader.e_shnum; i++) {
        DBCElf64SectHeader* section = &einfo.info.sectionHeaders[i];

        osize = dbc_fileSeek(file, strtab->sh_offset + section->sh_name, DBC_SEEK_SET);
        if (!osize.valid) {
            code = osize.code;
            goto fail;
        }

        char chara;
        do { // TODO: read in chunks for perf reasons
            dbc_fileRead(file, &chara, 1);

            if (chara != 0) {
                dbc_strbufAppendChar(&buf, chara);
            }
        } while(chara != '\0');

        if (dbc_strlenStrbuf(&buf) > 0) {
            einfo.info.sectionNames[i] = dbc_strdupStrbuf(a, &buf);
            dbc_strbufClear(&buf);
        }
    }
    

    return einfo;

fail:
    for(size_t i = 0; i < einfo.info.fileHeader.e_shnum; i++) {
        dbc_free(a, einfo.info.sectionNames[i]);
    }

    dbc_free(a, einfo.info.sectionNames);

    dbc_free(a, einfo.info.programHeaders);
    dbc_free(a, einfo.info.sectionHeaders);
    return (DBCOptElfInfo){ .code = code };
    
}



