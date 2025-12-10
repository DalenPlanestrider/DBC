/*
#ifndef DBC_GUI_BASE_H
#define DBC_GUI_BASE_H

#include "dbc/core/allocator.h"
#include "dbc/core/string.h"
#include "dbc/math/linalg.h"
#include "dbc/render/render.h"

CPPGUARD

struct DBCOptWindow;

struct DBCUINode;
typedef struct DBCUINode DBCUINode;

struct DBCUIEvent;
typedef struct DBCUIEvent DBCUIEvent;

typedef bool (*DBCUIEventHandler)(DBCUINode* node, DBCUIEvent* event);
typedef ErrorCode (*DBCUIMethod)(DBCUINode* node, ...);

typedef uint32_t NodeType;
typedef uint32_t EventType;

#define DBC_UINODE_NODE 0
#define DBC_UINODE_PANEL 1

#define DBC_UIEVENT_NONE 0
#define DBC_UIEVENT_GEOMETRY_CHANGED 1
#define DBC_UIEVENT_DRAWN 2
#define DBC_UIEVENT_KEYBOARD 3
#define DBC_UIEVENT_MOUSE 4
#define DBC_UIEVENT_FOCUS_GAIN 5
#define DBC_UIEVENT_FOCUS_LOST 6
#define DBC_UIEVENT_ENABLED 7
#define DBC_UIEVENT_DISABLED 8
#define DBC_UIEVENT_HIDDEN 9
#define DBC_UIEVENT_SHOWN 10
#define DBC_UIEVENT_CHILD_ADDED 11
#define DBC_UIEVENT_ADDED_TO_PARENT 12

#define DBC_UIEVENT_USER_EXTENSION 512

struct DBCUIEvent {
    EventType type;
    union {
        struct { 
            float x, y, w, h;
            bool posChanged, sizeChanged;
        } geometryChanged;
        struct { float x, y; int button; } onMouse;
        struct { int button; } onKeyboard;
        struct { DBCUINode* child; } onChildAdded;
        struct { DBCUINode* parent; } onAddedToParent;

        void* data;
    } as;
};

struct DBCUIVtable;
typedef struct DBCUIVtable DBCUIVtable;

struct DBCUIVtable{
    DBCUIVtable* parentTypeTable;

    bool (*event)(DBCUINode* node, DBCUIEvent* event);
    
    DBCUIEventHandler onGeometryChanged;
    DBCUIEventHandler onDrawn;
    DBCUIEventHandler onMouse;
    DBCUIEventHandler onKeyboard;
    DBCUIEventHandler onFocusGain;
    DBCUIEventHandler onFocusLost;
    DBCUIEventHandler onEnabled;
    DBCUIEventHandler onDisabled;
    DBCUIEventHandler onHidden;
    DBCUIEventHandler onShown;
    DBCUIEventHandler onChildAdded;
    DBCUIEventHandler onAddedToParent;
    DBCUIEventHandler reserved1[4]; // 16 slots total reserved for named handlers

    DBCUIEventHandler otherHandlers[16]; // 16 slots for user expansion of event handlers

    DBCUIMethod init;               // sig: (self, ...)
    DBCUIMethod deinit;             // sig: (self)
    DBCUIMethod draw;               // sig: (self, Window* window, mat4 globalTransform) - note that in the method, the mat4 decays to a single float*
    DBCUIMethod addChild;           // sig: (self, Node* child)
    DBCUIMethod globalTransform;    // sig: (self, mat4* transformOut)
    DBCUIMethod setGeometry;        // sig: (self, float x, float y, float w, float h)
    DBCUIMethod setPos;             // sig: (self, float x, float y)
    DBCUIMethod setSize;            // sig: (self, float w, float h)
    DBCUIMethod reserved2[28]; // 32 slots total reserved for named methods

    DBCUIMethod otherMethods[32]; // 32 slots for user expansion of methods
};

bool dbc_uiEventDefault(DBCUINode* node, DBCUIEvent* event);

typedef struct {
    DBCUINode* nodes;
    size_t count;
    size_t cap;
} DBCUINodeList;

struct DBCUINode {
    DBCAllocator* alloc;
    DBCUINode* parent;
    DBCUIVtable* vtable;
    mat4 tansform;
    DBCUINodeList children;
    NodeType type;
    int32_t flags;
};

#define DBC_UINODE_IS_ENABLED(node) (node->flags & 0x01)
#define DBC_UINODE_IS_VISIBLE(node) (node->flags & 0x02)
#define DBC_UINODE_IS_FOCUSED(node) (node->flags & 0x04)
#define DBC_UINODE_IS_ARMED(node) (node->flags & 0x08)
#define DBC_UINODE_IS_DIRTY(node) (node->flags & 0x10)

void dbc_uiMethodDeinit(DBCUINode* node);
ErrorCode dbc_uiMethodAddChild(DBCUINode* node, DBCUINode* child);
ErrorCode dbc_uiMethodGlobalTransform(DBCUINode* node, mat4* transformOut);
ErrorCode dbc_uiMethodSetGeometry(DBCUINode* node, float x, float y, float w, float h);
ErrorCode dbc_uiMethodSetPos(DBCUINode* node, float x, float y);
ErrorCode dbc_uiMethodSetSize(DBCUINode* node, float w, float h);
ErrorCode dbc_uiMethodDraw(DBCUINode* node, DBCOptWindow* window, mat4 globalTransform);

CPPEND

#endif //DBC_GUI_BASE_H
*/