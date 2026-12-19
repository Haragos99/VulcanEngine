#include "MeshModel.hpp"

MeshModel::MeshModel(RenderContext& ctx, const MeshData& data, const std::string& modelName)
    : SceneObject(ctx) {
    name = modelName.empty() ? "Model" : modelName;
    uploadMesh(data);
    computeBounds(data, boundsMin_, boundsMax_);
    shader = ctx.shaders().get(kVertexShader, kFragmentShader);
}

void MeshModel::computeBounds(const MeshData& data, vmath::vec3& outMin, vmath::vec3& outMax) {
    if (data.vertices.empty()) {
        outMin = vmath::vec3(-0.5f);
        outMax = vmath::vec3( 0.5f);
        return;
    }
    outMin = vmath::vec3( 1e30f);
    outMax = vmath::vec3(-1e30f);
    for (const auto& v : data.vertices) {
        outMin.x = v.pos.x < outMin.x ? v.pos.x : outMin.x;
        outMin.y = v.pos.y < outMin.y ? v.pos.y : outMin.y;
        outMin.z = v.pos.z < outMin.z ? v.pos.z : outMin.z;
        outMax.x = v.pos.x > outMax.x ? v.pos.x : outMax.x;
        outMax.y = v.pos.y > outMax.y ? v.pos.y : outMax.y;
        outMax.z = v.pos.z > outMax.z ? v.pos.z : outMax.z;
    }
}

void MeshModel::localBounds(vmath::vec3& mn, vmath::vec3& mx) const {
    mn = boundsMin_;
    mx = boundsMax_;
}
