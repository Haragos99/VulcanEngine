#pragma once
// -----------------------------------------------------------------------------
// IMeshLoader: abstraction over "read a mesh file from disk". Adding another
// format (glTF, STL, ...) means adding an implementation, not editing callers.
// -----------------------------------------------------------------------------
#include "Vertex.hpp"

#include <string>

class IMeshLoader {
public:
    virtual ~IMeshLoader() = default;

    // Returns empty MeshData when the file cannot be read or contains no faces.
    virtual MeshData load(const std::string& path) const = 0;
};
