#version 460

layout(location = 0) in vec2 texCoord;

layout(binding = 0) uniform UniformBufferObject {
    mat4 dbc_transform;
    vec4 dbc_uicolor;
    vec2 dbc_uidimension;
    bool dbc_uitexPresent;
    float dbc_uirounding;
} ubo;

layout(binding = 1) uniform texture2D dbc_uitexture;
layout(binding = 2) uniform sampler dbc_sampler;

layout(location = 0) out vec4 outColor;

void main() {
    // Normalize coordinates to [-1, 1] range, accounting for aspect ratio
    vec2 normalizedCoord = (texCoord - 0.5) * 2.0;
    normalizedCoord *= ubo.dbc_uidimension;  // Scale by dimensions
    normalizedCoord /= max(ubo.dbc_uidimension.x, ubo.dbc_uidimension.y);  // Normalize to largest dimension

    // Calculate distance from center, accounting for aspect ratio
    vec2 q = abs(normalizedCoord);
    vec2 r = vec2(1.0, ubo.dbc_uidimension.y / ubo.dbc_uidimension.x);

    // Interpolate between rectangle and ellipse
    float dist = mix(
        max(q.x / r.x, q.y / r.y),  // Rectangle distance
        length(q / r),              // Ellipse distance
        ubo.dbc_uirounding
    );

    // Smoothstep for anti-aliasing
    float alpha = 1.0 - smoothstep(0.99, 1.01, dist);

    vec4 baseColor;

    if (ubo.dbc_uitexPresent) {
        baseColor = texture(sampler2D(dbc_uitexture, dbc_sampler), texCoord) * ubo.dbc_uicolor;
    }
    else {
        baseColor = ubo.dbc_uicolor;
    }

    outColor = vec4(baseColor.rgb, baseColor.a * alpha);
}
