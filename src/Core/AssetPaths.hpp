#pragma once
// -----------------------------------------------------------------------------
// AssetPaths: finds the files the engine loads at runtime, starting from the
// executable, so the working directory does not matter.
//   Shaders:   <exe dir>/shaders/<name>   (compiled and copied by the build)
//   Resources: the first `resources` folder found walking up from the exe dir,
//              so textures and models are never copied into the build tree.
// -----------------------------------------------------------------------------
#include <filesystem>

namespace AssetPaths {

const std::filesystem::path& exeDir();

// Throws std::runtime_error if there is no `resources` folder.
const std::filesystem::path& resourceDir();

// e.g. shader("mesh.vert.spv")
std::filesystem::path shader(const std::filesystem::path& name);

// e.g. resource("textures/moss.png")
std::filesystem::path resource(const std::filesystem::path& relativePath);

} // namespace AssetPaths
