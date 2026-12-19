# The executable: window, input, and the Engine that wires the libraries together.
add_executable(VulcanEngine
    CameraController.cpp
    Engine.cpp
    WindowApp.cpp
    main.cpp
)
target_link_libraries(VulcanEngine PRIVATE
    Core
    ModelIO
    Rendering
    Scene
    Passes
    UI
    Vulkan::Vulkan
    glfw
)
add_dependencies(VulcanEngine Shaders)

# Copy compiled shaders next to the executable so it can find them at runtime.
add_custom_command(TARGET VulcanEngine POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:VulcanEngine>/shaders
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${SHADER_OUTPUT_DIR} $<TARGET_FILE_DIR:VulcanEngine>/shaders
)
