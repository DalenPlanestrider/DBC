#ifndef DBC_RENDER_H
#define DBC_RENDER_H

#include "dbc/core/string.h"
#include "dbc/window/window.h"
#include "dbc/core/log.h"
#include "dbc/math/linalg.h"
#include "dbc/render/resource.h"

CPPGUARD


typedef uint32_t VertexUint;
typedef int32_t VertexInt;
typedef uint32_t DBCRenderAPI;
typedef uint32_t DBCRenderCommandType;
typedef uint32_t DBCRenderExtensionType;
typedef struct { float r, g, b, a; } DBCColor;

#define DBC_COLOR_FROM_RGBA(r, g, b, a) (DBCColor){ (r) / 255.0f, (g) / 255.0f, (b) / 255.0f, (a) / 255.0f }
#define DBC_COLOR_FROM_HEX(hexcode) DBC_COLOR_RGBA( \
    hexcode & 0x000000FF, \
    (hexcode & 0x0000FF00) >> 8, \
    (hexcode & 0x00FF0000) >> 16, \
    (hexcode & 0xFF000000) >> 24 \
)
#define DBC_COLOR_FROM_VEC4(vec) DBC_COLOR_FROM_RGBA(vec[0], vec[1], vec[2], vec[3])
#define DBC_COLOR_TO_PTR(colorPtr) (float*)(colorPtr)

#define DBC_MAX_MATERIAL_TEXTURES 8
#define DBC_MAX_SHADER_STAGES 8

struct DBCRenderSystem;
typedef struct DBCRenderSystem DBCRenderSystem;

typedef enum DBCImageChannel {
    DBC_IMG_CHANNEL_NONE,
    DBC_IMG_CHANNEL_RED,
    DBC_IMG_CHANNEL_GREEN,
    DBC_IMG_CHANNEL_BLUE,
    DBC_IMG_CHANNEL_ALPHA,
} DBCImageChannel;

#define DBC_MAX_IMAGE_CHANNELS 4
typedef struct DBCImageLayout {
    DBCImageChannel channels[DBC_MAX_IMAGE_CHANNELS];
} DBCImageLayout;

typedef enum DBCVertexField {
    DBC_VERTEX_NONE,
    DBC_VERTEX_POS_VEC2,
    DBC_VERTEX_POS_VEC3,
    DBC_VERTEX_UV_VEC2,
    DBC_VERTEX_UV_VEC3,
    DBC_VERTEX_UV_VEC4,
    DBC_VERTEX_COLOR_VEC3,
    DBC_VERTEX_COLOR_VEC4,
    DBC_VERTEX_NORMAL_VEC3,
    DBC_VERTEX_TANGENT_VEC3,
    DBC_VERTEX_BITANGENT_VEC3,
    DBC_VERTEX_BONEID_UINT,
    DBC_VERTEX_BONEID_UVEC2,
    DBC_VERTEX_BONEID_UVEC4,
    DBC_VERTEX_BONEID_UVEC8,
    DBC_VERTEX_BONEWEIGHT_FLOAT,
    DBC_VERTEX_BONEWEIGHT_VEC2,
    DBC_VERTEX_BONEWEIGHT_VEC4,
    DBC_VERTEX_BONEWEIGHT_VEC8,
    DBC_VERTEX_GENERIC_FLOAT,
    DBC_VERTEX_GENERIC_INT,
    DBC_VERTEX_GENERIC_UINT,
    DBC_VERTEX_GENERIC_VEC2,
    DBC_VERTEX_GENERIC_IVEC2,
    DBC_VERTEX_GENERIC_UVEC2,
    DBC_VERTEX_GENERIC_VEC3,
    DBC_VERTEX_GENERIC_IVEC3,
    DBC_VERTEX_GENERIC_UVEC3,
    DBC_VERTEX_GENERIC_VEC4,
    DBC_VERTEX_GENERIC_IVEC4,
    DBC_VERTEX_GENERIC_UVEC4,
} DBCVertexField;

typedef enum DBCRenderSourceAttachments {
    DBC_ATTACHMENT_NONE,
    DBC_ATTACHMENT_COLOR = 0x01,
    DBC_ATTACHMENT_DEPTH = 0x02,
    DBC_ATTACHMENT_STENCIL = 0x04,
    DBC_ATTACHMENT_ALL = 0x08
} DBCRenderSourceAttachments;

#define DBC_ATTACHMENT_COUNT 3

typedef enum DBCShaderStageType {
    DBC_SHADER_STAGE_NONE,
    DBC_SHADER_STAGE_VERTEX,
    DBC_SHADER_STAGE_FRAGMENT,
    DBC_SHADER_STAGE_GEOMETRY,
    DBC_SHADER_STAGE_TESSELLATION_CONTROL,
    DBC_SHADER_STAGE_TESSELLATION_EVAL,
    DBC_SHADER_STAGE_COMPUTE
} DBCShaderStageType;

static inline size_t dbc_vertexFieldSize(DBCVertexField field) {
    switch(field) {
        case DBC_VERTEX_NONE:
        default:
            return 0;
        
        case DBC_VERTEX_POS_VEC2: 
        case DBC_VERTEX_UV_VEC2:
        case DBC_VERTEX_BONEWEIGHT_VEC2:
        case DBC_VERTEX_GENERIC_VEC2:
            return 2 * sizeof(float);

        case DBC_VERTEX_POS_VEC3:
        case DBC_VERTEX_UV_VEC3:
        case DBC_VERTEX_COLOR_VEC3:
        case DBC_VERTEX_NORMAL_VEC3:
        case DBC_VERTEX_TANGENT_VEC3:
        case DBC_VERTEX_BITANGENT_VEC3:
        case DBC_VERTEX_GENERIC_VEC3:
            return 3 * sizeof(float);

        case DBC_VERTEX_UV_VEC4:
        case DBC_VERTEX_COLOR_VEC4:
        case DBC_VERTEX_BONEWEIGHT_VEC4:
        case DBC_VERTEX_GENERIC_VEC4:
            return 4 * sizeof(float);

        case DBC_VERTEX_BONEWEIGHT_FLOAT:
        case DBC_VERTEX_GENERIC_FLOAT:
            return sizeof(float);

        case DBC_VERTEX_BONEID_UINT: return sizeof(VertexUint);
        case DBC_VERTEX_GENERIC_UINT: return sizeof(VertexUint);
        case DBC_VERTEX_GENERIC_INT: return sizeof(VertexInt);
        case DBC_VERTEX_BONEID_UVEC2 :return 2 * sizeof(VertexUint);
        case DBC_VERTEX_GENERIC_UVEC2: return 2 * sizeof(VertexUint);
        case DBC_VERTEX_GENERIC_IVEC2: return 2 * sizeof(VertexInt);
        case DBC_VERTEX_BONEID_UVEC4: return 4 * sizeof(VertexUint);
        case DBC_VERTEX_BONEID_UVEC8: return 8 * sizeof(VertexUint);
        case DBC_VERTEX_BONEWEIGHT_VEC8: return 8 * sizeof(float);
        case DBC_VERTEX_GENERIC_IVEC3: return 3 * sizeof(VertexInt);
        case DBC_VERTEX_GENERIC_UVEC3: return 3 * sizeof(VertexUint);
        case DBC_VERTEX_GENERIC_IVEC4: return 4 * sizeof(VertexInt);
        case DBC_VERTEX_GENERIC_UVEC4: return 4 * sizeof(VertexUint);
    }
}



#define DBC_MAX_VERTEX_FIELDS 16
typedef struct DBCMeshLayout {
    DBCVertexField fields[DBC_MAX_VERTEX_FIELDS];
} DBCMeshLayout;

static size_t dbc_vertexStride(const DBCMeshLayout* layout) {
    size_t stride = 0;

    for(size_t i = 0; i < DBC_MAX_VERTEX_FIELDS; i++) {
        if (layout->fields[i] == DBC_VERTEX_NONE) {
            break;
        }

        size_t size = dbc_vertexFieldSize(layout->fields[i]);
        if (size == 0) { return 0; }

        stride += size;
    }

    return stride;
}

const char* dbc_shaderStageTypeName(DBCShaderStageType stageType);

typedef enum DBCMeshFlags {
    DBC_MESH_FLAG_NONE = 0,
    DBC_MESH_FLAG_NO_FLIP = 0x01,       // The vulkan renderer assumes it's an opengl model, and needs its normal/tangent/bitangent need flipped
} DBCMeshFlags;

typedef struct DBCMeshData {
    DBCMeshLayout layout;
    void* vertexData;
    uint32_t* indexData;
    size_t vertexCount;
    size_t indexCount;
    DBCMeshFlags flags;
} DBCMeshData;


// Is the vulkan topology +1
typedef enum DBCShaderInputTopology {
    DBC_SHADER_INPUT_TOPO_NONE                              = 0,
    DBC_SHADER_INPUT_TOPO_POINT_LIST                        = 1,
    DBC_SHADER_INPUT_TOPO_LINE_LIST                         = 2,
    DBC_SHADER_INPUT_TOPO_LINE_STRIP                        = 3,
    DBC_SHADER_INPUT_TOPO_TRIANGLE_LIST                     = 4,
    DBC_SHADER_INPUT_TOPO_TRIANGLE_STRIP                    = 5,
    DBC_SHADER_INPUT_TOPO_TRIANGLE_FAN                      = 6,
    DBC_SHADER_INPUT_TOPO_LINE_LIST_WITH_ADJACENCY          = 7,
    DBC_SHADER_INPUT_TOPO_LINE_STRIP_WITH_ADJACENCY         = 8,
    DBC_SHADER_INPUT_TOPO_TRIANGLE_LIST_WITH_ADJACENCY      = 9,
    DBC_SHADER_INPUT_TOPO_TRIANGLE_STRIP_WITH_ADJACENCY     = 10,
    DBC_SHADER_INPUT_TOPO_PATCH_LIST                        = 11,
} DBCShaderInputTopology;

typedef enum DBCShaderDepthFlags {
    DBC_SHADER_DEPTH_FLAGS_NONE                     = 0x00000000,
    DBC_SHADER_DEPTH_FLAGS_ENABLED                  = 0x00000001,
    DBC_SHADER_DEPTH_FLAGS_DISABLED                 = 0x00000002,
    DBC_SHADER_DEPTH_FLAGS_NO_WRITE                 = 0x00000004,
    DBC_SHADER_DEPTH_FLAGS_TEST_LESS                = 0x00000008,
    DBC_SHADER_DEPTH_FLAGS_TEST_GREATER             = 0x00000010,
    DBC_SHADER_DEPTH_FLAGS_TEST_EQUAL               = 0x00000020,
    DBC_SHADER_DEPTH_FLAGS_TEST_LESS_OR_EQUAL       = 0x00000040,
    DBC_SHADER_DEPTH_FLAGS_TEST_GREATER_OR_EQUAL    = 0x00000080,
    DBC_SHADER_DEPTH_FLAGS_TEST_NOT_EQUAL           = 0x00000100,
    DBC_SHADER_DEPTH_FLAGS_TEST_FALSE               = 0x00000200,
    DBC_SHADER_DEPTH_FLAGS_TEST_TRUE                = 0x00000400,
} DBCShaderDepthFlags;

typedef enum DBCShaderBlendFlags {
    DBC_SHADER_BLEND_FLAGS_NONE                     = 0x00000000,
    DBC_SHADER_BLEND_FLAGS_ENABLED                  = 0x00000001,
    DBC_SHADER_BLEND_FLAGS_DISABLED                 = 0x00000002,
    DBC_SHADER_BLEND_FLAGS_OP_ADD                   = 0x00000004,
    DBC_SHADER_BLEND_FLAGS_OP_SUB                   = 0x00000008,
    DBC_SHADER_BLEND_FLAGS_OP_SUB_REVERSE           = 0x00000010,
    DBC_SHADER_BLEND_FLAGS_OP_MIN                   = 0x00000020,
    DBC_SHADER_BLEND_FLAGS_OP_MAX                   = 0x00000040,
} DBCShaderBlendFlags;

// Is the vulkan blend factor +1
typedef enum DBCShaderBlendFactor {
    DBC_SHADER_BLEND_FACTOR_NONE                        = 0,
    DBC_SHADER_BLEND_FACTOR_ZERO                        = 1,
    DBC_SHADER_BLEND_FACTOR_ONE                         = 2,
    DBC_SHADER_BLEND_FACTOR_SRC_COLOR                   = 3,
    DBC_SHADER_BLEND_FACTOR_ONE_MINUS_SRC_COLOR         = 4,
    DBC_SHADER_BLEND_FACTOR_DST_COLOR                   = 5,
    DBC_SHADER_BLEND_FACTOR_ONE_MINUS_DST_COLOR         = 6,
    DBC_SHADER_BLEND_FACTOR_SRC_ALPHA                   = 7,
    DBC_SHADER_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA         = 8,
    DBC_SHADER_BLEND_FACTOR_DST_ALPHA                   = 9,
    DBC_SHADER_BLEND_FACTOR_ONE_MINUS_DST_ALPHA         = 10,
    DBC_SHADER_BLEND_FACTOR_CONSTANT_COLOR              = 11,
    DBC_SHADER_BLEND_FACTOR_ONE_MINUS_CONSTANT_COLOR    = 12,
    DBC_SHADER_BLEND_FACTOR_CONSTANT_ALPHA              = 13,
    DBC_SHADER_BLEND_FACTOR_ONE_MINUS_CONSTANT_ALPHA    = 14,
    DBC_SHADER_BLEND_FACTOR_SRC_ALPHA_SATURATE          = 15,
    DBC_SHADER_BLEND_FACTOR_SRC1_COLOR                  = 16,
    DBC_SHADER_BLEND_FACTOR_ONE_MINUS_SRC1_COLOR        = 17,
    DBC_SHADER_BLEND_FACTOR_SRC1_ALPHA                  = 18,
    DBC_SHADER_BLEND_FACTOR_ONE_MINUS_SRC1_ALPHA        = 19,
} DBCShaderBlendFactor;

typedef enum DBCShaderCullMode {
    DBC_SHADER_CULL_NONE    = 0,
    DBC_SHADER_CULL_OFF     = 1,
    DBC_SHADER_CULL_FRONT   = 2,
    DBC_SHADER_CULL_BACK    = 3,
} DBCShaderCullMode;

// Is the vulkan polygon mode +1
typedef enum DBCShaderRasterMode {
    DBC_SHADER_RASTER_NONE  = 0,
    DBC_SHADER_RASTER_FILL  = 1,
    DBC_SHADER_RASTER_LINE  = 2,
    DBC_SHADER_RASTER_POINT = 3,
} DBCShaderRasterMode;

typedef enum DBCShaderStencilFlags {
    DBC_STENCIL_FLAGS_NONE = 0x00
} DBCShaderStencilFlags;

typedef struct DBCShaderMetadata {
    DBCShaderInputTopology inputTopology;
    DBCShaderDepthFlags depthFlags;
    DBCShaderBlendFlags blendFlags;
    DBCShaderBlendFactor srcColor, srcAlpha, dstColor, dstAlpha;
    DBCShaderCullMode cullMode;
    DBCShaderRasterMode rasterMode;
    float lineWidth;
    DBCShaderStencilFlags stencilFlags;
} DBCShaderMetadata;

typedef enum DBCShaderLanguage {
   DBC_SHADER_LANG_NONE,
   DBC_SHADER_LANG_SPV,
   DBC_SHADER_LANG_GLSL,
   DBC_SHADER_LANG_HLSL,
   DBC_SHADER_LANG_SLANG,
} DBCShaderLanguage;

typedef struct DBCShaderStage {
    DBCShaderStageType type;
    DBCShaderLanguage language;

    union {
        strview text;

        struct {
            // The const here is in reference to the fact that the render backend must not alter the data,
            // however the cache layer can feel free to cast it to a non-const version as needed
            const void* data;
            size_t len;
        } binary;
    } as;
} DBCShaderStage;

typedef struct DBCImageData {
    void* data;
    uint8_t channels;
    uint8_t dimension;
    uint32_t width;
    uint32_t height;
    uint32_t depth;
    DBCImageLayout layout;
} DBCImageData;

typedef struct DBCShaderData {
    DBCShaderMetadata metadata; // Can leave empty to default things
    DBCShaderStage stages[DBC_MAX_SHADER_STAGES];
} DBCShaderData;

typedef struct DBCRenderSource {
    DBCRenderSystem* parent;
} DBCRenderSource;



















struct DBCRenderExtension;
typedef struct DBCRenderExtension DBCRenderExtension;


struct DBCRenderExtension {
    DBCRenderExtensionType type;
    void* next;
};

#define DBC_RENDEXT_NONE 0
#define DBC_RENDEXT_ASSET_TAG 1
#define DBC_RENDEXT_DEBUG_BOUNDING_BOX 2
#define DBC_RENDEXT_DEBUG_BASELINE 3
#define DBC_RENDEXT_BOUNDING_BOX 4
#define DBC_RENDEXT_LAYOUT_METRICS 5
#define DBC_RENDEXT_SHADER_LAYOUT 6

typedef struct DBCRenderExtAssetTag {
    DBCRenderExtensionType type;
    void* next;
    strview tag;
} DBCRenderExtAssetTag;

typedef struct DBCRenderExtDebugBoundingBox {
    DBCRenderExtensionType type;
    void* next;
    DBCColor color;
} DBCRenderExtDebugBoundingBox;

typedef struct DBCRenderExtDebugBaseline {
    DBCRenderExtensionType type;
    void* next;
    DBCColor color;
    float height;
} DBCRenderExtDebugBaseline;

typedef struct DBCRenderExtBoundingBox {
    DBCRenderExtensionType type;
    void* next;
    vec4 boundingBox;
} DBCRenderExtBoundingBox;

typedef struct DBCRenderExtLayoutMetrics {
    DBCRenderExtensionType type;
    void* next;
    float blockHeight;
    float blockWidth;
    float lineHeight;
    float lineSpacing;
    uint32_t lineCount;
} DBCRenderExtLayoutMetrics;



typedef struct DBCRenderCommand {
    DBCRenderCommandType type;
    void* extension;
} DBCRenderCommand;

#define DBC_CMD_ACK 0
#define DBC_CMD_QUERY_SUPPORTED 1
#define DBC_CMD_SHADER_CREATE 2
#define DBC_CMD_MESH_CREATE 3
#define DBC_CMD_MESH_DRAW 4
#define DBC_CMD_FRAME_BEGIN 5
#define DBC_CMD_FRAME_END 6
#define DBC_CMD_TEXTURE_CREATE 7
#define DBC_CMD_MATERIAL_CREATE 8
#define DBC_CMD_SHADER_DRAW 9
#define DBC_CMD_PROJECTION_SET 10
#define DBC_CMD_VIEW_SET 11
#define DBC_CMD_MESH_DRAW_TRANSFORM 12
#define DBC_CMD_UNIFORM_SET_INLINE 13
#define DBC_CMD_UNIFORM_SET 14
#define DBC_CMD_DRAW_SQUIRCLE 15
#define DBC_CMD_UI_DRAW 16
#define DBC_CMD_RENDER_PASS_BEGIN 17
#define DBC_CMD_RENDER_PASS_END 18
#define DBC_CMD_FETCH_WINDOW_RENDERSOURCE 19
#define DBC_CMD_DRAW_SQUARE 20
#define DBC_CMD_DRAW_CUBE 21
#define DBC_CMD_CREATE_FONT_FILE 22
#define DBC_CMD_DRAW_TEXT 23
#define DBC_CMD_QUERY_INFO 24
#define DBC_CMD_CREATE_TEXT 25
#define DBC_CMD_SET_TEXT 26
#define DBC_CMD_GET_TEXT 27
#define DBC_CMD_SET_SCISSOR 28
#define DBC_CMD_RESOURCE_DESTROY 29


typedef struct DBCCmdQuerySupported {
    DBCRenderCommandType type;
    void* extension;

    DBCRenderCommandType typeToCheck;

    bool supportedOut;
} DBCCmdQuerySupported;

typedef struct DBCCmdShaderCreate {
    DBCRenderCommandType type;
    void* extension;

    DBCShaderData data;

    DBCResource handleOut;
} DBCCmdShaderCreate;

typedef struct DBCCmdMeshCreate {
    DBCRenderCommandType type;
    void* extension;

    DBCMeshData data;

    DBCResource handleOut;
} DBCCmdMeshCreate;

typedef struct DBCCmdMeshDraw {
    DBCRenderCommandType type;
    void* extension;

    DBCResource material;
    DBCResource mesh;
} DBCCmdMeshDraw;

typedef struct DBCCmdMeshDrawTransform {
    DBCRenderCommandType type;
    void* extension;

    DBCResource material;
    DBCResource mesh;
    mat4 transform;
} DBCCmdMeshDrawTransform;


typedef struct DBCCmdTextureCreate {
    DBCRenderCommandType type;
    void* extension;

    DBCImageData data;

    DBCResource handleOut;
} DBCCmdTextureCreate;

typedef struct DBCCmdMaterialCreate {
    DBCRenderCommandType type;
    void* extension;

    DBCResource shader;
    DBCResource textures[DBC_MAX_MATERIAL_TEXTURES];
    size_t textureCount;

    DBCResource handleOut;
} DBCCmdMaterialCreate;

typedef struct DBCCmdShaderDraw {
    DBCRenderCommandType type;
    void* extension;

    uint32_t vertexCount;
    DBCResource material;
} DBCCmdShaderDraw;

typedef enum DBCRenderProjectionType {
    DBC_RENDER_PROJECTION_NONE,
    DBC_RENDER_PROJECTION_PERSPECTIVE,
    DBC_RENDER_PROJECTION_ORTHO,
    DBC_RENDER_PROJECTION_CUSTOM
} DBCRenderProjectionType;

typedef struct DBCCmdSetProjection {
    DBCRenderCommandType type;
    void* extension;

    DBCRenderProjectionType projectionType;
    mat4 transform;
} DBCCmdSetProjection;

typedef struct DBCCmdSetView {
    DBCRenderCommandType type;
    void* extension;

    mat4 transform;
} DBCCmdSetView;

typedef struct DBCCmdUniformSetInline {
    DBCRenderCommandType type;
    void* extension;

    uint32_t material;
    strview uniformName;
    size_t dataLen;
    char data[];
} DBCCmdUniformSetInline;

typedef struct DBCCmdUniformSet {
    DBCRenderCommandType type;
    void* extension;

    DBCResource material;
    size_t dataLen;
    void* data;
    strview uniformName;
} DBCCmdUniformSet;

typedef struct DBCCmdDrawSquircle {
    DBCRenderCommandType type;
    void* extension;

    mat4 transform;
    float rounding;
    vec4 color;
    DBCResource texture;
} DBCCmdDrawSquircle;

typedef struct DBCCmdRenderPassBegin {
    DBCRenderCommandType type;
    void* extension;

    DBCRenderSourceAttachments drawTo;
    DBCRenderSourceAttachments clear;
} DBCCmdRenderPassBegin;

typedef struct DBCCmdFetchWindowRenderSource {
    DBCRenderCommandType type;
    void* extension;

    DBCWindow* window;
    DBCRenderSource* renderSource;
} DBCCmdFetchWindowRenderSource;

typedef struct DBCCmdDrawSquare {
    DBCRenderCommandType type;
    void* extension;

    float x, y, w, h;
    DBCColor color;
} DBCCmdDrawSquare;

typedef struct DBCCmdDrawCube {
    DBCRenderCommandType type;
    void* extension;

    mat4 transform;
    DBCColor color;
} DBCCmdDrawCube;

typedef struct DBCCmdCreateFontFile {
    DBCRenderCommandType type;
    void* extension;

    strview path;

    DBCResource handleOut;
} DBCCmdCreateFontFile;

typedef struct DBCCmdCreateText {
    DBCRenderCommandType type;
    void* extension;

    DBCResource textOut;
} DBCCmdCreateText;

typedef struct DBCCmdSetText {
    DBCRenderCommandType type;
    void* extension;

    DBCResource text;
    strview contents;
} DBCCmdSetText;

typedef struct DBCCmdGetText {
    DBCRenderCommandType type;
    void* extension;

    DBCResource text;

    strview textOut;
} DBCCmdGetText;

typedef struct DBCCmdDrawText {
    DBCRenderCommandType type;
    void* extension;

    DBCResource text;
    DBCResource font;

    vec2 pos;
    float scale;
    DBCColor color;
} DBCCmdDrawText;

typedef struct DBCCmdQueryInfo {
    DBCRenderCommand type;
    void* extension;

    DBCRenderAPI api;

    struct {
        size_t deviceID;
        strview deviceName;
        size_t vram;
    } vulkan;
} DBCCmdQueryInfo;

typedef struct DBCCmdSetScissor {
    DBCRenderCommandType type;
    void* extension;

    vec4 rect; // x, y, w, h
} DBCCmdSetScissor;

typedef struct DBCCmdResourceDestroy {
    DBCRenderCommandType type;
    void* extension;

    DBCResource resource;
} DBCCmdResourceDestroy;


#define DBC_RENDERAPI_DONTCARE 0
#define DBC_RENDERAPI_VULKAN 1
#define DBC_RENDERAPI_OPENGL 2
#define DBC_RENDERAPI_GLES 3
#define DBC_RENDERAPI_DX11 4
#define DBC_RENDERAPI_DX12 5
#define DBC_RENDERAPI_METAL 6

#define DBC_RENDERTARGET_TYPE_NONE 0
#define DBC_RENDERTARGET_TYPE_WINDOW 1
#define DBC_RENDERTARGET_TYPE_MEMBUF 2


typedef struct {
    bool active;
    bool dynamicSize;
    size_t width, height;
    DBCRenderSourceAttachments attachments;
    uint32_t frameBufferCount;
    bool allowAlpha;
    float depth;
} DBCRenderSourceData;

typedef struct {
    void* data;
    size_t width, height;
    uint32_t bpp;
} DBCMemFramebuffer;

typedef struct {
    bool active;
    uint32_t type;
    uint32_t sourceID;

    union {
        DBCWindow* window;
        DBCMemFramebuffer membuf;
    } as;
} DBCRenderTargetData;

#define DBC_RENDERER_MAX_TARGETS 32
#define DBC_RENDERER_MAX_SOURCES 32
#define DBC_RENDERER_MAX_APPNAME 32

struct DBCRenderBuilder;
typedef struct DBCRenderBuilder DBCRenderBuilder;

struct DBCRenderBuilder {
    char appName[DBC_RENDERER_MAX_APPNAME];
    DBCRenderAPI api;
    bool displayErrorPopups;
    DBCAllocator* allocator;

    DBCRenderSourceData renderSources[DBC_RENDERER_MAX_SOURCES];
    DBCRenderTargetData renderTargets[DBC_RENDERER_MAX_TARGETS];
    size_t renderSourceCount;
    size_t renderTargetCount;

    struct {
        // A DBCVkAllocator* for custom GPU allocation support
        void* gpuAllocator;

        strview deviceName; // If set, will only use this - entirely bypasses all other restrictions
        bool requireDiscrete; // If set, only discrete gpus will be used or passed to be scored

        // If set, (DBCVkSystem*, builder*, DBCVkPhysicalDeviceInfo*) will be called to get score
        // Ony devices considered eligible will be passed to be scored, and only devices
        // with a positive score will be considered for use
        void (*scoringCallback)(void* system, DBCRenderBuilder* builder, void* info);
    } vulkan;
};

/** Set the application's name. What the backend does with this is up to it.
 * 
 * @param builder The builder
 * @param name The name of the application
 * @return ERR_SUCCESS - on success
 * @return ERR_INSUFFICIENT_SPACE - if the name is longer than DBC_RENDERER_MAX_APPNAME
 * @return ERR_ILLEGAL_PARAMS - if either pointer is NULL
 */
ErrorCode dbc_renderBuilderSetName(DBCRenderBuilder* builder, const char* name);

/** Set the API to use. If not specified, it will attempt to use Vulkan,
 * then fall back to GL if it can't.
 * 
 * @param build The builder
 * @param api  The api to use
 * @return ERR_SUCCESS - on success
 * @return ERR_ILLEGAL_PARAMS - if the builder is NULL, or the api is not a known constant
 */
ErrorCode dbc_renderBuilderSetAPI(DBCRenderBuilder* builder, DBCRenderAPI api);
ErrorCode dbc_renderBuilderSetAllocator(DBCRenderBuilder* builder, DBCAllocator* allocator);

void dbc_renderBuilderSetVulkaRequireDiscreteGPU(DBCRenderBuilder* builder, bool required);
void dbc_renderBuilderSetVulkanDeviceName(DBCRenderBuilder* builder, strview name);
void dbc_renderBuilderSetVulkanDeviceAuto(DBCRenderBuilder* builder);


DBCOptPointer dbc_renderBuilderCreateRenderSource(DBCRenderBuilder* builder, DBCRenderSourceAttachments attachments);
DBCOptPointer dbc_renderBuilderCreateTargetFromWindow(DBCRenderBuilder* builder, DBCWindow* window);
DBCOptPointer dbc_renderBuilderCreateTargetFromMemory(DBCRenderBuilder* builder, void* buffer, size_t width, size_t height, uint32_t bytesPerPixel);
ErrorCode dbc_renderBuilderBindTargetToFramebuffer(DBCRenderBuilder* builder, void* framebuffer, void* renderTarget);



typedef struct DBCRenderSystemVtable {
    ErrorCode (*init)(DBCRenderSystem* self, DBCRenderBuilder* builder);
    void (*deinit)(DBCRenderSystem* self);
    ErrorCode (*submit)(DBCRenderSystem* self, DBCRenderSource* src, DBCRenderCommand* command);
    ErrorCode (*winResize)(DBCRenderSystem* self, DBCWindow* window);
} DBCRenderSystemVtable;

struct DBCRenderSystem {
    DBCRenderAPI api;
    DBCAllocator* allocator;
    DBCRenderSystemVtable vtable;
};

typedef struct DBCOptRenderSystem {
    bool valid;
    ErrorCode code;
    DBCRenderSystem* system;
} DBCOptRenderSystem;

DBCOptRenderSystem dbc_renderBuilderBuild(DBCRenderBuilder* builder);
void dbc_renderSystemDestroy(DBCRenderSystem* system);

static inline ErrorCode dbc_renderSystemSubmit(DBCRenderSystem* system, DBCRenderSource* src, void* command) {
    PARAM_CHECK(system && command, DBC_ERROR("Invalid render system/command pair for submission"); return ERR_ILLEGAL_PARAMS; );
    return system->vtable.submit(system, src, (DBCRenderCommand*)command);
}


CPPEND

#endif //DBC_RENDER_H