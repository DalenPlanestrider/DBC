#version 450

layout(location = 0) out vec4 fragColor;
layout(location = 1) out vec3 normal;

layout(set = 1, binding = 0) uniform Pass {
	uint attachmentFlags;
	uint drawingTo;
	mat4 view;
	mat4 projection;
	mat4 screenspace;
	vec3 resolution;
} pass;

layout(push_constant) uniform Object {
    mat4 mesh;
    vec4 color;
} object;



vec3 vertices[8] = vec3[](
    vec3(-1.0, -1.0,  1.0),  // front bottom left
    vec3( 1.0, -1.0,  1.0),  // front bottom right
    vec3( 1.0,  1.0,  1.0),  // front top right
    vec3(-1.0,  1.0,  1.0),  // front top left
    vec3(-1.0, -1.0, -1.0),  // back bottom left
    vec3( 1.0, -1.0, -1.0),  // back bottom right
    vec3( 1.0,  1.0, -1.0),  // back top right
    vec3(-1.0,  1.0, -1.0)   // back top left
);

int indices[36] = int[](
    // Front face
    0, 1, 2, 2, 3, 0,
    // Right face
    1, 5, 6, 6, 2, 1,
    // Back face
    5, 4, 7, 7, 6, 5,
    // Left face
    4, 0, 3, 3, 7, 4,
    // Top face
    3, 2, 6, 6, 7, 3,
    // Bottom face
    4, 5, 1, 1, 0, 4
);

vec3 normals[6] = vec3[](
    vec3( 0.0,  0.0,  1.0),  // front
    vec3( 1.0,  0.0,  0.0),  // right
    vec3( 0.0,  0.0, -1.0),  // back
    vec3(-1.0,  0.0,  0.0),  // left
    vec3( 0.0,  1.0,  0.0),  // top
    vec3( 0.0, -1.0,  0.0)   // bottom
);

void main() {
    vec4 pos = vec4(vertices[indices[gl_VertexIndex]], 1.0);

    // Note that multiplying by the model matrix directly will give weird
    // lighting for non-uniform scaling or shearing. If that needs to be
    // accurate, instead use transpose(inverse(mat3(model)))
    normal = normalize(mat3(object.mesh) * normals[gl_VertexIndex / 6]);

    mat4 transform = pass.projection * pass.view * object.mesh;

    gl_Position = transform * pos;
    fragColor = object.color;
}
