#version 450
// -----------------------------------------------------------------------------
// mesh.frag - fragment stage for imported MeshModel objects.
// Reconstructs a flat face normal from the screen-space derivatives of the
// world position, then applies simple two-sided directional + ambient lighting
// so imported models read as solid geometry instead of flat silhouettes.
// -----------------------------------------------------------------------------

layout(set = 1, binding = 0) uniform sampler2D texSampler;

layout(location = 0) in vec3 fragColor;
layout(location = 1) in vec2 fragUV;
layout(location = 2) in vec3 fragWorldPos;

layout(location = 0) out vec4 outColor;

const vec3  kLightDir = normalize(vec3(0.45, 1.0, 0.35));
const float kAmbient  = 0.35;

void main() {
    vec3 normal = normalize(cross(dFdx(fragWorldPos), dFdy(fragWorldPos)));
    // Two-sided: imported meshes have inconsistent winding.
    float diffuse = abs(dot(normal, kLightDir));
    float lighting = kAmbient + (1.0 - kAmbient) * diffuse;

    vec3 albedo = texture(texSampler, fragUV).rgb * fragColor;
    outColor = vec4(albedo * lighting, 1.0);
}
