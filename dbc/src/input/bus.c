#include "dbc/input/bus.h"
#include "dbc/core/log.h"
#include "dbc/math/math.h"

#define BASE_SIZE 1024
#define BASE_EVENTS 10

DBCIOBus* dbc_iobusInit(DBCAllocator* nullable alloc) {
    if (!alloc) { alloc = dbc_globalAllocator(); }

    if (dbc_allocatorHasTrait(alloc, DBC_ALLOCATOR_NO_REALLOC)) {
        DBC_ERROR("IOBus requires an allocator that supports realloc");
        return NULL;
    }

    DBCIOBus* bus = dbc_alloc(alloc, sizeof(DBCIOBus));
    if (!bus) { return NULL; }

    *bus = (DBCIOBus){ .allocator =  alloc, .curSourceIndex = -1 };
    return bus;
}

void dbc_iobusDeinit(DBCIOBus* bus) {
    PARAM_CHECK(bus, return; );

    for(size_t i = 0; i < bus->sourceCount; i++) {
        if (bus->sources[i].opt_deinit) {
            bus->sources[i].opt_deinit(&bus->sources[i]);
        }
    }

    dbc_free(bus->allocator, bus->sources);
    dbc_free(bus->allocator, bus->events);
    dbc_free(bus->allocator, bus->ringBuffer);

    DBCAllocator* a = bus->allocator;
    memset(bus, 0, sizeof(*bus));
    dbc_free(a, bus);
}

bool dbc_iobusEmpty(const DBCIOBus* bus) {
    PARAM_CHECK(bus, return true; );
    return bus->eventHead == bus->eventTail;
}

size_t dbc_iobusQueued(const DBCIOBus* bus) {
    PARAM_CHECK(bus, return 0; );

    return bus->eventTail <= bus->eventHead ?
        bus->eventHead - bus->eventTail :
        (bus->eventCap - bus->eventTail) + bus->eventHead;
}

void dbc_iobusPoll(DBCIOBus* bus) {
    PARAM_CHECK(bus, return; );

    for(size_t i = 0; i < bus->sourceCount; i++) {
        bus->curSourceIndex = (ssize_t)i;
        bus->sources[i].poll(&bus->sources[i], bus);
    }

    bus->curSourceIndex = -1;
}

static ErrorCode dbc_iobusResize(DBCIOBus* bus, size_t needed) {
    size_t tgtMem = bus->memCap == 0 ? MAX(needed, BASE_SIZE) : MAX(bus->memCap * 2, needed);

    void* newm = dbc_alloc(bus->allocator, tgtMem);
    if (!newm) { return ERR_ALLOC_FAIL; }

    size_t usedEvents = dbc_iobusQueued(bus);
    size_t tgtEvents = bus->eventCap == 0 ? BASE_EVENTS : bus->eventCap * 2;

    DBCEventExtent* newEvents = dbc_alloc(bus->allocator, tgtEvents * sizeof(DBCEventExtent));
    if (!newEvents) {
        dbc_free(bus->allocator, newm);
        return ERR_ALLOC_FAIL;
    }

    size_t memPos = 0;
    size_t writePos = 0;
    size_t pos = bus->eventTail;
    while(pos != bus->eventHead) {
        DBCEventExtent* oldExt = &bus->events[pos];
        DBCEventExtent* newExt = &newEvents[writePos++];

        size_t eventSize = oldExt->stop - oldExt->start;
        memcpy((uint8_t*)newm + memPos, (uint8_t*)bus->ringBuffer + oldExt->start, eventSize);
        *newExt = (DBCEventExtent){ .start = memPos, .stop = memPos + eventSize };

        memPos += eventSize;

        pos = (pos + 1) % bus->eventCap;
    }

    dbc_free(bus->allocator, bus->events);
    dbc_free(bus->allocator, bus->ringBuffer);

    bus->eventTail = 0;
    bus->eventHead = usedEvents;
    bus->memTail = 0;
    bus->memHead = memPos;

    bus->ringBuffer = newm;
    bus->events = newEvents;
    bus->memCap = tgtMem;
    bus->eventCap = tgtEvents;

    return ERR_SUCCESS;
}


ErrorCode dbc_iobusInsert(DBCIOBus* bus, const void* event, size_t size) {
    PARAM_CHECK(bus && event, return ERR_ILLEGAL_PARAMS; );
    ErrorCode code;

    if (bus->curSourceIndex >= 0) {
        const DBCEventHeader* header = event;
        if ((bus->sources[bus->curSourceIndex].filter & header->family) == 0) { return ERR_SUCCESS; }
    }

    size_t memoryAvail =
        bus->memTail < bus->memHead ?
            bus->memCap - bus->memHead : // ____[tail]****[head]++++ cap   where _ empty, * used, + the part to use
            bus->memTail - bus->memHead; // ****[head]++++[tail]**** cap   same as above

    size_t usedEvents = dbc_iobusQueued(bus);

    if (memoryAvail < size || usedEvents >= bus->eventCap - 1) { // -1 to prevent head realigning with tail
        try(dbc_iobusResize(bus, size)) {
            return code;
        }
    }

    DBCEventExtent* ext = &bus->events[bus->eventHead];
    bus->eventHead = (bus->eventHead + 1) % bus->eventCap;

    memcpy((uint8_t*)bus->ringBuffer + bus->memHead, event, size);

    ext->start = bus->memHead;
    bus->memHead = (bus->memHead + size) % bus->memCap;
    ext->stop = ext->start + size;

    return ERR_SUCCESS;
}


DBCEventHeader* dbc_iobusPeek(DBCIOBus* bus) {
    PARAM_CHECK(bus, return NULL; );
    if (bus->eventTail == bus->eventHead) { return NULL; }

    DBCEventExtent* ext = &bus->events[bus->eventTail];
    return (DBCEventHeader*)((uint8_t*)bus->ringBuffer + ext->start);
}

void dbc_iobusConsume(DBCIOBus* bus) {
    PARAM_CHECK(bus, return; );

    if (bus->eventHead == bus->eventTail) { return; }
    bus->eventTail = (bus->eventTail + 1) % bus->eventCap;
}


static void dbc_iobusPollForward(DBCIOBusSource* src, DBCIOBus* dest) {
    DBCIOBus* bus = src->user;
    dbc_iobusPoll(bus);

    const uint8_t* data = bus->ringBuffer;

    while (!dbc_iobusEmpty(bus)) {
        DBCEventExtent* ext = &bus->events[bus->eventHead];

        dbc_iobusInsert(dest, (DBCEventHeader*)data + ext->start, ext->stop - ext->start);
        bus->eventHead = (bus->eventHead + 1) % bus->eventCap;
    }
}

ErrorCode dbc_iobusSetForwarding(DBCIOBus* src, DBCIOBus* dest) {
    PARAM_CHECK(src && dest, return ERR_ILLEGAL_PARAMS; );
    DBCIOBusSource bussource = {
        .user = src,
        .poll = dbc_iobusPollForward
    };

    return dbc_iobusAddSource(dest, &bussource);
}

ErrorCode dbc_iobusAddSource(DBCIOBus* bus, DBCIOBusSource* source) {
    PARAM_CHECK(bus && source, return ERR_ILLEGAL_PARAMS; );

    if (!source->poll) {
        DBC_ERROR("Source must have a poll function");
        return ERR_INVALID_STATE;
    }

    if (bus->sourceCount >= bus->sourceCap) {
        dbc_vecExpand(bus->allocator, bus->sources, bus->sourceCap) else {
            return ERR_ALLOC_FAIL;
        }
    }

    bus->sources[bus->sourceCount++] = *source;
    return ERR_SUCCESS;
}
