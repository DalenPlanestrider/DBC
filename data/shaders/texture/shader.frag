#version 450

layout(location = 0) in vec2 texCoord;
layout(location = 0) out vec4 outColor;

layout(set = 2, binding = 0) uniform Material {
    vec3 color;
} material;

layout(set = 2, binding = 1) uniform uvec4 textureFlags;
layout(set = 2, binding = 2) uniform sampler2D textures[8];

void main() {
    vec4 combinedTextureColor = vec4(1.0f);

    for(int i = 0; i < 8; i++) {
        if ((textureFlags.x & (1u << i)) != 0u) {
            combinedTextureColor *= texture(textures[i], texCoord);
        }
    }

    outColor = material.color * combinedTextureColor;
}
