#ifndef DBC_MOUSE_H
#define DBC_MOUSE_H

#include "dbc/input/event.h"

#define DBC_EVENT_MOUSE_MOVE 6
#define DBC_EVENT_MOUSE_BUTTON_PRESS 7
#define DBC_EVENT_MOUSE_BUTTON_RELEASE 8
#define DBC_EVENT_MOUSE_SCROLL 9

typedef enum DBCMouseAxis {
    DBC_MOUSE_AXIS_NONE = 0,
    DBC_MOUSE_AXIS_SCROLL_VERTICAL,
    DBC_MOUSE_AXIS_SCROLL_HORIZONTAL,
} DBCMouseAxis;

typedef enum DBCMouseButton {
    DBC_MOUSE_BUTTON_NONE = 0,
    DBC_MOUSE_BUTTON_LEFT,
    DBC_MOUSE_BUTTON_RIGHT,
    DBC_MOUSE_BUTTON_CENTER,
    DBC_MOUSE_BUTTON_SIDE1,
    DBC_MOUSE_BUTTON_SIDE2,

    DBC_MOUSE_BUTTON_FORWARD = DBC_MOUSE_BUTTON_SIDE1,
    DBC_MOUSE_BUTTON_BACKWARD = DBC_MOUSE_BUTTON_SIDE2,

    DBC_MOUSE_BUTTON_EXTRA_1,
    DBC_MOUSE_BUTTON_EXTRA_2,
    DBC_MOUSE_BUTTON_EXTRA_3,
    DBC_MOUSE_BUTTON_EXTRA_4,
    DBC_MOUSE_BUTTON_EXTRA_5,
    DBC_MOUSE_BUTTON_EXTRA_6,
    DBC_MOUSE_BUTTON_EXTRA_7,
    DBC_MOUSE_BUTTON_EXTRA_8,
    DBC_MOUSE_BUTTON_EXTRA_9,
    DBC_MOUSE_BUTTON_EXTRA_10,
} DBCMouseButton;

typedef struct DBCEventMouseMove {
    DBCEventHeader header;
    uint32_t x, y;
} DBCEventMouseMove;

typedef struct DBCEventMouseButtonPress {
    DBCEventHeader header;
    uint32_t x, y;
    DBCButton button;
} DBCEventMouseButtonPress;

typedef struct DBCEventMouseButtonRelease {
    DBCEventHeader header;
    uint32_t x, y;
    DBCButton button;
} DBCEventMouseButtonRelease;

typedef struct DBCEventMouseScroll {
    DBCEventHeader header;
    DBCAxis axis;
    uint32_t x, y;
} DBCEventMouseScroll;

#endif //DBC_MOUSE_H
