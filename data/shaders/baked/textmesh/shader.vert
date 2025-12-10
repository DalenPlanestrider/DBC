#version 450
// @dbc DEPTH_WRITE=FALSE
// @dbc DEPTH_TEST=FALSE
// @dbc TOPOLOGY=TRIANGLE_LIST

layout(location = 0) in vec2 inPos;
layout(location = 1) in vec2 inTex;
layout(location = 2) in vec4 inColor;

layout(location = 0) out vec2 letterTex;
layout(location = 1) out vec4 letterColor;

layout(set = 1, binding = 0) uniform Pass {
	uint attachmentFlags;
	uint drawingTo;
	mat4 view;
	mat4 projection;
	mat4 screenspace;
	vec3 resolution;
} pass;

layout(push_constant) uniform Mesh {
    mat4 transform;
    vec4 color;
    uvec4 texFlags;
} mesh;

void main() {
    gl_Position = pass.screenspace * mesh.transform * vec4(inPos, 0.0, 1.0);
    letterTex = inTex;
    letterColor = mesh.color * inColor;
}
