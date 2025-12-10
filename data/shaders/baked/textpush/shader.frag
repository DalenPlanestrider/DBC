#version 450

layout(location = 0) in vec4 fragColor;
layout(location = 1) in vec2 texCoord;

layout(set = 2, binding = 1) uniform sampler2D texture0;

layout(location = 0) out vec4 outColor;

layout(push_constant) uniform Object {
    vec4 screenExtent; // x, y, w, h screenspace
    vec4 color; // r, g, b, a
    vec4 texExtent; // x, y, w, h texturespace
    uvec4 texFlags;
} object;

void main() {
    if ((object.texFlags.x & 1) == 0) {
        outColor = vec4(1.0, 0.0, 0.0, 1.0);
    }
    else {
        vec4 texcol = texture(texture0, texCoord);
        outColor = vec4(1.0, 1.0, 1.0, texcol.r) * fragColor;
    }
}