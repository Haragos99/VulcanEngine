#include "Graphics.hpp"

#include <cmath>
#include <cstdint>
#include <fstream>
#include <sstream>
#include <iostream>
#include <string>
#include <unordered_map>
#include <limits>
#include <algorithm>

// ============================================================================
//  Primitive builders
// ============================================================================
namespace {
void addQuad(MeshData& m, vmath::vec3 a, vmath::vec3 b, vmath::vec3 c, vmath::vec3 d) {
    uint32_t base = static_cast<uint32_t>(m.vertices.size());
    vmath::vec3 white(1.0f, 1.0f, 1.0f);
    m.vertices.push_back({a, white, {0.0f, 0.0f}});
    m.vertices.push_back({b, white, {1.0f, 0.0f}});
    m.vertices.push_back({c, white, {1.0f, 1.0f}});
    m.vertices.push_back({d, white, {0.0f, 1.0f}});
    m.indices.insert(m.indices.end(), {base, base + 1, base + 2, base + 2, base + 3, base});
}

// Split "v/vt/vn", "v//vn", "v/vt" or "v"; returns 1-based indices (0 = absent).
void parseFaceVertex(const std::string& token, int& v, int& vt, int& vn) {
    v = vt = vn = 0;
    size_t s1 = token.find('/');
    if (s1 == std::string::npos) { v = std::stoi(token); return; }
    size_t s2 = token.find('/', s1 + 1);
    v = std::stoi(token.substr(0, s1));
    if (s2 == std::string::npos) {
        vt = std::stoi(token.substr(s1 + 1));
    } else {
        if (s2 > s1 + 1) vt = std::stoi(token.substr(s1 + 1, s2 - s1 - 1));
        vn = std::stoi(token.substr(s2 + 1));
    }
}

int resolveIndex(int idx, size_t count) {
    return idx > 0 ? idx - 1 : static_cast<int>(count) + idx;
}
} // namespace

MeshData geometry::createCube() {
    MeshData m;
    vmath::vec3 p000(-0.5f, -0.5f, -0.5f), p100(0.5f, -0.5f, -0.5f);
    vmath::vec3 p110(0.5f, 0.5f, -0.5f),   p010(-0.5f, 0.5f, -0.5f);
    vmath::vec3 p001(-0.5f, -0.5f, 0.5f),  p101(0.5f, -0.5f, 0.5f);
    vmath::vec3 p111(0.5f, 0.5f, 0.5f),    p011(-0.5f, 0.5f, 0.5f);
    addQuad(m, p001, p101, p111, p011); // front  (+z)
    addQuad(m, p100, p000, p010, p110); // back   (-z)
    addQuad(m, p000, p001, p011, p010); // left   (-x)
    addQuad(m, p101, p100, p110, p111); // right  (+x)
    addQuad(m, p011, p111, p110, p010); // top    (+y)
    addQuad(m, p000, p100, p101, p001); // bottom (-y)
    return m;
}

MeshData geometry::createPlane(float size) {
    MeshData m;
    float h = size * 0.5f;
    uint32_t base = 0;
    vmath::vec3 white(1.0f, 1.0f, 1.0f);
    float t = size / 2.0f;
    m.vertices.push_back({{-h, 0.0f, -h}, white, {0.0f, 0.0f}});
    m.vertices.push_back({{ h, 0.0f, -h}, white, {t,    0.0f}});
    m.vertices.push_back({{ h, 0.0f,  h}, white, {t,    t}});
    m.vertices.push_back({{-h, 0.0f,  h}, white, {0.0f, t}});
    m.indices = {base, base + 1, base + 2, base + 2, base + 3, base};
    return m;
}

MeshData geometry::createSphere(uint32_t segments, uint32_t rings) {
    MeshData m;
    const float PI      = 3.14159265358979323846f;
    const float radius  = 0.5f;
    const vmath::vec3 white(1.0f, 1.0f, 1.0f);

    for (uint32_t r = 0; r <= rings; ++r) {
        float v   = static_cast<float>(r) / static_cast<float>(rings);
        float phi = v * PI;
        float sinPhi = std::sin(phi);
        float cosPhi = std::cos(phi);
        for (uint32_t s = 0; s <= segments; ++s) {
            float u     = static_cast<float>(s) / static_cast<float>(segments);
            float theta = u * PI * 2.0f;
            float x = sinPhi * std::cos(theta);
            float y = cosPhi;
            float z = sinPhi * std::sin(theta);
            m.vertices.push_back({{x * radius, y * radius, z * radius}, white, {u, v}});
        }
    }

    const uint32_t rowSize = segments + 1;
    for (uint32_t r = 0; r < rings; ++r) {
        for (uint32_t s = 0; s < segments; ++s) {
            uint32_t i0 = r * rowSize + s;
            uint32_t i1 = i0 + 1;
            uint32_t i2 = i0 + rowSize;
            uint32_t i3 = i2 + 1;
            m.indices.insert(m.indices.end(), {i0, i2, i1, i1, i2, i3});
        }
    }
    return m;
}

// ============================================================================
//  Wavefront .obj loader (positions + texcoords; normals ignored).
// ============================================================================
MeshData geometry::loadOBJ(const std::string& path) {
    MeshData mesh;
    std::ifstream in(path);
    if (!in.is_open()) {
        std::cerr << "[OBJ] Failed to open: " << path << std::endl;
        return mesh;
    }

    std::vector<vmath::vec3> positions;
    std::vector<vmath::vec2> texcoords;

    struct KeyHash {
        size_t operator()(const uint64_t& k) const { return std::hash<uint64_t>()(k); }
    };
    std::unordered_map<uint64_t, uint32_t> uniqueVertices;
    const vmath::vec3 white(1.0f, 1.0f, 1.0f);

    std::string line;
    while (std::getline(in, line)) {
        size_t p = line.find_first_not_of(" \t\r\n");
        if (p == std::string::npos || line[p] == '#') continue;
        std::istringstream iss(line.substr(p));
        std::string tag;
        iss >> tag;
        if (tag == "v") {
            float x, y, z; iss >> x >> y >> z;
            positions.push_back({x, y, z});
        } else if (tag == "vt") {
            float u, v; iss >> u >> v;
            texcoords.push_back({u, v});
        } else if (tag == "f") {
            std::vector<uint32_t> faceIndices;
            std::string token;
            while (iss >> token) {
                int v = 0, vt = 0, vn = 0;
                parseFaceVertex(token, v, vt, vn);
                int vi = resolveIndex(v, positions.size());
                int ti = vt != 0 ? resolveIndex(vt, texcoords.size()) : -1;
                uint64_t key = (static_cast<uint64_t>(static_cast<uint32_t>(vi)) << 32) |
                               static_cast<uint32_t>(ti + 1);
                auto it = uniqueVertices.find(key);
                if (it == uniqueVertices.end()) {
                    Vertex vert{};
                    vert.pos   = (vi >= 0 && vi < static_cast<int>(positions.size())) ? positions[vi] : vmath::vec3(0.0f);
                    vert.color = white;
                    vert.uv    = (ti >= 0 && ti < static_cast<int>(texcoords.size())) ? texcoords[ti] : vmath::vec2(0.0f);
                    uint32_t newIndex = static_cast<uint32_t>(mesh.vertices.size());
                    mesh.vertices.push_back(vert);
                    uniqueVertices[key] = newIndex;
                    faceIndices.push_back(newIndex);
                } else {
                    faceIndices.push_back(it->second);
                }
            }
            // Fan triangulation.
            for (size_t i = 1; i + 1 < faceIndices.size(); ++i) {
                mesh.indices.push_back(faceIndices[0]);
                mesh.indices.push_back(faceIndices[i + 1]);
                mesh.indices.push_back(faceIndices[i]);
            }
        }
    }
    return mesh;
}

// ============================================================================
//  Scene setup / runtime import
// ============================================================================
void Graphics::createGeometry() {
    RenderContext& ctx = *renderContext;

    // Engine-level skybox mesh (not a scene object).
    skyboxMesh = ctx.createMesh(geometry::createCube());

    // Each object builds its own geometry in its constructor via the context.
    auto addObj = [&](std::unique_ptr<SceneObject> obj, vmath::vec3 pos, vmath::vec4 col,
                      vmath::vec3 scl = vmath::vec3(1.0f)) {
        obj->position = pos;
        obj->color    = col;
        obj->scale    = scl;
        objects.push_back(std::move(obj));
    };

    addObj(std::make_unique<Plane>(ctx),  {0.0f, 0.0f, 0.0f}, {0.55f, 0.55f, 0.6f, 1.0f});

    addObj(std::make_unique<Cube>(ctx),   {-3.0f, 0.5f, 0.0f}, {1.0f, 0.25f, 0.25f, 1.0f});
    addObj(std::make_unique<Cube>(ctx),   { 0.0f, 0.5f, 0.0f}, {0.25f, 1.0f, 0.35f, 1.0f});
    addObj(std::make_unique<Cube>(ctx),   { 3.0f, 0.5f, 0.0f}, {0.30f, 0.50f, 1.00f, 1.0f});

    addObj(std::make_unique<Sphere>(ctx), {-1.5f, 0.5f, 2.5f}, {1.0f, 0.8f, 0.2f, 1.0f});
    addObj(std::make_unique<Sphere>(ctx), { 1.5f, 0.5f, 2.5f}, {0.9f, 0.3f, 0.9f, 1.0f});
}

bool Graphics::importModel(const std::string& path) {
    MeshData data = geometry::loadOBJ(path);
    if (data.vertices.empty() || data.indices.empty()) {
        std::cerr << "[Import] No geometry loaded from: " << path << std::endl;
        return false;
    }

    // GPU upload uses single-time commands, so finish any in-flight work first.
    vkDeviceWaitIdle(device);

    // The MeshModel builds its GPU mesh and AABB in its constructor.
    auto model = std::make_unique<MeshModel>(*renderContext, data);

    // Derive a friendly name from the file stem.
    size_t slash = path.find_last_of("/\\");
    std::string file = slash == std::string::npos ? path : path.substr(slash + 1);
    size_t dot = file.find_last_of('.');
    model->name = "Model:" + (dot == std::string::npos ? file : file.substr(0, dot));

    objects.push_back(std::move(model));
    std::cout << "[Import] Loaded " << data.vertices.size() << " vertices from " << path << std::endl;
    return true;
}

