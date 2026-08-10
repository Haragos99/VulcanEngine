#version 450

// Per-frame camera data (shared with the scene shader).
layout(set = 0, binding = 0) uniform UniformBufferObject {
    mat4 view;
    mat4 proj;
} ubo;

layout(location = 0) in vec3 inPos;
layout(location = 1) in vec3 inColor;
layout(location = 2) in vec2 inUV;

layout(location = 0) out vec3 dir;

void main() {
    dir = inPos;                       // cube corner direction
    mat4 rotView = mat4(mat3(ubo.view)); // strip translation so the sky is infinite
    vec4 pos = ubo.proj * rotView * vec4(inPos, 1.0);
    gl_Position = pos.xyww;            // force depth = 1 (far plane)
}
