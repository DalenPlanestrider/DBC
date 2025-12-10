#ifndef DBC_TIME_H
#define DBC_TIME_H

#include "dbc/core/core.h"

CPPGUARD

#define DBC_NS_PER_MICRO 1000ULL
#define DBC_NS_PER_MS 1000000ULL
#define DBC_NS_PER_SECOND 1000000000ULL
#define DBC_NS_PER_MINUTE (DBC_NS_PER_SECOND * 60ULL)
#define DBC_NS_PER_HOUR (DBC_NS_PER_MINUTE * 60ULL)

#define DBC_MICRO_PER_SECOND 1000000ULL

#define DBC_MS_PER_SECOND 1000ULL

#define DBC_DURATION_MS(ms) (ms * DBC_NS_PER_MS)
#define DBC_DURATION_SECONDS(sec) (sec * DBC_NS_PER_SECOND)
#define DBC_DURATION_MINUTES(min) (min * DBC_NS_PER_MINUTE)

typedef uint64_t Timestamp;
typedef uint64_t Duration;

Timestamp dbc_timestamp();
void dbc_sleep(Duration duration);

static inline double dbc_durationNanosToSeconds(Duration nanos) {
    uint64_t whole_seconds = nanos / DBC_NS_PER_SECOND;
    uint64_t remainder_nanos = nanos % DBC_NS_PER_SECOND;

    return (double)whole_seconds + ((double)remainder_nanos / 1000000000.0);
}


CPPEND

#endif
