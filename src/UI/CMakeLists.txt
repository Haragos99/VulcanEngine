# ImGui control panel. Reaches the renderer only through IRenderBackend.
add_library(UI STATIC
    FileDialog.cpp
    UIPanel.cpp
)
target_include_directories(UI PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)
target_link_libraries(UI
    PUBLIC Scene
    PRIVATE Rendering imgui
)
