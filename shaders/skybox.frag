#version 450

layout(location = 0) in vec3 dir;
layout(location = 0) out vec4 outColor;

// Procedural gradient sky (no external cubemap asset required).
void main() {
    vec3 d = normalize(dir);
    float t = clamp(d.y * 0.5 + 0.5, 0.0, 1.0);

    vec3 horizon = vec3(0.75, 0.80, 0.90);
    vec3 zenith  = vec3(0.15, 0.35, 0.70);
    vec3 ground  = vec3(0.22, 0.20, 0.18);

    vec3 sky = mix(horizon, zenith, smoothstep(0.0, 1.0, t));
    vec3 col = d.y < 0.0 ? mix(horizon, ground, clamp(-d.y * 2.0, 0.0, 1.0)) : sky;
    outColor = vec4(col, 1.0);
}
