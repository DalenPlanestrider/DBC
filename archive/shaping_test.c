#include "dbc/experimental/shaping.h"
#include "dbc/util/entrypoint.h"



ErrorCode dbc_main(int argc, const char* const* argv) {
    const char* text = "This is a piece of latin text that will be processed via a no op program!";
    str32* string = dbc_strConvert32Cstr(NULL, text);
    strview32 view = dbc_strview32FromStr32(string);

    uint32_t program[] = {
        1,    // program version
        0, 0, // no slots, no hints
        4,    // program begin
        DBC_SHINST_PUSHNUM_IM, 0,           // push a loop counter
        DBC_SHINST_DUP,                     // duplicate the counter
        DBC_SHINST_COPY_CODEPOINT,          // copy a glyph (consumes top, replaces it)
        DBC_SHINST_CREATE_GLYPH,            // push the glyph to output (consumes top)
        DBC_SHINST_INC,                     // increment the counter
        DBC_SHINST_DUP,                     // dup the counter
        DBC_SHINST_COPY_LENGTH,             // copy the string's length
        DBC_SHINST_EQUAL,                   // if they're equal (consumes top two)
        DBC_SHINST_NOT,                     // if they're NOT equal (replaces top)
        DBC_SHINST_JMP_CONDITIONAL_IM, 2,   // jump back to first dup (consumes top)
        DBC_SHINST_EXIT, 0                  // exit program
    };

    DBCOptPointer opointer = dbc_shapeTextProgram(view, NULL, NULL, program, sizeof(program) / sizeof(program[0]), NULL);
    if (!opointer.valid) { return opointer.code; }

    DBCShapingCommand* commands = opointer.pointer;
}