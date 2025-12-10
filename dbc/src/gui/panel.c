/*
#include "dbc/gui/panel.h"
#include "dbc/render/wrapper.h"

static ErrorCode __dbc_panelDraw(DBCUINode* node, ...) {
    va_list args;
    va_start(args, node);

    DBCOptWindow* window = va_arg(args, DBCOptWindow*);
    const float* globalTransform = va_arg(args, float*);

    va_end(args);

    DBCUIPanel* panel = (DBCUIPanel*)node;

    return dbc_cmdDrawUISquircle(
        window,
        DBC_FLOAT_TO_CONST_MAT4_ARG(globalTransform),
        panel->roundingFactor,
        panel->color,
        panel->texture
    );
}

DBCUIVtable dbc_uiVtablePanel = {
    .event = dbc_uiEventDefault,
    .draw = __dbc_panelDraw
};


DBCUIPanel* dbc_uiPanelInit(DBCOptWindow* window) {
    DBCAllocator* a = window->allocator;

    DBCUIPanel* panel = dbc_alloc(a, sizeof(DBCUIPanel*));
    if (!panel) return NULL;

    memset(panel, 0, sizeof(*panel));

    panel->node.alloc = a;
    panel->node.type = DBC_UINODE_PANEL;
    panel->node.vtable = &dbc_uiVtablePanel;

    
    dbc_vec4Dup(panel->color, (vec4){ 1.0f, 1.0f, 1.0f, 1.0f });

    return panel;
}
*/