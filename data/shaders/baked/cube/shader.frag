#version 450

layout(location = 0) in vec4 fragColor;
layout(location = 1) in vec3 normal;

layout(location = 0) out vec4 outColor;

vec3 lightDir = vec3(1.0, 1.0, -1.0);
float ambient = 0.05;

void main() {
    float intensity = (dot(normal, lightDir) + 1.0) / 2.0;
    intensity += ambient;

    outColor = fragColor * vec4(intensity, intensity, intensity, 1.0);
}
