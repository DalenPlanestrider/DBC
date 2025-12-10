#include "dbc/log.h"
#include "dbc/os.h"
#include "dbc/string.h"

#include <stdio.h>
#include <string.h>

#ifndef DBC_OS_LINUX
#if DBC_CSTD >= DBC_CSTD_23
    #warning "Not compiling test, only works on linux"
#endif

int main() {
    printf("Test doesn't work on non-linux systems\n");
    return 255;
}

#else


int pipefd[2];


int initPipe() {
    if (pipe(pipefd) == -1) {
        perror("Pipe failed");
        return 1;
    }

    if (dup2(pipefd[1], STDOUT_FILENO) == -1) {
        perror("Dup2 failed");
        return 2;
    }

    if (close(pipefd[1])) { 
        printf("Failed to close half of pipe\n");
        return 3;
    }

    int flags = fcntl(pipefd[0], F_GETFL);
    if (flags == -1) {
        printf("Failed to get pipefd flags\n");
        return 4;
    }

    flags |= O_NONBLOCK;
    if (fcntl(pipefd[0], F_SETFL, flags) == -1) {
        printf("Failed to set pipefd flags\n");
        return 5;
    }

    return 0;
}

bool assert_empty() {
    char buffer[1024];
    ssize_t nread = read(pipefd[0], buffer, sizeof(buffer));
    bool pass = nread = -1 && (errno = EAGAIN || errno == EWOULDBLOCK);
    if (!pass) {
        printf("Failed empty assertion\n");
    }

    return pass;
}

bool assert_equals(const char* expected) {
    char buffer[1024];
    ssize_t expectedLen = dbc_strlenCstr(expected);

    ssize_t nread = read(pipefd[0], buffer, expectedLen);
    if (nread != expectedLen) { return false; }

    buffer[nread] = '\0';

    bool pass = dbc_strequalCToC(buffer, expected);
    if (!pass) {
        printf("Failed expectation: %s\n", expected);
    }

    return pass;
}


int testBasicPrints() {
    dbc_print("Basic printing");
    if (!assert_equals("Basic printing\n")) { return 7; }

    DBC_VERBOSE("Test1");
    if (!assert_equals("[DBC][VERBOSE] Test1\n")) { return 8; }

    DBC_TRACE("Test2");
    if (!assert_equals("[DBC][TRACE] Test2\n")) { return 9; }

    DBC_INFO("Test3");
    if (!assert_equals("[DBC][INFO] Test3\n")) { return 10; }

    DBC_WARN("Test4");
    if (!assert_equals("[DBC][WARN] Test4\n")) { return 11; }

    DBC_ERROR("Test5");
    if (!assert_equals("[DBC][ERROR] Test5\n")) { return 12; }

    return 0;
}

int testLevel() {
    uint8_t curLevel = dbc_logGetLevel(DBC_CORE_LOG);
    dbc_logSetLevel(DBC_CORE_LOG, DBC_LOGLEVEL_WARN);

    DBC_INFO("Should be invisible");

    if (!assert_empty()) { return 13; }

    dbc_logSetLevel(DBC_CORE_LOG, curLevel);

    return 0;
}

int testFormat() {
    char buffer[1024];

    dbc_format(buffer, 10, "Overflow test");
    buffer[10] = '\0';

    if (!dbc_strequalCToC(buffer, "Overflow t")) { return 14; }

    memset(buffer, 0, sizeof(buffer));
    dbc_format(buffer, sizeof(buffer) - 1 , "Missing: {missing}");
    if (!dbc_strequalCToC(buffer, "Missing: /?\\")) { return 15; }

    uintptr_t ptrVal = 0x000064873E185B40;
    void* ptr = (void*)ptrVal;

    memset(buffer, 0, sizeof(buffer));
    dbc_format(buffer, sizeof(buffer) - 1 , "{void*}", ptr);
    if (!dbc_strequalCToC(buffer, "0x000064873E185B40")) { return 16; }

    const char* cstring = "cstring";

    memset(buffer, 0, sizeof(buffer));
    dbc_format(buffer, sizeof(buffer) - 1 , "{char*}", cstring);
    if (!dbc_strequalCToC(buffer, "cstring")) { return 17; }

    memset(buffer, 0, sizeof(buffer));
    dbc_format(buffer, sizeof(buffer) - 1 , "{int8_t}", 26);
    if (!dbc_strequalCToC(buffer, "26")) { return 18; }

    memset(buffer, 0, sizeof(buffer));
    dbc_format(buffer, sizeof(buffer) - 1 , "{int8_t}", -26);
    if (!dbc_strequalCToC(buffer, "-26")) { return 19; }

    memset(buffer, 0, sizeof(buffer));
    dbc_format(buffer, sizeof(buffer) - 1 , "{uint8_t}", 255);
    if (!dbc_strequalCToC(buffer, "255")) { return 20; }

    memset(buffer, 0, sizeof(buffer));
    dbc_format(buffer, sizeof(buffer) - 1 , "{int16_t}", 25123);
    if (!dbc_strequalCToC(buffer, "25123")) { return 21; }

    memset(buffer, 0, sizeof(buffer));
    dbc_format(buffer, sizeof(buffer) - 1 , "{int16_t}", -25123);
    if (!dbc_strequalCToC(buffer, "-25123")) { return 22; }

    memset(buffer, 0, sizeof(buffer));
    dbc_format(buffer, sizeof(buffer) - 1 , "{uint16_t}", 65000);
    if (!dbc_strequalCToC(buffer, "65000")) { return 23; }

    memset(buffer, 0, sizeof(buffer));
    dbc_format(buffer, sizeof(buffer) - 1 , "{int32_t}", 1234567);
    if (!dbc_strequalCToC(buffer, "1234567")) { return 24; }

    memset(buffer, 0, sizeof(buffer));
    dbc_format(buffer, sizeof(buffer) - 1 , "{int32_t}", -1234567);
    if (!dbc_strequalCToC(buffer, "-1234567")) { return 25; }

    memset(buffer, 0, sizeof(buffer));
    dbc_format(buffer, sizeof(buffer) - 1 , "{uint32_t}", 4294967294);
    if (!dbc_strequalCToC(buffer, "4294967294")) { return 26; }
    
    memset(buffer, 0, sizeof(buffer));
    dbc_format(buffer, sizeof(buffer) - 1 , "{int64_t}", 9223372036854775806);
    if (!dbc_strequalCToC(buffer, "9223372036854775806")) { return 27; }

    memset(buffer, 0, sizeof(buffer));
    dbc_format(buffer, sizeof(buffer) - 1 , "{int64_t}", -9223372036854775807);
    if (!dbc_strequalCToC(buffer, "-9223372036854775807")) { return 28; }

    memset(buffer, 0, sizeof(buffer));
    dbc_format(buffer, sizeof(buffer) - 1 , "{uint64_t}", 18446744073709551614ul);
    if (!dbc_strequalCToC(buffer, "18446744073709551614")) { return 29; }
 
    memset(buffer, 0, sizeof(buffer));
    dbc_format(buffer, sizeof(buffer) - 1 , "{char}", 'Z');
    if (!dbc_strequalCToC(buffer, "Z")) { return 30; }
 
    memset(buffer, 0, sizeof(buffer));
    dbc_format(buffer, sizeof(buffer) - 1 , "{char}", '\n');
    if (!dbc_strequalCToC(buffer, "\\n")) { return 31; }
 
    memset(buffer, 0, sizeof(buffer));
    dbc_format(buffer, sizeof(buffer) - 1 , "{char:nofmt}", '\n');
    if (!dbc_strequalCToC(buffer, "\n")) { return 32; }
    
    const char* text1 = "strview";
    strview view = dbc_strviewFrom(text1);
    strview* viewptr = &view;

    memset(buffer, 0, sizeof(buffer));
    dbc_format(buffer, sizeof(buffer) - 1 , "{strview}", view);
    if (!dbc_strequalCToC(buffer, "strview")) { return 33; }
    
    memset(buffer, 0, sizeof(buffer));
    dbc_format(buffer, sizeof(buffer) - 1 , "{strview*}", viewptr);
    if (!dbc_strequalCToC(buffer, "strview")) { return 33; }
    

    return 0;
}

int main() {
    int code;

    if ((code = initPipe())) { return code; }

    if (!assert_empty()) { return 6; }

    if ((code = testBasicPrints())) { return code; }
    if ((code = testLevel())) { return code; }
    if ((code = testFormat())) { return code; }

    close(pipefd[0]);
    return 0;
}
#endif