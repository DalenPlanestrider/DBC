#ifndef DBC_ELF_H
#define DBC_ELF_H

#include "dbc/core/core.h"
#include "dbc/system/file.h"

// File header enums

// ei_osabi values
#define EIDENT_SYSV     0x0
#define EIDENT_HPUX     0x01
#define EIDENT_NETBSD   0x02
#define EIDENT_LINUX    0x03
#define EIDENT_GNUHURD  0x04
#define EIDENT_SOLARIS  0x06
#define EIDENT_AIX      0x07
#define EIDENT_IRIX     0x08
#define EIDENT_FREEBSD  0x09
#define EIDENT_TRU64    0x0A
#define EIDENT_NOVELL   0x0B
#define EIDENT_OPENBSD  0x0C
#define EIDENT_NONSTOP  0x0E
#define EIDENT_AROS     0x0F
#define EIDENT_FENIXOS  0x10
#define EIDENT_NUXI     0x11
#define EIDENT_OPENVOS  0x12

// e_type values
#define ET_NONE 0x00
#define ET_REL  0x01
#define ET_EXEC 0x02
#define ET_DYN  0x03
#define ET_CORE 0x04

// e_machine values
// TODO: add more later
#define EM_AMD64 0x3E


// Program header enums

// p_type values
#define PT_NULL     0x00
#define PT_LOAD     0x01
#define PT_DYNAMIC  0x02
#define PT_INTERP   0x03
#define PT_NOTE     0x04
#define PT_SHLIB    0x05
#define PT_PHDR     0x06
#define PT_TLS      0x07

// p_flags values (bitfield)
#define PF_X 0x01 // Executable segment
#define PF_W 0x02 // Writable segment
#define PF_R 0x04 // Readable segment


// Section header enums
// sh_type values
#define SHT_NULL            0x00    // Unusued section
#define SHT_PROGBITS        0x01    // Program data
#define SHT_SYMTAB          0x02    // Symbol table
#define SHT_STRTAB          0x03    // String table
#define SHT_RELA            0x04    // Relocation entries, with addends
#define SHT_HASH            0x05    // Symbol hash table
#define SHT_DYNAMIC         0x06    // Dynamic link info
#define SHT_NOTE            0x07    // Notes
#define SHT_NOBITS          0x08    // Program space w/o data (bss)
#define SHT_REL             0x09    // Reloaction entries, no adends
#define SHT_SHLIB           0x0A    // Reserved
#define SHT_DYNSYM          0x0B    // Dynamic linker symbol table
#define SHT_INIT_ARRAY      0x0E    // Array of constructors
#define SHT_FINI_ARRAY      0x0F    // Array of destructors
#define SHT_PREINIT_ARRAY   0x10    // Array of pre-constructors
#define SHT_GROUP           0x11    // Section grouping
#define SHT_SYMTAB_SHNDX    0x12    // Extended section indices
#define SHT_NUM             0x13    // Number of defined types

// sh_flags values (bitfield)
#define SHF_WRITE           0x01    // Writable
#define SHF_ALLOC           0x02    // Occupies memory during execution
#define SHF_EXECINSTR       0x04    // Executable
#define SHF_MERGE           0x10    // Might be merged
#define SHF_STRINGS         0x20    // Contains null terminated strings
#define SHF_INFO_LINK       0x40    // sh_info contains SHT index
#define SHF_LINK_ORDER      0x80    // Preserve info after combining
#define SHF_OS_NONCORMING   0x100   // Non-standard OS specific handling required
#define SHF_GROUP           0x200   // Section is a member of a group
#define SHF_TLS             0x400   // Section holds thread-local data



PACKED_STRUCT(DBCElf64FileHeader, {
    struct {
        uint8_t ei_mag[4];      // Magic number
        uint8_t ei_class;       // 32 (1) or 64 (2) bit
        uint8_t ei_data;        // Endiannes (1 = litte) (2 = big)
        uint8_t ei_version;     // Elf e_ident version
        uint8_t ei_osabi;       // Operating system ABI
        uint8_t ei_abiversion;  // Operating sysetm ABI version
        uint8_t ei_pad[7];
    } e_ident;

    uint16_t e_type;            // Object file type
    uint16_t e_machine;         // ISA
    uint32_t e_version;         // Elf header version
    uint64_t e_entry;           // Memory address of the entry point
    uint64_t e_phoff;           // Offset of the program header table
    uint64_t e_shoff;           // Offset of the section header table
    uint32_t e_flags;           // Architecture dependent
    uint16_t e_ehsize;          // Size of this header
    uint16_t e_phentsize;       // Size of program header table entries
    uint16_t e_phnum;           // Number of program header table entries
    uint16_t e_shentsize;       // Size of section header table entries
    uint16_t e_shnum;           // Number of section header table entries
    uint16_t e_shstrndx;        // Index of the section header table entry, which contains the section names
});

static_assert(sizeof(DBCElf64FileHeader) == 0x40, "Invalid sized Elf64 file header");

PACKED_STRUCT(DBCElf64ProgHeader, {
    uint32_t p_type;
    uint32_t p_flags;
    uint64_t p_offset;
    uint64_t p_vaddr;
    uint64_t p_paddr;
    uint64_t p_filesz;
    uint64_t p_memsz;
    uint64_t p_align;
});

static_assert(sizeof(DBCElf64ProgHeader) == 0x38, "Invalid sized Elf64 program header");

PACKED_STRUCT(DBCElf64SectHeader, {
    uint32_t sh_name;
    uint32_t sh_type;
    uint64_t sh_flags;
    uint64_t sh_addr;
    uint64_t sh_offset;
    uint64_t sh_size;
    uint32_t sh_link;
    uint32_t sh_info;
    uint64_t sh_addralign;
    uint64_t sh_entsize;
});

static_assert(sizeof(DBCElf64SectHeader) == 0x40, "Invalid sized Elf64 section header");


typedef struct DBCOptElf64FileHeader {
    bool valid;
    ErrorCode code;
    DBCElf64FileHeader header;
} DBCOptElf64FileHeader;

DBCOptElf64FileHeader dbc_elf64ReadFileHeader(DBCOptFile* file);
DBCOptNumber dbc_elf64ReadProgramHeaders(DBCOptFile* file, DBCElf64FileHeader* fileHeader, DBCElf64ProgHeader* progHeadersOut);
DBCOptNumber dbc_elf64ReadSectionHeaders(DBCOptFile* file, DBCElf64FileHeader* fileHeader, DBCElf64SectHeader* sectHeadersOut);

typedef struct DBCElfInfo {
    DBCAllocator* alloc;
    DBCElf64FileHeader fileHeader;
    DBCElf64ProgHeader* programHeaders;
    DBCElf64SectHeader* sectionHeaders;
    str** sectionNames;
} DBCElfInfo;

typedef struct DBCOptElfInfo {
    bool valid;
    ErrorCode code;
    DBCElfInfo info;
} DBCOptElfInfo;

DBCOptElfInfo dbc_elfRead(DBCOptFile* file, DBCAllocator* nullable alloc);
void dbc_elfDeinit(DBCOptElfInfo* info);

#endif