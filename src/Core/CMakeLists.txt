# Math, camera, CPU-side geometry and asset paths. No graphics API.
add_library(Core STATIC
    AssetPaths.cpp
)
target_include_directories(Core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)
target_link_libraries(Core
    PUBLIC glm::glm
)
