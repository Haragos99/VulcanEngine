# Model file readers: a file in, a CPU-side MeshData out. No graphics API.
add_library(ModelIO STATIC
    ObjLoader.cpp
)
target_include_directories(ModelIO PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)
target_link_libraries(ModelIO
    PUBLIC Core
)
