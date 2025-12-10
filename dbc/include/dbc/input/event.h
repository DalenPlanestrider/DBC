#ifndef DBC_INPUT_EVENT_H
#define DBC_INPUT_EVENT_H

#include "dbc/core/core.h"

#define DBC_EVENT_FAMILY_MOUSE 0x01
#define DBC_EVENT_FAMILY_WINDOW 0x02
#define DBC_EVENT_FAMILY_KEYBOARD 0x04
#define DBC_EVENT_FAMILY_CONTROLLER 0x08
#define DBC_EVENT_FAMILY_ALL 0xFFFFFFFFu

typedef struct DBCEventHeader {
    uint32_t family;
    uint32_t type;
} DBCEventHeader;

// Mouse/gamepad buttons
typedef struct DBCButton {
    uint32_t raw;
    uint32_t logical;
} DBCButton;

// A continuous axis, scrolling/joystick dims
typedef struct {
    uint32_t raw;
    uint32_t logical;
    float value;
} DBCAxis;

// Joystick state
typedef struct {
    uint32_t raw;
    uint32_t logical;
    DBCAxis x, y;
} DBCJoystick;

#endif //DBC_INPUT_EVENT_H
