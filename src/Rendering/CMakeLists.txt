# Vulkan device, swapchain and GPU resources. Knows nothing about the scene.
add_library(Rendering STATIC
    Core/DebugUtils.cpp
    Core/DeletionQueue.cpp
    Core/Swapchain.cpp
    Core/VmaImplementation.cpp
    Core/VulkanDevice.cpp
    Resources/CameraUniformBuffer.cpp
    Resources/FrameResources.cpp
    Resources/GpuTimer.cpp
    Resources/PipelineDesc.cpp
    Resources/RenderContext.cpp
    Resources/ScenePipelineLayout.cpp
    Resources/Shader.cpp
    Resources/ShaderLibrary.cpp
    Resources/Texture.cpp
    Resources/TextureDescriptorPool.cpp
    Resources/UploadContext.cpp
)
target_include_directories(Rendering PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/Core
    ${CMAKE_CURRENT_SOURCE_DIR}/Resources
)
# Only our .cpp files include VMA. SYSTEM: do not report warnings in its header.
target_include_directories(Rendering SYSTEM PRIVATE ${VMA_DIR}/include)
target_link_libraries(Rendering
    PUBLIC Core Vulkan::Vulkan glfw
)
