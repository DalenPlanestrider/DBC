#ifndef DBC_ENTRYPOINT_H
#define DBC_ENTRYPOINT_H

#include "dbc/core/core.h"

#if DBC_DEBUG
#include "dbc/core/log.h"
#endif


ErrorCode dbc_main(int argc, const char* const* argv);

#if DBC_OS_WINDOWS
#include <Windows.h>

/*
int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    ErrorCode code;

    if ((code = dbc_init(argc, argv))) { return 1; }
    if ((code = dbc_main(argc, (const char* const*)argv))) {
        #if DBC_DEBUG
        if (code) { DBC_INFO("Exited with code: {code} ({codeno})", code, code); }
        #endif
    }

    dbc_deinit();
    return code != ERR_SUCCESS;
}
*/

int main(int argc, char** argv) {
    ErrorCode code;
    if ((code = dbc_init(argc, argv))) { return 1; }
    if ((code = dbc_main(argc, (const char* const*)argv))) {
        #if DBC_DEBUG
        if (code) { DBC_INFO("Exited with code: {code} ({codeno})", code, code); }
        #endif
    }

    dbc_deinit();
    return code != ERR_SUCCESS;
}
#else
int main(int argc, char** argv) {
    ErrorCode code;
    if ((code = dbc_init(argc, argv))) { return 1; }
    if ((code = dbc_main(argc, (const char* const*)argv))) {
        #if DBC_DEBUG
        if (code) { DBC_INFO("Exited with code: {code} ({codeno})", code, code); }
        #endif
    }

    dbc_deinit();
    return code != ERR_SUCCESS;
}
#endif

#endif //DBC_ENTRYPOINT_H
