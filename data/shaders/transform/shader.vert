#version 450

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inColor;

layout(set = 0, binding = 0) uniform Global {
    float time;
    float delta;
    uint frame;
} global;

layout(set = 1, binding = 0) uniform Pass {
	uint attachmentFlags;
	uint drawingTo;
	mat4 view;
	mat4 projection;
	mat4 screenspace;
	vec3 resolution;
} pass;

layout(set = 2, binding = 0) uniform Material {
    mat4 model;
    mat4 view;
    mat4 projection;
} ubo;


layout(location = 0) out vec3 fragColor;

layout(push_constant) uniform Object {
    mat4 transform;
} object;

void main() {
    vec4 pos = object.transform * vec4(inPosition, 1.0);
    //vec4 pos = ubo.projection * ubo.view * ubo.model * vec4(inPosition, 1.0);
    //pos.x += sin(global.time) / 2.0;
    //pos.x += global.time / 4.0;

    // If the depth values are invalid, clamp them, and render a sorta pink
    // to indicate the problem
    
    if (pos.z < 0.0 || pos.z > pos.w) {
        fragColor = vec3(1.0f, 0.25f, 0.25f);
    }
    else {
        fragColor = inColor;
    }

    if (pos.z < 0.0) {
        pos.z = 0.0;
    }
    else if (pos.z > pos.w) {
        pos.z = pos.w;
    }

    gl_Position = pos;
}