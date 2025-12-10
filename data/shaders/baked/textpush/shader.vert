#version 450
// @dbc DEPTH_WRITE=FALSE
// @dbc DEPTH_TEST=FALSE
// @dbc TOPOLOGY=TRIANGLE_STRIP

layout(location = 0) out vec4 fragColor;
layout(location = 1) out vec2 texCoord;

layout(set = 1, binding = 0) uniform Pass {
	uint attachmentFlags;
	uint drawingTo;
	mat4 view;
	mat4 projection;
	mat4 screenspace;
	vec3 resolution;
} pass;

layout(push_constant) uniform Object {
    vec4 color; // r, g, b, a
    vec4 screenExtent; // x, y, w, h screenspace
    vec4 texExtent; // x, y, w, h texturespace
    uvec4 texFlags;
} object;

void main() {
    vec4 coordinates = object.screenExtent;
    vec4 letterCoords = object.texExtent;

    vec2 positions[4] = vec2[](
        vec2(coordinates.x, coordinates.y), // top-left
        vec2(coordinates.x + coordinates.z, coordinates.y), // top-right
        vec2(coordinates.x, coordinates.y + coordinates.w), // bottom-left
        vec2(coordinates.x + coordinates.z, coordinates.y + coordinates.w)  // bottom-right
    );

    vec2 texCoords[4] = vec2[](
        vec2(letterCoords.x, letterCoords.y),                    // top-left
        vec2(letterCoords.x + letterCoords.z, letterCoords.y),   // top-right
        vec2(letterCoords.x, letterCoords.y + letterCoords.w),   // bottom-left
        vec2(letterCoords.x + letterCoords.z, letterCoords.y + letterCoords.w)  // bottom-right
    );


    vec2 pos = positions[gl_VertexIndex];
    vec4 finalPos = pass.screenspace * vec4(pos, 1.0, 1.0);

    texCoord = texCoords[gl_VertexIndex];
    fragColor = object.color;
    gl_Position = finalPos;
}
