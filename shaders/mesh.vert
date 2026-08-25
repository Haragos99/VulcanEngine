#version 450
// -----------------------------------------------------------------------------
// mesh.vert - vertex stage for imported MeshModel objects.
// Shares the scene pipeline layout (camera set 0 + texture set 1 + push
// constants) but also forwards the world position so the fragment stage can
// derive a normal: .obj files are imported without per-vertex normals.
// -----------------------------------------------------------------------------

layout(set = 0, binding = 0) uniform UniformBufferObject {
    mat4 view;
    mat4 proj;
} ubo;

layout(push_constant) uniform PushConstants {
    mat4 model;
    vec4 color;
} push;

layout(location = 0) in vec3 inPos;
layout(location = 1) in vec3 inColor;
layout(location = 2) in vec2 inUV;

layout(location = 0) out vec3 fragColor;
layout(location = 1) out vec2 fragUV;
layout(location = 2) out vec3 fragWorldPos;

void main() {
    vec4 world = push.model * vec4(inPos, 1.0);
    fragWorldPos = world.xyz;
    fragColor = inColor * push.color.rgb;
    fragUV = inUV;
    gl_Position = ubo.proj * ubo.view * world;
}
