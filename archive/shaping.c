#include "dbc/experimental/shaping.h"
#include "dbc/core/log.h"


typedef struct {
    const uint32_t* program;
    uint32_t programLength;
    uint32_t instructionPtr;

    uint64_t stack[512];
    uint32_t stackPtr;

    strview32 inputText;

    DBCShapingCommand output[512];
    uint32_t outputPtr;

    uint32_t exitCode;
} ShapingVM;

#define PTR_FLAG (1ul << 33)
#define SIGNED_FLAG (1ul << 34)

static ErrorCode dbc_vmInstruction(ShapingVM* vm, uint32_t* value) {
    if (vm->instructionPtr >= vm->programLength) { return ERR_UNEXPECTED_DATA_END; }
    *value = vm->program[vm->instructionPtr++];
    return ERR_SUCCESS;
}

static ErrorCode dbc_vmStackPop(ShapingVM* vm, uint32_t* value) {
    if (vm->stackPtr == 0) { return ERR_UNEXPECTED_DATA_END; }
    *value = vm->stack[vm->stackPtr - 1];
    vm->stackPtr--;
    return ERR_SUCCESS;
}

static ErrorCode dbc_vmStackPush(ShapingVM* vm, uint32_t value) {
    if (vm->stackPtr >= sizeof(vm->stack) / sizeof(vm->stack[0])) { return ERR_STACK_OVERFLOW; }
    vm->stack[vm->stackPtr++] = value;
    return ERR_SUCCESS;
}

static ErrorCode dbc_vmStackPeek(ShapingVM* vm, uint32_t dist, uint32_t* value) {
    if (dist > vm->stackPtr) { return ERR_UNEXPECTED_DATA_END; }
    *value = vm->stack[vm->stackPtr - dist];
    return ERR_SUCCESS;
}

static ErrorCode dbc_vmCommandCreate(ShapingVM* vm, DBCShapingCommand** cmdOut) {
    if (vm->outputPtr >= sizeof(vm->output) / sizeof(vm->output[0])) { return ERR_INSUFFICIENT_SPACE; }
    *cmdOut = &vm->output[vm->outputPtr++];
    return ERR_SUCCESS;
}

#define instruction(output) if ((code = dbc_vmInstruction(vm, (uint32_t*)&(output)))) { goto end; }
#define pop(output) if ((code = dbc_vmStackPop(vm, (uint32_t*)&(output)))) { goto end; }
#define push(value) if ((code = dbc_vmStackPush(vm, value))) { goto end; }
#define peek(distance, value) if ((code = dbc_vmStackPeek(vm, distance, (uint32_t*)&(value)))) { goto end; }
#define command(cmd) if ((code = dbc_vmCommandCreate(vm, &(cmd)))) { goto end; }

static ErrorCode dbc_vmRun(ShapingVM* vm) {
    ErrorCode code = ERR_SUCCESS;

    while(vm->instructionPtr < vm->programLength) {
        uint32_t opcode;
        instruction(opcode);

        switch(opcode) {
            case DBC_SHINST_NOP:
                continue;
            case DBC_SHINST_EXIT: {
                uint32_t exitCode;
                instruction(exitCode);
                vm->exitCode = exitCode;
                goto end;
            }
            case DBC_SHINST_PUSHNUM_IM: {
                uint32_t value;
                instruction(value);
                push(value);
                break;
            }
            case DBC_SHINST_PUSHPTR_IM: {
                uint64_t ptr;
                instruction(ptr)
                push(ptr & PTR_FLAG)
                break;
            }
            case DBC_SHINST_POP: {
                uint32_t garbage;
                pop(garbage)
                break;
            }
            case DBC_SHINST_RET: {
                uint64_t addr;
                pop(addr);
                if (!(addr & PTR_FLAG)) { code = ERR_COMMAND_INVALID; goto end; }
                vm->instructionPtr = (uint32_t)(addr & 0xFFFFFFFF);
                break;
            }
            case DBC_SHINST_JMP_IM: {
                uint32_t ptr;
                instruction(ptr);
                vm->instructionPtr = ptr;
                break;
            }
            case DBC_SHINST_EQUAL: {
                uint32_t a, b;
                pop(a);
                pop(b);
                push(a == b);
                break;
            }
            case DBC_SHINST_NOT: {
                uint32_t a;
                pop(a);
                push(!a);
                break;
            }
            case DBC_SHINST_COPY_CODEPOINT_IM: {
                uint32_t offset;
                instruction(offset);
                push(offset < vm->inputText.len ? 0 : vm->inputText.data[offset]);
                break;
            }
            case DBC_SHINST_SHLEFT_IM: {
                uint32_t amount, value;
                instruction(amount);
                pop(value);
                value <<= amount;
                push(value);
                break;
            }
            case DBC_SHINST_SHRIGHT_IM: {
                uint32_t amount, value;
                instruction(amount);
                pop(value);
                value >>= amount;
                push(value);
                break;
            }
            case DBC_SHINST_BAND: {
                uint32_t a, b;
                pop(a);
                pop(b);
                push(a & b);
                break;
            }
            case DBC_SHINST_BOR: {
                uint32_t a, b;
                pop(a);
                pop(b);
                push(a | b);
                break;
            }
            case DBC_SHINST_BNOT: {
                uint32_t a;
                pop(a);
                push(~a);
                break;
            }
            case DBC_SHINST_DUP: {
                uint32_t a;
                pop(a);
                push(a);
                push(a);
                break;
            }
            case DBC_SHINST_BACK_IM: {
                uint32_t distance, value;
                instruction(distance);
                peek(distance, value);
                push(value);
                break;
            }
            case DBC_SHINST_COPY_CODEPOINT: {
                uint32_t offset;
                pop(offset);
                uint32_t cp = offset >= vm->inputText.len ? 0 : vm->inputText.data[offset];
                push(cp);
                break;
            }
            case DBC_SHINST_SHLEFT: {
                uint32_t amount, value;
                pop(amount);
                pop(value);
                value <<= amount;
                push(value);
                break;
            }
            case DBC_SHINST_SHRIGHT: {
                uint32_t amount, value;
                pop(amount);
                pop(value);
                value >>= amount;
                push(value);
                break;
            }
            case DBC_SHINST_INC: {
                uint32_t a;
                pop(a);
                push(++a);
                break;
            }
            case DBC_SHINST_DEC: {
                uint32_t a;
                pop(a);
                push(--a);
                break;
            }
            case DBC_SHINST_ADD: {
                uint32_t a, b;
                pop(a);
                pop(b);
                push(a + b);
                break;
            }
            case DBC_SHINST_SUB: {
                uint32_t a, b;
                pop(a);
                pop(b);
                push(a - b);
                break;
            }
            case DBC_SHINST_MUL: {
                uint32_t a, b;
                pop(a);
                pop(b);
                push(a * b);
                break;
            }
            case DBC_SHINST_DIV: {
                uint32_t a, b;
                pop(a);
                pop(b);
                push(a / b);
                break;
            }
            case DBC_SHINST_MOD: {
                uint32_t a, b;
                pop(a);
                pop(b);
                push(a % b);
                break;
            }
            case DBC_SHINST_START_LINE: {
                DBCShapingCommand* command;
                command(command);
                command->type = DBC_SHAPING_CMD_LINE_START;
                break;
            }
            case DBC_SHINST_END_LINE: {
                DBCShapingCommand* command;
                command(command);
                command->type = DBC_SHAPING_CMD_LINE_END;
                break;
            }
            case DBC_SHINST_GLYPH_QUERY: {
                code = ERR_NOT_IMPLEMENTED;
                DBC_ERROR("Glyph querying not implemented");
                goto end;
            }
            case DBC_SHINST_CREATE_GLYPH_IM: {
                uint32_t cp;
                instruction(cp);
                DBCShapingCommand* cmd;
                command(cmd);

                cmd->type = DBC_SHAPING_CMD_GLYPH;
                cmd->as.glyph.cp = cp;
                break;
            }
            case DBC_SHINST_CREATE_GLYPH: {
                uint32_t cp;
                pop(cp);
                DBCShapingCommand* cmd;
                command(cmd);

                cmd->type = DBC_SHAPING_CMD_GLYPH;
                cmd->as.glyph.cp = cp;
                break;
            }





            case DBC_SHINST_COPY_LENGTH: {
                uint32_t len = (uint32_t)vm->inputText.len;
                push(len);
                break;
            }
            case DBC_SHINST_JMP_CONDITIONAL_IM: {
                uint32_t flag, addr;
                pop(flag);
                instruction(addr);

                if (flag) {
                    vm->instructionPtr = addr;
                }
                break;
            }

            default:
                DBC_ERROR("Shaping VM got illegal instruction: {uint32_t}", opcode);
                code = ERR_ILLEGAL_INSTRUCTION;
                goto end;
        }
    }

    if (vm->instructionPtr > vm->programLength) {
        DBC_ERROR("The VM jumped out of the program. Program error?");
        return ERR_INVALID_STATE;
    }

end:
    return code;
}


static ErrorCode dbc_shapeTextExecute(
    strview32 text,
    const DBCShapingFontInfo* fontInfo,
    const DBCShapingConfig* config,
    const uint32_t* program,
    size_t progSize,
    DBCShapingContext* nullable ctx
) {

    if (text.len >= UINT32_MAX) {
        return ERR_ILLEGAL_PARAMS;
    }

    uint32_t minVersion = program[0];
    uint32_t numSlots = program[1];
    uint32_t numHints = program[2];
    uint32_t programOffset = program[3];

    ShapingVM vm = {
        .program = program + programOffset,
        .programLength = progSize,
        .inputText = text
    };

    ErrorCode code = dbc_vmRun(&vm);

    DBC_TRACE("Output glyph codes:");

    for(size_t i = 0; i < vm.outputPtr; i++) {
        char* type;
        char chara;
        DBCShapingCommand* cmd = &vm.output[i];

        switch(cmd->type) {
            case DBC_SHAPING_CMD_NONE: type = "None"; break;
            case DBC_SHAPING_CMD_GLYPH: type = "Glyph"; break;
            case DBC_SHAPING_CMD_LINE_START: type = "Line Start"; break;
            case DBC_SHAPING_CMD_LINE_END: type = "Line End"; break;
            default: type = "Unrecognized"; break;
        }

        DBC_TRACE("{char*}: {char}", type, (char)cmd->as.glyph.cp);
    }
}

DBCOptPointer dbc_shapeTextProgram(
    strview32 text,
    const DBCShapingFontInfo* fontInfo,
    const DBCShapingConfig* config,
    const uint32_t* program,
    size_t progSize,
    DBCShapingContext* nullable ctx
) {

    ErrorCode code = dbc_shapeTextExecute(text, fontInfo, config, program, progSize, ctx);

    if (!code) {
        return (DBCOptPointer){ .code = code };
    }

    return (DBCOptPointer){
        .valid = true,
    };
}
