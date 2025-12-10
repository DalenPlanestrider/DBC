#ifndef DBC_KEYBOARD_H
#define DBC_KEYBOARD_H

#include "dbc/input/event.h"

#define DBC_EVENT_KEY_PRESS 10
#define DBC_EVENT_KEY_RELEASE 11

typedef struct DBCEventKeyPress {
    DBCEventHeader header;
    uint32_t scancode;
    uint32_t keycode;
} DBCEventKeyPress;

typedef struct DBCEventKeyRelease {
    DBCEventHeader header;
    uint32_t scancode;
    uint32_t keycode;
} DBCEventKeyRelease;

/* Key documentation:
 *
 * Keys are a little funky, but here's the gist. Scancode represents the native
 * system's representation of a key, and should generally map to a physical key on the board.
 * It's always guaranteed to be set in every event to whatever the system provided (barring a
 * few minor tweaks, such as X backends using the -8 conversion to evdev events).
 *
 * Keycodes are more a representation of what a key means logically, and aren't necessarily
 * guaranteed to be set to anything useful. What scancode gets mapped to what keycode depends
 * on the active mapping. By default, DBC uses a simple US QWERTY layout, but it's replaceable
 * in keymapping.h
 */

#define DBC_KEYCODE_UNKNOWN        0
#define DBC_KEYCODE_ESC            1
#define DBC_KEYCODE_1              2
#define DBC_KEYCODE_2              3
#define DBC_KEYCODE_3              4
#define DBC_KEYCODE_4              5
#define DBC_KEYCODE_5              6
#define DBC_KEYCODE_6              7
#define DBC_KEYCODE_7              8
#define DBC_KEYCODE_8              9
#define DBC_KEYCODE_9              10
#define DBC_KEYCODE_0              11
#define DBC_KEYCODE_MINUS          12
#define DBC_KEYCODE_EQUAL          13
#define DBC_KEYCODE_BACKSPACE      14
#define DBC_KEYCODE_TAB            15
#define DBC_KEYCODE_Q              16
#define DBC_KEYCODE_W              17
#define DBC_KEYCODE_E              18
#define DBC_KEYCODE_R              19
#define DBC_KEYCODE_T              20
#define DBC_KEYCODE_Y              21
#define DBC_KEYCODE_U              22
#define DBC_KEYCODE_I              23
#define DBC_KEYCODE_O              24
#define DBC_KEYCODE_P              25
#define DBC_KEYCODE_LEFTBRACE      26
#define DBC_KEYCODE_RIGHTBRACE     27
#define DBC_KEYCODE_ENTER          28
#define DBC_KEYCODE_LEFTCTRL       29
#define DBC_KEYCODE_A              30
#define DBC_KEYCODE_S              31
#define DBC_KEYCODE_D              32
#define DBC_KEYCODE_F              33
#define DBC_KEYCODE_G              34
#define DBC_KEYCODE_H              35
#define DBC_KEYCODE_J              36
#define DBC_KEYCODE_K              37
#define DBC_KEYCODE_L              38
#define DBC_KEYCODE_SEMICOLON      39
#define DBC_KEYCODE_APOSTROPHE     40
#define DBC_KEYCODE_GRAVE          41
#define DBC_KEYCODE_LEFTSHIFT      42
#define DBC_KEYCODE_BACKSLASH      43
#define DBC_KEYCODE_Z              44
#define DBC_KEYCODE_X              45
#define DBC_KEYCODE_C              46
#define DBC_KEYCODE_V              47
#define DBC_KEYCODE_B              48
#define DBC_KEYCODE_N              49
#define DBC_KEYCODE_M              50
#define DBC_KEYCODE_COMMA          51
#define DBC_KEYCODE_DOT            52
#define DBC_KEYCODE_SLASH          53
#define DBC_KEYCODE_RIGHTSHIFT     54
#define DBC_KEYCODE_KPASTERISK     55
#define DBC_KEYCODE_LEFTALT        56
#define DBC_KEYCODE_SPACE          57
#define DBC_KEYCODE_CAPSLOCK       58
#define DBC_KEYCODE_F1             59
#define DBC_KEYCODE_F2             60
#define DBC_KEYCODE_F3             61
#define DBC_KEYCODE_F4             62
#define DBC_KEYCODE_F5             63
#define DBC_KEYCODE_F6             64
#define DBC_KEYCODE_F7             65
#define DBC_KEYCODE_F8             66
#define DBC_KEYCODE_F9             67
#define DBC_KEYCODE_F10            67
#define DBC_KEYCODE_NUMLOCK        69
#define DBC_KEYCODE_SCROLLLOCK     70
#define DBC_KEYCODE_KP7            71
#define DBC_KEYCODE_KP8            72
#define DBC_KEYCODE_KP9            73
#define DBC_KEYCODE_KPMINUS        74
#define DBC_KEYCODE_KP4            75
#define DBC_KEYCODE_KP5            76
#define DBC_KEYCODE_KP6            77
#define DBC_KEYCODE_KPPLUS         78
#define DBC_KEYCODE_KP1            79
#define DBC_KEYCODE_KP2            80
#define DBC_KEYCODE_KP3            81
#define DBC_KEYCODE_KP0            82
#define DBC_KEYCODE_KPDOT          83
#define DBC_KEYCODE_F11            84
#define DBC_KEYCODE_F12            85
#define DBC_KEYCODE_KPENTER        86
#define DBC_KEYCODE_RIGHTCTRL      87
#define DBC_KEYCODE_RIGHTALT       88
#define DBC_KEYCODE_HOME           89
#define DBC_KEYCODE_UP             90
#define DBC_KEYCODE_PAGEUP         91
#define DBC_KEYCODE_LEFT           92
#define DBC_KEYCODE_RIGHT          93
#define DBC_KEYCODE_END            94
#define DBC_KEYCODE_DOWN           95
#define DBC_KEYCODE_PAGEDOWN       96
#define DBC_KEYCODE_INSERT         97
#define DBC_KEYCODE_DELETE         98
#define DBC_KEYCODE_LSQUARE        99
#define DBC_KEYCODE_RSQUARE        100
#define DBC_KEYCODE_COLON          100
#define DBC_KEYCODE_SINGLEQUOTE    101
#define DBC_KEYCODE_KPSLASH        102
#define DBC_KEYCODE_ARROW_UP       103
#define DBC_KEYCODE_ARROW_LEFT     104
#define DBC_KEYCODE_ARROW_RIGHT    105
#define DBC_KEYCODE_ARROW_DOWN     106
#define DBC_KEYCODE_SUPER          107
#define DBC_KEYCODE_MENU           108

#define DBC_KEYSYM_UNKNOWN         0


#endif //DBC_KEYBOARD_H
