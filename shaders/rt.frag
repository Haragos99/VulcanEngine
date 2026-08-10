#version 450

layout(location = 0) in vec2 inNDC;
layout(location = 0) out vec4 outColor;

layout(binding = 0) uniform RaytraceUBO {
    mat4 invViewProj;
    vec4 camPos;
    vec4 spheres[16]; // xyz = center, w = radius
    int  count;
} u;

struct Hit { float t; vec3 pos; vec3 n; int mat; };

Hit intersectSphere(vec3 ro, vec3 rd, Hit best, vec3 c, float r) {
    vec3 oc = ro - c;
    float b  = dot(oc, rd);
    float cc = dot(oc, oc) - r * r;
    float disc = b * b - cc;
    if (disc >= 0.0) {
        disc = sqrt(disc);
        float t0 = -b - disc;
        float t1 = -b + disc;
        float t = 1e30;
        if (t0 > 0.001) t = t0; else if (t1 > 0.001) t = t1;
        if (t < best.t) {
            best.t = t; best.pos = ro + rd * t;
            best.n = normalize(best.pos - c); best.mat = 0;
        }
    }
    return best;
}

Hit intersectPlane(vec3 ro, vec3 rd, Hit best) {
    vec3 n = vec3(0.0, 1.0, 0.0); // ground plane at y = 0
    float denom = dot(rd, n);
    if (abs(denom) > 1e-4) {
        float t = -dot(ro, n) / denom;
        if (t > 0.001 && t < best.t) {
            best.t = t; best.pos = ro + rd * t; best.n = n; best.mat = 1;
        }
    }
    return best;
}

Hit firstIntersect(vec3 ro, vec3 rd) {
    Hit best; best.t = 1e30; best.pos = vec3(0.0); best.n = vec3(0.0); best.mat = -1;
    best = intersectPlane(ro, rd, best);
    for (int i = 0; i < u.count; ++i)
        best = intersectSphere(ro, rd, best, u.spheres[i].xyz, u.spheres[i].w);
    if (dot(rd, best.n) > 0.0) best.n = -best.n;
    return best;
}

void main() {
    vec4 nearP = u.invViewProj * vec4(inNDC, 0.0, 1.0);
    vec4 farP  = u.invViewProj * vec4(inNDC, 1.0, 1.0);
    vec3 ro = u.camPos.xyz;
    vec3 rd = normalize(farP.xyz / farP.w - nearP.xyz / nearP.w);

    Hit h = firstIntersect(ro, rd);
    if (h.mat < 0) {
        float t = clamp(rd.y * 0.5 + 0.5, 0.0, 1.0);
        outColor = vec4(mix(vec3(0.75, 0.8, 0.9), vec3(0.15, 0.35, 0.7), t), 1.0);
        return;
    }

    vec3 lightDir = normalize(vec3(0.5, 1.0, 0.3));
    vec3 base = h.mat == 1 ? vec3(0.5) : vec3(1.0, 0.6, 0.4);
    if (h.mat == 1) {
        float c = mod(floor(h.pos.x) + floor(h.pos.z), 2.0);
        base *= (c == 0.0) ? 0.7 : 1.0;
    }
    float diff = max(dot(h.n, lightDir), 0.0);
    vec3 hdir  = normalize(-rd + lightDir);
    float spec = pow(max(dot(h.n, hdir), 0.0), 40.0);
    vec3 col = base * (0.3 + 0.7 * diff) + vec3(spec);
    outColor = vec4(col, 1.0);
}
