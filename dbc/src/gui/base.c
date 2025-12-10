/*
#include "dbc/gui/base.h"


bool dbc_uiEventDefault(DBCUINode* node, DBCUIEvent* event) {
    DBCUIVtable* table = node->vtable;

    while(table) {
        switch(event->type) {
            case DBC_UIEVENT_GEOMETRY_CHANGED:
                if (table->onGeometryChanged) return table->onGeometryChanged(node, event);
                break;
            case DBC_UIEVENT_DRAWN:
                if (table->onDrawn) return table->onDrawn(node, event);
                break;
            case DBC_UIEVENT_KEYBOARD:
                if (table->onKeyboard) return table->onKeyboard(node, event);
                break;
            case DBC_UIEVENT_MOUSE:
                if (table->onMouse) return table->onMouse(node, event);
                break;
            case DBC_UIEVENT_FOCUS_GAIN:
                if (table->onFocusGain) return table->onFocusGain(node, event);
                break;
            case DBC_UIEVENT_FOCUS_LOST:
                if (table->onFocusLost) return table->onFocusLost(node, event);
                break;
            case DBC_UIEVENT_ENABLED:
                if (table->onEnabled) return table->onEnabled(node, event);
                break;
            case DBC_UIEVENT_DISABLED:
                if (table->onDisabled) return table->onDisabled(node, event);
                break;
            case DBC_UIEVENT_HIDDEN:
                if (table->onHidden) return table->onHidden(node, event);
                break;
            case DBC_UIEVENT_SHOWN:
                if (table->onShown) return table->onShown(node, event);
                break;
            case DBC_UIEVENT_CHILD_ADDED:
                if (table->onChildAdded) return table->onChildAdded(node, event);
                break;
            case DBC_UIEVENT_ADDED_TO_PARENT:
                if (table->onAddedToParent) return table->onAddedToParent(node, event);
                break;
            default:
                return false;
        }

        table = table->parentTypeTable;
    }

    return false;
}

static inline DBCUIMethod __fetchMethod(DBCUINode* node, size_t methodOffset) {
    DBCUIVtable* table = node->vtable;
    while(table) {
        DBCUIMethod* methodPtr = (DBCUIMethod*)((uint8_t*)table + methodOffset);
        if (*methodPtr) { return *methodPtr; }
        table = table->parentTypeTable;
    }

    return NULL;
}

#define OFFSET_OF(type, member) ((size_t)&((type*)0)->member)
#define FETCH_METHOD(node, name) __fetchMethod(node, OFFSET_OF(DBCUIVtable, name))

ErrorCode dbc_uiMethodAddChild(DBCUINode* node, DBCUINode* child) {
    DBCUIMethod method = FETCH_METHOD(node, addChild);
    if (!method) { return ERR_NOT_SUPPORTED; }
    
    ErrorCode code = method(node, child);

    if (code == ERR_SUCCESS) {
        DBCUIEvent e;
        e.type = DBC_UIEVENT_CHILD_ADDED;
        e.as.onChildAdded.child = child;

        node->vtable->event(node, &e);

        e.type = DBC_UIEVENT_ADDED_TO_PARENT;
        e.as.onAddedToParent.parent = node;

        child->vtable->event(child, &e);
    }

    return code;
}

ErrorCode dbc_uiMethodGlobalTransform(DBCUINode* node, mat4* transformOut) {
    DBCUIMethod method = FETCH_METHOD(node, globalTransform);
    if (!method) { return ERR_NOT_SUPPORTED; }
    return method(node, transformOut);
}

void dbc_uiMethodDeinit(DBCUINode* node) {
    DBCUIMethod method = FETCH_METHOD(node, deinit);
    
    if (method) {
        // Ignore failures 
        method(node);
    }

    dbc_free(node->alloc, node);
}

ErrorCode dbc_uiMethodSetGeometry(DBCUINode* node, float x, float y, float w, float h) {
    DBCUIMethod method = FETCH_METHOD(node, setGeometry);
    if (!method) { return ERR_NOT_SUPPORTED; }

    ErrorCode code = method(node, x, y, w, h);

    if (code == ERR_SUCCESS) {
        DBCUIEvent e;
        e.type = DBC_UIEVENT_GEOMETRY_CHANGED;
        e.as.geometryChanged.x = x;
        e.as.geometryChanged.y = y;
        e.as.geometryChanged.w = w;
        e.as.geometryChanged.h = h;
        e.as.geometryChanged.posChanged = true;
        e.as.geometryChanged.sizeChanged = true;

        node->vtable->event(node, &e);
    }

    return code;
}

ErrorCode dbc_uiMethodSetPos(DBCUINode* node, float x, float y) {
    DBCUIMethod method = FETCH_METHOD(node, setPos);
    if (!method) { return ERR_NOT_SUPPORTED; }

    ErrorCode code = method(node, x, y);

    if (code == ERR_SUCCESS) {
        DBCUIEvent e;
        e.type = DBC_UIEVENT_GEOMETRY_CHANGED;
        e.as.geometryChanged.x = x;
        e.as.geometryChanged.y = y;
        e.as.geometryChanged.posChanged = true;

        node->vtable->event(node, &e);
    }

    return code;
}

ErrorCode dbc_uiMethodSetSize(DBCUINode* node, float w, float h) {
    DBCUIMethod method = FETCH_METHOD(node, setSize);
    if (!method) { return ERR_NOT_SUPPORTED; }

    ErrorCode code = method(node, w, h);

    if (code == ERR_SUCCESS) {
        DBCUIEvent e;
        e.type = DBC_UIEVENT_GEOMETRY_CHANGED;
        e.as.geometryChanged.w = w;
        e.as.geometryChanged.h = h;
        e.as.geometryChanged.sizeChanged = true;

        node->vtable->event(node, &e);
    }

    return code;
}

ErrorCode dbc_uiMethodDraw(DBCUINode* node, DBCOptWindow* window, mat4 globalTransform) {
    DBCUIMethod method = FETCH_METHOD(node, draw);
    if (!method) { return ERR_NOT_SUPPORTED; }

    ErrorCode code = method(node, window, globalTransform);

    if (code == ERR_SUCCESS) {
        DBCUIEvent e;
        e.type = DBC_UIEVENT_DRAWN;

        node->vtable->event(node, &e);
    }

    return code;
}
*/