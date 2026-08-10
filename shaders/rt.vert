#version 450

layout(location = 0) out vec2 outNDC;

// Fullscreen triangle: covers the screen with 3 vertices, no vertex buffer.
void main() {
    vec2 p = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2);
    gl_Position = vec4(p * 2.0 - 1.0, 0.0, 1.0);
    outNDC = p * 2.0 - 1.0;
}
