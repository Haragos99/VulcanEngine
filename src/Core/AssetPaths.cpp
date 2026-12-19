#include "AssetPaths.hpp"

#include <stdexcept>
#include <string>
#include <system_error>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif

namespace fs = std::filesystem;

namespace AssetPaths {
namespace {
fs::path findExeDir() {
#ifdef _WIN32
    // The call truncates instead of reporting the size it needs, so grow until
    // the path fits.
    std::wstring buffer(MAX_PATH, L'\0');
    for (;;) {
        const DWORD length =
            GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
        if (length == 0) throw std::runtime_error("GetModuleFileNameW failed");
        if (length < buffer.size()) {
            buffer.resize(length);
            return fs::path(buffer).parent_path();
        }
        buffer.resize(buffer.size() * 2);
    }
#else
    return fs::read_symlink("/proc/self/exe").parent_path();
#endif
}

fs::path findResourceDir() {
    for (fs::path dir = exeDir();; dir = dir.parent_path()) {
        std::error_code ec; // an unreadable folder is just not a match
        if (fs::is_directory(dir / "resources", ec)) return dir / "resources";
        if (dir == dir.parent_path()) break; // reached the drive root
    }
    throw std::runtime_error("No `resources` folder found in any folder above the executable");
}
} // namespace

const fs::path& exeDir() {
    static const fs::path dir = findExeDir();
    return dir;
}

const fs::path& resourceDir() {
    static const fs::path dir = findResourceDir();
    return dir;
}

fs::path shader(const fs::path& name)           { return exeDir() / "shaders" / name; }
fs::path resource(const fs::path& relativePath) { return resourceDir() / relativePath; }

} // namespace AssetPaths
