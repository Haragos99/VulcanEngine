# Render passes and the Renderer that runs them. Sits above Scene because the
# passes draw it.
add_library(Passes STATIC
    RaytraceRenderer.cpp
    Renderer.cpp
    SceneObjectRenderer.cpp
    SkyboxRenderer.cpp
)
target_include_directories(Passes PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)
target_link_libraries(Passes
    PUBLIC Core Rendering
    PRIVATE Scene
)
