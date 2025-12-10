#ifndef DBC_SHAPING_H
#define DBC_SHAPING_H

#include "dbc/core/core.h"
#include "dbc/core/string.h"

#define DBC_SHINST_NOP 0                // NOP              - do nothing
#define DBC_SHINST_EXIT 1               // EXIT [code]      - exit the program
#define DBC_SHINST_PUSHNUM_IM 2         // PUSHNI [number]  - push a number on the stack
#define DBC_SHINST_PUSHPTR_IM 3         // PUSHPI [pointer] - push a pointer on the stack
#define DBC_SHINST_POP 4                // POP              - pop the top value of the stack
#define DBC_SHINST_RET 5                // RET              - return to the pointer on the top of the stack
#define DBC_SHINST_JMP_IM 6             // JMPI [pointer]   - jmp to a pointer
#define DBC_SHINST_EQUAL 7              // EQUAL            - compare top two values of the stack
#define DBC_SHINST_NOT 8                // NOT              - logical not the top of the stack
#define DBC_SHINST_COPY_CODEPOINT_IM 9  // CPYCI [offset]   - copy a codepoint from input[offset] to the stack
#define DBC_SHINST_SHLEFT_IM 10         // SHLI [amt]       - shift the top of the stack amt left
#define DBC_SHINST_SHRIGHT_IM 11        // SHRI [amt]       - shift the top of the stack amt right
#define DBC_SHINST_BAND 21              // BAND             - binary and top two values of the stack
#define DBC_SHINST_BOR 22               // BOR              - binary or top two values of the stack
#define DBC_SHINST_BNOT 23              // BNOT             - binary not top of the stack
#define DBC_SHINST_DUP 24               // DUP              - duplicate the top of the stack
#define DBC_SHINST_BACK_IM 25           // BKIM [amt]       - duplicate the value from [amt] back into the stack
#define DBC_SHINST_COPY_CODEPOINT 26    // CPYC             - copy a codepont from input[top of stack] to the stack
#define DBC_SHINST_SHLEFT 27            // SHL              - pop the top of the stack, then shift the next value left by that amount
#define DBC_SHINST_SHRIGHT 28           // SHR              - pop the top of the stack, then shift the next value right by that amount
#define DBC_SHINST_INC 29               // INC              - increment the top of the stack
#define DBC_SHINST_DEC 30               // DEC              - decrement the top of the stack
#define DBC_SHINST_ADD 31               // ADD              - sum the top two of the stack
#define DBC_SHINST_SUB 32               // SUB              - sub the top two of the stack
#define DBC_SHINST_MUL 33               // MUL              - multiply the top two of the stack
#define DBC_SHINST_DIV 34               // DIV              - divide the top two of the stack
#define DBC_SHINST_MOD 35               // MOD              - modulus the top two of the stack
#define DBC_SHINST_START_LINE 36        // SLINE            - start a line, a section of text that can't be split across lines
#define DBC_SHINST_END_LINE 37          // ELINE            - end the current line
#define DBC_SHINST_GLYPH_QUERY 38       // QGLYF            - query if a specific glyph exists
#define DBC_SHINST_CREATE_GLYPH_IM 39   // CGLYFI [codepoint] - create a glyph of the chosen code point
#define DBC_SHINST_CREATE_GLYPH 40      // CGLYF            - create a glpyh from the top of the stack
#define DBC_SHINST_ERASE_GLYPH_TOP 41   // EGLYFT           - erase the last glyph
#define DBC_SHINST_ERASE_GLYPH_IM 42    // EGLYFI [index]   - erase a glyph from output[index]
#define DBC_SHINST_ERASE_GLYPH 43       // EGLYF            - erase a glyph from output[top of stack]
#define DBC_SHINST_READ_DATA_IM 44      // READI [slot] [index] - copy a value from data source [slot], at location [index]
#define DBC_SHINST_READ_DATA 45         // READ [slot]      - copy a value from data source [slot], at location [top of stack]
#define DBC_SHINST_RETURN_VAL_IM 46     // RETVI [value]    - return, pushing the value to the top of the stack
#define DBC_SHINST_RETURN 47            // RETV             - return, leaving the current top of the stack intact
#define DBC_SHINST_CHANGE_DIR_IM 48     // CDIRI [value]    - change text direction to [value] (0,1,2,3) -> (LTR, RTL, TTB, BTT)
#define DBC_SHINST_PUSH_HERE 49         // PUSHH            - pushes the current instruction pointer
#define DBC_SHINST_COPY_LENGTH 50       // CPYLE            - copies the string's length to the stack
#define DBC_SHINST_JMP_CONDITIONAL_IM 51 // JMPCI [value]    - jump to the given address, if the top of the stack is true

/*
Program format

Program header          - some high level config for the program
[version]               - the min version of the VM the program requires
[num slots]             - the number of data slots the program stores
[num hints]             - the number of program hints the program stores
[program offset]        - the absolute offset to jump to the program

Hint table              - a list of hints to the VM about how to optimize or run the program
[Hint ID][params] ...   - each hint's layout is determined by what type of hint it is

Slot table              - describes the layout of the slots, their absolute offsets and lengths
[slot 0 offset][slot 0 length]
[slot 1 offset][slot 1 length]

Slots                   - Essentially a list of arrays of data baked into the program
[slot 0 byte 0][slot 0 byte 1] ...
[slot 1 byte 0][slot 1 byte 1] ...

Program                 - The actual executable code
[opcode][opcode][opcode] ...

*/


typedef struct {

} DBCShapingConfig;

typedef struct {

} DBCShapingFontInfo;

#define DBC_SHAPING_CMD_NONE 0
#define DBC_SHAPING_CMD_LINE_START 1
#define DBC_SHAPING_CMD_LINE_END 2
#define DBC_SHAPING_CMD_GLYPH 3

typedef struct {
    uint32_t type;

    union {
        struct { codepoint cp; } glyph;
    } as;
} DBCShapingCommand;

typedef struct {
    DBCAllocator* allocator;
} DBCShapingContext;

/** Execute a particular shaping program on some text
* @param text The text to shape
* @param fontInfo The information about the font
* @param config Options about how to shape, such as whether to use optional ligatures
* @param program Pointer to program code
* @param progSize Number of instructions/blocks in the program
* @param context DBC-specific config, such as allocator
*
* @return A DBCShapingCommand* array, or an error on failure
*/
DBCOptPointer dbc_shapeTextProgram(
    strview32 text,
    const DBCShapingFontInfo* fontInfo,
    const DBCShapingConfig* config,
    const uint32_t* program,
    size_t progSize,
    DBCShapingContext* nullable context
);

DBCOptPointer dbc_shapeTextAuto(
    strview32 text,
    const DBCShapingFontInfo* fontInfo,
    const DBCShapingConfig* config,
    DBCShapingContext* nullable context
);

#endif //DBC_SHAPING_H
