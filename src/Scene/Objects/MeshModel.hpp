#pragma once
// -----------------------------------------------------------------------------
// MeshModel: geometry loaded from a file at runtime. Imported meshes carry no
// per-vertex normals, so they use their own shader pair (mesh.vert/mesh.frag)
// which derives a flat normal per fragment and shades the model.
// -----------------------------------------------------------------------------
#include "SceneObject.hpp"

class MeshModel : public SceneObject {
public:
    MeshModel(RenderContext& ctx, const MeshData& data, const std::string& modelName);

    void localBounds(vmath::vec3& mn, vmath::vec3& mx) const override;

    // SPIR-V pair used by every imported model.
    static constexpr const char* kVertexShader   = "mesh.vert.spv";
    static constexpr const char* kFragmentShader = "mesh.frag.spv";

private:
    static void computeBounds(const MeshData& data, vmath::vec3& outMin, vmath::vec3& outMax);

    vmath::vec3 boundsMin_{-0.5f};
    vmath::vec3 boundsMax_{ 0.5f};
};
