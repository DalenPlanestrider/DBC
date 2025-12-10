#version 450

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec2 inTexcoord;

layout(location = 0) out texCoord;

void main() {
    gl_Position = inPosition;
    texCoord = inTexcoord;
}