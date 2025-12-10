#ifndef DBC_DWARF_H
#define DBC_DWARF_H

#include "dbc/core/core.h"
#include "dbc/core/stream.h"
#include "dbc/core/string.h"

// DWARF attribute forms (essentially the binary encoding) - stored in LEB128 form
//      Name                    Value       Class
#define DW_FORM_addr            0x01 //     address
#define DW_FORM_block2          0x03 //     block
#define DW_FORM_block4          0x04 //     block
#define DW_FORM_data2           0x05 //     constant
#define DW_FORM_data4           0x06 //     constant
#define DW_FORM_data8           0x07 //     constant
#define DW_FORM_string          0x08 //     string
#define DW_FORM_block           0x09 //     block
#define DW_FORM_block1          0x0a //     block
#define DW_FORM_data1           0x0b //     constant
#define DW_FORM_flag            0x0c //     flag
#define DW_FORM_sdata           0x0d //     constant
#define DW_FORM_strp            0x0e //     string
#define DW_FORM_udata           0x0f //     consant
#define DW_FORM_ref_addr        0x10 //     reference
#define DW_FORM_ref1            0x11 //     reference
#define DW_FORM_ref2            0x12 //     reference
#define DW_FORM_ref4            0x13 //     reference
#define DW_FORM_ref8            0x14 //     reference
#define DW_FORM_ref_udata       0x15 //     reference
#define DW_FORM_indirect        0x16 //     ???
#define DW_FORM_sec_offset      0x17 //     addrptr, lineptr, loclist, loclistsptr, macptr, rnglist, rnglistsptr, stroffsetsptr
#define DW_FORM_exprloc         0x18 //     exprloc
#define DW_FORM_flag_present    0x19 //     flag
#define DW_FORM_strx            0x1a //     string
#define DW_FORM_addrx           0x1b //     address
#define DW_FORM_ref_sup4        0x1c //     reference
#define DW_FORM_str_sup         0x1d //     string
#define DW_FORM_data16          0x1e //     constant
#define DW_FORM_line_strp       0x1f //     string
#define DW_FORM_reg_sig8        0x20 //     reference
#define DW_FORM_implicit_const  0x21 //     constant
#define DW_FORM_loclistx        0x22 //     loclist
#define DW_FORM_rnglistx        0x23 //     rnglist
#define DW_FORM_ref_sup8        0x24 //     reference
#define DW_FORM_strx1           0x25 //     string
#define DW_FORM_strx2           0x26 //     string
#define DW_FORM_strx3           0x27 //     string
#define DW_FORM_strx4           0x28 //     string
#define DW_FORM_addrx1          0x29 //     address
#define DW_FORM_addrx2          0x2a //     address
#define DW_FORM_addrx3          0x2b //     address
#define DW_FORM_addrx4          0x2c //     address

// DWARF Attribute type (essentially what the attribute represents)
//      Name                        Value           Class                                   Usage
#define DW_AT_sibling               0x01 //         reference            
#define DW_AT_location              0x02 //         exprloc, loclist
#define DW_AT_name                  0x03 //         string
#define DW_AT_ordering              0x09 //         constant
#define DW_AT_byte_size             0x0b //         constant, exprloc, reference
#define DW_AT_bit_size              0x0d //         constant, exprloc, reference
#define DW_AT_stmt_list             0x10 //         lineptr
#define DW_AT_low_pc                0x11 //         address
#define DW_AT_high_pc               0x12 //         address, constant
#define DW_AT_language              0x13 //         constant
#define DW_AT_discr                 0x15 //         reference
#define DW_AT_discr_value           0x16 //         constant
#define DW_AT_visibility            0x17 //         constant
#define DW_AT_import                0x18 //         reference
#define DW_AT_string_length         0x19 //         exprloc, loclist, reference
#define DW_AT_common_reference      0x1a //         reference
#define DW_AT_comp_dir              0x1b //         string
#define DW_AT_const_value           0x1c //         block, constant, string
#define DW_AT_containing_type       0x1d //         reference
#define DW_AT_default_value         0x1e //         constant, reference, flag
#define DW_AT_inline                0x20 //         constant
#define DW_AT_is_optional           0x21 //         flag
#define DW_AT_lower_bound           0x23 //         constant, exprloc, reference
#define DW_AT_producer              0x25 //         string
#define DW_AT_prototyped            0x27 //         flag
#define DW_AT_return_addr           0x2a //         exprloc, loclist
#define DW_AT_start_scope           0x2c //         constant, rnglist
#define DW_AT_bit_stride            0x2e //         constant, exprloc, reference
#define DW_AT_upper_bound           0x2f //         constant, exprloc, reference
#define DW_AT_abstract_origin       0x31 //         reference
#define DW_AT_accessibility         0x32 //         constant
#define DW_AT_address_class         0x33 //         consant
#define DW_AT_artificial            0x34 //         flag
#define DW_AT_base_types            0x35 //         reference
#define DW_AT_calling_convention    0x36 //         constant
#define DW_AT_count                 0x37 //         constant, exprloc, reference
#define DW_AT_data_member_location  0x38 //         constant, exprloc, loclist
#define DW_AT_decl_column           0x39 //         constant
#define DW_AT_decl_file             0x3a //         constant
#define DW_AT_decl_line             0x3b //         constant
#define DW_AT_declaration           0x3c //         flag
#define DW_AT_discr_list            0x3d //         block
#define DW_AT_encoding              0x3e //         constant
#define DW_AT_external              0x3f //         flag
#define DW_AT_frame_base            0x40 //         exprloc, loclist
#define DW_AT_friend                0x41 //         reference
#define DW_AT_identifier_case       0x42 //         constant
#define DW_AT_namelist_item         0x44 //         reference
#define DW_AT_priority              0x45 //         reference
#define DW_AT_segment               0x46 //         exprloc, loclist
#define DW_AT_specification         0x47 //         reference
#define DW_AT_static_link           0x48 //         exprloc, loclist
#define DW_AT_type                  0x49 //         reference
#define DW_AT_use_location          0x4a //         exprloc, loclist
#define DW_AT_variable_parameter    0x4b //         flag
#define DW_AT_virtuality            0x4c //         constant
#define DW_AT_vtable_elem_location  0x4d //         exprloc, loclist
#define DW_AT_allocated             0x4e //         constant, exprloc, reference
#define DW_AT_associated            0x4f //         constant, exprloc, reference
#define DW_AT_data_location         0x50 //         exprloc
#define DW_AT_byte_stride           0x51 //         constant, exprloc, reference
#define DW_AT_entry_pc              0x52 //         address, constant
#define DW_AT_use_UTF8              0x53 //         flag
#define DW_AT_extension             0x54 //         reference
#define DW_AT_ranges                0x55 //         rnglist
#define DW_AT_trampoline            0x56 //         address, flag, reference, string
#define DW_AT_call_column           0x57 //         constant
#define DW_AT_call_file             0x58 //         constant
#define DW_AT_call_line             0x59 //         constant
#define DW_AT_description           0x5a //         string
#define DW_AT_binary_scale          0x5b //         constant
#define DW_AT_decimal_scale         0x5c //         constant
#define DW_AT_small                 0x5d //         reference
#define DW_AT_decimal_sign          0x5e //         constant
#define DW_AT_digit_count           0x5f //         constant
#define DW_AT_picture_string        0x60 //         string
#define DW_AT_mutable               0x61 //         flag
#define DW_AT_thread_scaled         0x62 //         flag
#define DW_AT_explicit              0x63 //         flag
#define DW_AT_object_pointer        0x64 //         reference
#define DW_AT_endianity             0x65 //         constant
#define DW_AT_elemental             0x66 //         flag
#define DW_AT_pure                  0x67 //         flag
#define DW_AT_recursive             0x68 //         flag
#define DW_AT_signature             0x69 //         reference
#define DW_AT_main_subprogram       0x6a //         flag
#define DW_AT_data_bit_offset       0x6b //         constant
#define DW_AT_const_expr            0x6c //         flag
#define DW_AT_enum_class            0x6d //         flag
#define DW_AT_linkage_name          0x6e //         string
#define DW_AT_string_length_bit_size    0x6f //     constant
#define DW_AT_string_length_byte_size   0x70 //     constant
#define DW_AT_rank                  0x71 //         constant, exprloc
#define DW_AT_str_offsets_base      0x72 //         stroffsetsptr
#define DW_AT_addr_base             0x73 //         addrptr
#define DW_AT_rnglists_base         0x74 //         rnglistptr
#define DW_AT_dwo_name              0x76 //         string
#define DW_AT_reference             0x77 //         flag
#define DW_AT_rvalue_reference      0x78 //         flag
#define DW_AT_macros                0x79 //         macptr
#define DW_AT_call_all_calls        0x7a //         flag
#define DW_AT_call_all_source_calls 0x7b //         flag
#define DW_AT_call_all_tail_calls   0x7c //         flag
#define DW_AT_call_return_pc        0x7d //         adress
#define DW_AT_call_value            0x7e //         exprloc
#define DW_AT_call_origin           0x7f //         exprloc
#define DW_AT_call_paramater        0x80 //         reference
#define DW_AT_call_pc               0x81 //         address
#define DW_AT_call_tail_call        0x82 //         flag
#define DW_AT_call_target           0x83 //         exprloc
#define DW_AT_call_target_clobbered 0x84 //         exprloc
#define DW_AT_call_data_location    0x85 //         exprloc
#define DW_AT_call_data_value       0x86 //         exprloc
#define DW_AT_noreturn              0x87 //         flag
#define DW_AT_alignment             0x88 //         constant
#define DW_AT_export_symbols        0x89 //         flag
#define DW_AT_deleted               0x8a //         flag
#define DW_AT_defaulted             0x8b //         constant
#define DW_AT_loclists_base         0x8c //         loclistsptr




typedef union {
    uint64_t addr;
    str* string;
    uint8_t data1;
} DWARFAttribValue;

typedef struct DWARFAttrib {
    uint32_t attribCode;
    uint32_t attribForm;
    DWARFAttribValue value;
} DWARFAttrib;

typedef struct DWARFDIE {
    uint32_t abbrevCode;
    size_t attribCount;
    DWARFAttrib* attribs;
} DWARFDIE;

//uint32_t read_leb128(void** readHead);



#endif //DBC_DWARF_H