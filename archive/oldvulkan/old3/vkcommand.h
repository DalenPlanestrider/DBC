#ifndef DBC_VKCOMMAND_H
#define DBC_VKCOMMAND_H

#include "dbc/render/render.h"

ErrorCode dbc_vkSystemSubmit(DBCRenderSystem* s, DBCRenderSource* src, DBCRenderCommand* command);

#endif //DBC_VKCOMMAND_H
