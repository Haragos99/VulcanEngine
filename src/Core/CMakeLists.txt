# Math, camera and CPU-side geometry. No graphics API. Header-only for now, so
# there is nothing to compile: INTERFACE just passes on includes and links.
add_library(Core INTERFACE)
target_include_directories(Core INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(Core INTERFACE glm::glm)
