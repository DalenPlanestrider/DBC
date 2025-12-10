#ifndef DBC_INPUT_BUS_H
#define DBC_INPUT_BUS_H

#include "dbc/input/event.h"
#include "dbc/core/allocator.h"

struct DBCIOBus;
typedef struct DBCIOBus DBCIOBus;

struct DBCIOBusSource;
typedef struct DBCIOBusSource DBCIOBusSource;

struct DBCIOBusSource {
    void* user;
    void (*poll)(DBCIOBusSource* self, DBCIOBus* bus);
    void (*opt_deinit)(DBCIOBusSource* self);
    uint32_t filter; // It is the resp
};

typedef struct DBCEventExtent {
    size_t start, stop;
} DBCEventExtent;

struct DBCIOBus {
    DBCAllocator* allocator;
    void* ringBuffer;
    size_t memCap, memHead, memTail;

    DBCEventExtent* events;
    size_t eventCap, eventHead, eventTail;

    DBCIOBusSource* sources;
    size_t sourceCount, sourceCap;
    ssize_t curSourceIndex;
};

DBCIOBus* dbc_iobusInit(DBCAllocator* nullable alloc);
void dbc_iobusDeinit(DBCIOBus* bus);

bool dbc_iobusEmpty(const DBCIOBus* bus);
size_t dbc_iobusQueued(const DBCIOBus* bus);

void dbc_iobusPoll(DBCIOBus* bus);
ErrorCode dbc_iobusInsert(DBCIOBus* bus, const void* event, size_t size);
DBCEventHeader* dbc_iobusPeek(DBCIOBus* bus);
void dbc_iobusConsume(DBCIOBus* bus);
ErrorCode dbc_iobusSetForwarding(DBCIOBus* src, DBCIOBus* dest);
ErrorCode dbc_iobusAddSource(DBCIOBus* bus, DBCIOBusSource* source);

#endif //DBC_INPUT_BUS_H
