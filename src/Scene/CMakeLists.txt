# Scene objects, picking, and the factories that create and import them.
add_library(Scene STATIC
    Scene.cpp
    Objects/Cube.cpp
    Objects/MeshModel.cpp
    Objects/Plane.cpp
    Objects/SceneObject.cpp
    Objects/Sphere.cpp
    Factory/DefaultSceneBuilder.cpp
    Factory/ModelImporter.cpp
    Factory/SceneObjectFactory.cpp
)
target_include_directories(Scene PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/Objects
    ${CMAKE_CURRENT_SOURCE_DIR}/Factory
)
target_link_libraries(Scene
    PUBLIC Core Rendering
    PRIVATE ModelIO
)
