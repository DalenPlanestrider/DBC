#ifndef DBC_INPUT_WINDOW_H
#define DBC_INPUT_WINDOW_H

#include "dbc/input/event.h"

struct DBCWindow;
typedef struct DBCWindow DBCWindow;

#define DBC_EVENT_WINDOW_CLOSE 1
#define DBC_EVENT_WINDOW_RESIZE 2
#define DBC_EVENT_WINDOW_FOCUS_GAIN 3
#define DBC_EVENT_WINDOW_FOCUS_LOSE 3
#define DBC_EVENT_WINDOW_CURSOR_ENTER 4
#define DBC_EVENT_WINDOW_CURSOR_LEAVE 5

typedef struct DBCEventWinClose {
    DBCEventHeader header;
    DBCWindow* window;
} DBCEventWinClose;

typedef struct DBCEventWinResize {
    DBCEventHeader header;
    DBCWindow* window;
    uint32_t width, height;
} DBCEventWinResize;

typedef struct DBCEventWinFocusGain {
    DBCEventHeader header;
    DBCWindow* window;
} DBCEventFocusGain;

typedef struct DBCEventWinFocusLose {
    DBCEventHeader header;
    DBCWindow* window;
} DBCEventFocusLose;

typedef struct DBCEventWinCursorEnter {
    DBCEventHeader header;
    DBCWindow* window;
    uint32_t x, y;
} DBCEventWinCursorEnter;

typedef struct DBCEventWinCursorLeave {
    DBCEventHeader header;
    DBCWindow* window;
} DBCEventWinCursorLeave;

#endif //DBC_INPUT_WINDOW_H
