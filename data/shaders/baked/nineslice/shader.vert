#version 450
// @dbc DEPTH_WRITE=FALSE
// @dbc DEPTH_TEST=FALSE
// @dbc TOPOLOGY=TRIANGLE_STRIP

layout(location = 0) out vec4 fragColor;
layout(location = 1) out vec2 texCoord;
layout(location = 2) out vec2 fragPos;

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
    vec4 screenExtent; // x, y, w, h
    vec4 texSliceParams;     // left, right, top, bottom borders (in texture space 0-1)
    vec4 coordSliceParams;   // left, right, top, bottom borders (in screen space pixels)
} object;

void main() {
    vec4 coordinates = object.screenExtent;

    vec2 positions[4] = vec2[](
        vec2(coordinates.x, coordinates.y), // top-left
        vec2(coordinates.x + coordinates.z, coordinates.y), // top-right
        vec2(coordinates.x, coordinates.y + coordinates.w), // bottom-left
        vec2(coordinates.x + coordinates.z, coordinates.y + coordinates.w)  // bottom-right
    );

    vec2 texCoords[4] = vec2[](
        vec2(0.0, 0.0),  // top-left
        vec2(1.0, 0.0),  // top-right
        vec2(0.0, 1.0),  // bottom-left
        vec2(1.0, 1.0)   // bottom-right
    );

    vec2 pos = positions[gl_VertexIndex];

    vec4 finalPos = pass.screenspace * vec4(pos, 1.0, 1.0);
    gl_Position = finalPos;

    texCoord = texCoords[gl_VertexIndex];
    fragColor = object.color;
    fragPos = vec2(pos.x - coordinates.x, pos.y - coordinates.y);
}