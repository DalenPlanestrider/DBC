#include "dbc/system/time.h"
#include "dbc/platform/windows/system/os.h"

Timestamp dbc_timestamp() {
    LARGE_INTEGER frequency;
    LARGE_INTEGER counter;

    QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&counter);

    // Convert to nanoseconds
    return (Timestamp)(counter.QuadPart * DBC_NS_PER_SECOND / frequency.QuadPart);
}

void dbc_sleep(Duration duration) {
    // Convert nanoseconds to milliseconds, rounding up
    DWORD milliseconds = (DWORD)((duration + 999999) / 1000000);

    if (milliseconds == 0 && duration > 0) {
        milliseconds = 1; // Ensure non-zero durations sleep at least 1ms
    }

    // For higher precision sleep
    HANDLE timer = CreateWaitableTimer(NULL, TRUE, NULL);
    if (timer) {
        LARGE_INTEGER li;
        // Windows uses 100-nanosecond intervals, negative for relative time
        li.QuadPart = -(LONGLONG)(duration / 100);

        if (SetWaitableTimer(timer, &li, 0, NULL, NULL, FALSE)) {
            WaitForSingleObject(timer, INFINITE);
        } else {
            // Fallback to Sleep if SetWaitableTimer fails
            Sleep(milliseconds);
        }

        CloseHandle(timer);
    } else {
        // Fallback to Sleep if CreateWaitableTimer fails
        Sleep(milliseconds);
    }
}
