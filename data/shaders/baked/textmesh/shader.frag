#version 450

layout(location = 0) in vec2 letterTex;
layout(location = 1) in vec4 letterColor;

layout(set = 2, binding = 1) uniform sampler2D texture0;

layout(location = 0) out vec4 outColor;

layout(push_constant) uniform Mesh {
    mat4 transform;
    vec4 color;
    uvec4 texFlags;
} mesh;

void main() {
    if ((mesh.texFlags.x & 1) == 0) {
        outColor = vec4(1.0, 0.0, 0.0, 1.0);
    }
    else {
        vec4 texCol = texture(texture0, letterTex);
        outColor = vec4(1.0, 1.0, 1.0, texCol.r) * letterColor;
    }
}
