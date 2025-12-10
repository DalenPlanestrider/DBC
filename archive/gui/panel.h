/*
#ifndef DBC_GUI_PANEL_H
#define DBC_GUI_PANEL_H

#include "base.h"

CPPGUARD

/// A simple visual panel
typedef struct {
    DBCUINode node;
    float roundingFactor;
    vec4 color;
    ResourceHandle texture;
} DBCUIPanel;


extern DBCUIVtable dbc_uiVtablePanel;

DBCUIPanel* dbc_uiPanelInit(DBCOptWindow* window);

CPPEND

#endif //DBC_GUI_PANEL_H
*/