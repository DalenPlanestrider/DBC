/*
#include "dbc/render/vulkan/vkshader_layouts.h"
#include "dbc/render/vulkan/vkstate.h"

const DBCVkShaderLayout objectLayouts[] = {
{
    .name = dbc_static_sv("Debug Square via push constant"),
    .drawtype = DBCVK_DRAW_TYPE_DEBUG_SQUARE,
    .layout = {
        .name = "Expected Layout",
        .size = 32,
        .offset = 0,
        .type = DBCVK_SHADER_LOCATION_PUSH,
        .varInfo.typeFlags = DBCVK_SHADER_VAR_FLAG_STRUCT,
        .childCount = 2,
        .children = (DBCVkShaderLocation[]){
            {
                .name = "squareCoords",
                .size = sizeof(vec4),
                .offset = 0,
                .type = DBCVK_SHADER_LOCATION_MEMBER,
                .varInfo = {
                    .typeFlags = DBCVK_SHADER_VAR_FLAG_FLOAT | DBCVK_SHADER_VAR_FLAG_VECTOR,
                    .numeric = {
                        .signedness = 1,
                        .width = 32
                    },
                    .vector = {
                        .components = 4
                    }
                }
            },
            {
                .name = "color",
                .size = sizeof(vec4),
                .offset = sizeof(vec4),
                .type = DBCVK_SHADER_LOCATION_MEMBER,
                .varInfo = {
                    .typeFlags = DBCVK_SHADER_VAR_FLAG_FLOAT | DBCVK_SHADER_VAR_FLAG_VECTOR,
                    .numeric = {
                        .signedness = 1,
                        .width = 32
                    },
                    .vector = {
                        .components = 4
                    }
                }
            }
        }
    }
},
{
    .name = dbc_static_sv("Debug Cube via push constant"),
    .drawtype = DBCVK_DRAW_TYPE_DEBUG_CUBE,
    .layout = {
        .name = "Expected Layout",
        .size = 80,
        .offset = 0,
        .type = DBCVK_SHADER_LOCATION_PUSH,
        .varInfo.typeFlags = DBCVK_SHADER_VAR_FLAG_STRUCT,
        .childCount = 2,
        .children = (DBCVkShaderLocation[]){
            {
                .name = "cubeModel",
                .size = sizeof(mat4),
                .offset = 0,
                .type = DBCVK_SHADER_LOCATION_MEMBER,
                .varInfo = {
                    .typeFlags = DBCVK_SHADER_VAR_FLAG_FLOAT | DBCVK_SHADER_VAR_FLAG_MATRIX,
                    .numeric = {
                        .signedness = 1,
                        .width = 32
                    },
                    .matrix = {
                        .columns = 4,
                        .rows = 4
                    }
                }
            },
            {
                .name = "color",
                .size = sizeof(vec4),
                .offset = sizeof(mat4),
                .type = DBCVK_SHADER_LOCATION_MEMBER,
                .varInfo = {
                    .typeFlags = DBCVK_SHADER_VAR_FLAG_FLOAT | DBCVK_SHADER_VAR_FLAG_VECTOR,
                    .numeric = {
                        .signedness = 1,
                        .width = 32
                    },
                    .vector = {
                        .components = 4
                    }
                }
            }
        }
    }
},
{
    .name = dbc_static_sv("Debug letter via push constant"),
    .layout = {
        .name = "Expected Layout",
        .size = 3 * sizeof(vec4),
        .offset = 0,
        .type = DBCVK_SHADER_LOCATION_PUSH,
        .varInfo.typeFlags = DBCVK_SHADER_VAR_FLAG_STRUCT,
        .childCount = 3,
        .children = (DBCVkShaderLocation[]){
            {
                .name = "squareCoords",
                .size = sizeof(vec4),
                .offset = 0,
                .type = DBCVK_SHADER_LOCATION_MEMBER,
                .varInfo = {
                    .typeFlags = DBCVK_SHADER_VAR_FLAG_FLOAT | DBCVK_SHADER_VAR_FLAG_VECTOR,
                    .numeric = {
                        .signedness = 1,
                        .width = 32
                    },
                    .vector = {
                        .components = 4
                    }
                }
            },
            {
                .name = "color",
                .size = sizeof(vec4),
                .offset = sizeof(vec4),
                .type = DBCVK_SHADER_LOCATION_MEMBER,
                .varInfo = {
                    .typeFlags = DBCVK_SHADER_VAR_FLAG_FLOAT | DBCVK_SHADER_VAR_FLAG_VECTOR,
                    .numeric = {
                        .signedness = 1,
                        .width = 32
                    },
                    .vector = {
                        .components = 4
                    }
                }
            },
            {
                .name = "letterCoords",
                .size = sizeof(vec4),
                .offset = 2 * sizeof(vec4),
                .type = DBCVK_SHADER_LOCATION_MEMBER,
                .varInfo = {
                    .typeFlags = DBCVK_SHADER_VAR_FLAG_FLOAT | DBCVK_SHADER_VAR_FLAG_VECTOR,
                    .numeric = {
                        .signedness = 1,
                        .width = 32
                    },
                    .vector = {
                        .components = 4
                    }
                }
            },
        }
    }
}
};

const size_t objectLayoutCount = arraylen(objectLayouts);

const DBCVkShaderLayout globalLayout = {
    .name = dbc_static_sv("Global Layout"),
    .layout = {
        .size = sizeof(DBCVkSetGlobalData),
        .offset = 0,
        .type = DBCVK_SHADER_LOCATION_SET,
        .as.set = {
            .id = 0
        },
        .childCount = 1,
        .children = (DBCVkShaderLocation[]){
            {
                .name = "Expected Layout",
                .size = sizeof(DBCVkSetGlobalData),
                .offset = 0,
                .type = DBCVK_SHADER_LOCATION_BINDING,
                .varInfo = {
                    .typeName = "Global",
                    .typeFlags = DBCVK_SHADER_VAR_FLAG_STRUCT,
                },
                .as.binding = {
                    .id = 0,
                },
                .childCount = 5,
                .children = (DBCVkShaderLocation[]){
                    {
                        .name = "time",
                        .size = sizeof(float),
                        .offset = offsetof(DBCVkSetGlobalData, time),
                        .type = DBCVK_SHADER_LOCATION_MEMBER,
                        .varInfo = {
                            .typeFlags = DBCVK_SHADER_VAR_FLAG_FLOAT,
                            .numeric = {
                                .signedness = 1,
                                .width = sizeof(float) * 8
                            },
                        }
                    },
                    {
                        .name = "delta",
                        .size = sizeof(float),
                        .offset = offsetof(DBCVkSetGlobalData, delta),
                        .type = DBCVK_SHADER_LOCATION_MEMBER,
                        .varInfo = {
                            .typeFlags = DBCVK_SHADER_VAR_FLAG_FLOAT,
                            .numeric = {
                                .signedness = 1,
                                .width = sizeof(float) * 8
                            },
                        }
                    },
                    {
                        .name = "frame",
                        .size = sizeof(uint32_t),
                        .offset = offsetof(DBCVkSetGlobalData, frame),
                        .type = DBCVK_SHADER_LOCATION_MEMBER,
                        .varInfo = {
                            .typeFlags = DBCVK_SHADER_VAR_FLAG_INT,
                            .numeric = {
                                .signedness = 0,
                                .width = sizeof(uint32_t) * 8
                            },
                        }
                    },
                    {
                        .name = "brightness",
                        .size = sizeof(float),
                        .offset = offsetof(DBCVkSetGlobalData, brightness),
                        .type = DBCVK_SHADER_LOCATION_MEMBER,
                        .varInfo = {
                            .typeFlags = DBCVK_SHADER_VAR_FLAG_FLOAT,
                            .numeric = {
                                .signedness = 1,
                                .width = sizeof(float) * 8
                            },
                        }
                    },
                    {
                        .name = "gamma",
                        .size = sizeof(float),
                        .offset = offsetof(DBCVkSetGlobalData, gamma),
                        .type = DBCVK_SHADER_LOCATION_MEMBER,
                        .varInfo = {
                            .typeFlags = DBCVK_SHADER_VAR_FLAG_FLOAT,
                            .numeric = {
                                .signedness = 1,
                                .width = sizeof(float) * 8
                            },
                        }
                    },
                },
            }
        },
    }
};

const DBCVkShaderLayout passLayout = {
    .name = dbc_static_sv("Pass Layout"),
    .layout = {
        .size = sizeof(DBCVkSetPassData),
        .offset = 0,
        .type = DBCVK_SHADER_LOCATION_SET,
        .as.set.id = 1,
        .children = (DBCVkShaderLocation[]){
            {
                .name = "Expected Layout",
                .size = sizeof(DBCVkSetPassData),
                .offset = 0,
                .type = DBCVK_SHADER_LOCATION_BINDING,
                .varInfo = {
                    .typeName = "Pass",
                    .typeFlags = DBCVK_SHADER_VAR_FLAG_STRUCT,
                },
                .as.binding = {
                    .id = 0,
                },
                .children = (DBCVkShaderLocation[]){
                                        {
                        .name = "attachmentFlags",
                        .size = sizeof(uint32_t),
                        .offset = offsetof(DBCVkSetPassData, attachmentFlags),
                        .type = DBCVK_SHADER_LOCATION_MEMBER,
                        .varInfo = {
                            .typeFlags = DBCVK_SHADER_VAR_FLAG_INT,
                            .numeric = {
                                .signedness = 0,
                                .width = sizeof(uint32_t) * 8
                            },
                        }
                    },
                    {
                        .name = "drawingTo",
                        .size = sizeof(uint32_t),
                        .offset = offsetof(DBCVkSetPassData, drawingTo),
                        .type = DBCVK_SHADER_LOCATION_MEMBER,
                        .varInfo = {
                            .typeFlags = DBCVK_SHADER_VAR_FLAG_INT,
                            .numeric = {
                                .signedness = 0,
                                .width = sizeof(uint32_t) * 8
                            },
                        }
                    },
                    {
                        .name = "view",
                        .size = sizeof(mat4),
                        .offset = offsetof(DBCVkSetPassData, view),
                        .type = DBCVK_SHADER_LOCATION_MEMBER,
                        .varInfo = {
                            .typeFlags = DBCVK_SHADER_VAR_FLAG_FLOAT | DBCVK_SHADER_VAR_FLAG_MATRIX,
                            .numeric = {
                                .signedness = 1,
                                .width = sizeof(float) * 8
                            },
                            .matrix = {
                                .columns = 4,
                                .rows = 4
                            }
                        }
                    },
                    {
                        .name = "projection",
                        .size = sizeof(mat4),
                        .offset = offsetof(DBCVkSetPassData, projection),
                        .type = DBCVK_SHADER_LOCATION_MEMBER,
                        .varInfo = {
                            .typeFlags = DBCVK_SHADER_VAR_FLAG_FLOAT | DBCVK_SHADER_VAR_FLAG_MATRIX,
                            .numeric = {
                                .signedness = 1,
                                .width = sizeof(float) * 8
                            },
                            .matrix = {
                                .columns = 4,
                                .rows = 4
                            }
                        }
                    },
                    {
                        .name = "screenspace",
                        .size = sizeof(mat4),
                        .offset = offsetof(DBCVkSetPassData, screenspace),
                        .type = DBCVK_SHADER_LOCATION_MEMBER,
                        .varInfo = {
                            .typeFlags = DBCVK_SHADER_VAR_FLAG_FLOAT | DBCVK_SHADER_VAR_FLAG_MATRIX,
                            .numeric = {
                                .signedness = 1,
                                .width = sizeof(float) * 8
                            },
                            .matrix = {
                                .columns = 4,
                                .rows = 4
                            }
                        }
                    },
                    {
                        .name = "resolution",
                        .size = sizeof(vec3),
                        .offset = offsetof(DBCVkSetPassData, resolution),
                        .type = DBCVK_SHADER_LOCATION_MEMBER,
                        .varInfo = {
                            .typeFlags = DBCVK_SHADER_VAR_FLAG_FLOAT | DBCVK_SHADER_VAR_FLAG_VECTOR,
                            .numeric = {
                                .signedness = 1,
                                .width = sizeof(float) * 8
                            },
                            .vector = {
                                .components = 3
                            }
                        }
                    },
                },
                .childCount = 6
            }
        },
        .childCount = 1
    }
};

const DBCVkShaderLayout materialFlagLayout = {
    .name = dbc_static_sv("Material Flag Layout"),
    .layout = {
        .size = 16,
        .offset = 0,
        .type = DBCVK_SHADER_LOCATION_BINDING,
        .varInfo = {
            .typeFlags = DBCVK_SHADER_VAR_FLAG_STRUCT,
            .typeName = "TextureFlags"
        },
        .as.binding.id = 1,
        .children = (DBCVkShaderLocation[]){
            {
                .name = "textureFlags",
                .size = sizeof(vec4),
                .offset = 0,
                .type = DBCVK_SHADER_LOCATION_MEMBER,
                .varInfo = {
                    .typeFlags = DBCVK_SHADER_VAR_FLAG_INT | DBCVK_SHADER_VAR_FLAG_VECTOR,
                    .numeric = {
                        .signedness = false,
                        .width = 32
                    },
                    .vector = {
                        .components = 4
                    }
                }
            }
        },
        .childCount = 1
    }
};

const DBCVkShaderLayout materialTextureLayouts[] = {
    {
        .name = dbc_static_sv("texture0 layout"),
        .layout = {
            .type = DBCVK_SHADER_LOCATION_BINDING,
            .varInfo = {
                .typeFlags = DBCVK_SHADER_VAR_FLAG_SAMPLER | DBCVK_SHADER_VAR_FLAG_IMAGE,
            },
            .as.binding.id = 1,
        }
    },
    {
        .name = dbc_static_sv("textures layout"),
        .layout = {
            .type = DBCVK_SHADER_LOCATION_BINDING,
            .varInfo = {
                .typeFlags = DBCVK_SHADER_VAR_FLAG_SAMPLER | DBCVK_SHADER_VAR_FLAG_IMAGE | DBCVK_SHADER_VAR_FLAG_ARRAY,
                .arrayLength = DBCVK_MATERIAL_MAX_TEXTURES
            },
            .as.binding.id = 1,
        }
    }
};

const size_t materialTextureLayoutCount = sizeof(materialTextureLayouts) / sizeof(materialTextureLayouts[0]);
*/