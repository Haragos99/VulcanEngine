#pragma once
// -----------------------------------------------------------------------------
// ObjLoader: Wavefront .obj implementation of IMeshLoader (positions + uv;
// normals are ignored because the mesh shader derives them per fragment).
// -----------------------------------------------------------------------------
#include "IMeshLoader.hpp"

class ObjLoader : public IMeshLoader {
public:
    MeshData load(const std::string& path) const override;
};
