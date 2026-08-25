#include "ObjLoader.hpp"

#include <cstdint>
#include <fstream>
#include <iostream>
#include <sstream>
#include <unordered_map>

namespace {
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

MeshData ObjLoader::load(const std::string& path) const {
    MeshData mesh;
    std::ifstream in(path);
    if (!in.is_open()) {
        std::cerr << "[OBJ] Failed to open: " << path << std::endl;
        return mesh;
    }

    std::vector<vmath::vec3> positions;
    std::vector<vmath::vec2> texcoords;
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
