#version 460

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec2 inTexCoord;

layout(binding = 0) uniform UniformBufferObject {
    mat4 dbc_transform;
    vec4 dbc_uicolor;
    vec2 dbc_uidimension;
    bool dbc_uitexPresent;
    float dbc_uirounding;
} ubo;

layout(binding = 1) uniform texture2D dbc_uitexture;
layout(binding = 2) uniform sampler dbc_sampler;

layout(location = 0) out vec2 texCoord;

void main() {
    gl_Position = ubo.dbc_transform * vec4(inPosition, 1.0f);
    texCoord = inTexCoord;
}