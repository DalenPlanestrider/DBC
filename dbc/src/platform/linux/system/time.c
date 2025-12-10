#include "dbc/system/time.h"
#include "dbc/core/core.h"

#include <errno.h>
#include <time.h>


Timestamp dbc_timestamp() {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * DBC_NS_PER_SECOND + ts.tv_nsec;
}

void dbc_sleep(Duration duration) {
    struct timespec ts;
    ts.tv_nsec = (time_t)(duration % DBC_NS_PER_SECOND);
    ts.tv_sec = (time_t)(duration / DBC_NS_PER_SECOND);

    struct timespec remain;

    while(nanosleep(&ts, &remain) < 0) {
        if (errno == EINTR) {
            ts = remain;
        }
    }
}
