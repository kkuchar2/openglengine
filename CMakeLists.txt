cmake_minimum_required(VERSION 3.25...4.2)

project(openglengine
    VERSION 0.2.0
    DESCRIPTION "OpenGL rendering playground with an ImGui editor"
    LANGUAGES C CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(cmake/Dependencies.cmake)

# --- Engine executable ---------------------------------------------------------

file(GLOB_RECURSE ENGINE_SOURCES CONFIGURE_DEPENDS src/*.cpp src/*.h)

add_executable(opengl ${ENGINE_SOURCES})

target_compile_features(opengl PRIVATE cxx_std_20)
set_target_properties(opengl PROPERTIES CXX_EXTENSIONS OFF)

# GLAD provides the GL declarations; stop GLFW from pulling in system GL headers.
target_compile_definitions(opengl PRIVATE
    GLFW_INCLUDE_NONE
    GLM_ENABLE_EXPERIMENTAL)  # engine uses glm/gtx (quaternion, string_cast, ...)

target_include_directories(opengl PRIVATE
    src
    src/Engine/EngineInternal
    src/Engine/EngineInternal/Utils
    src/Engine/EngineInternal/Rendering)

target_link_libraries(opengl PRIVATE
    glad
    glfw
    glm::glm
    imgui
    bullet
    stb
    tinyobjloader
    rose)

if(MSVC)
    target_compile_options(opengl PRIVATE /W4 /permissive-)
else()
    # Many engine callbacks intentionally ignore some of their arguments.
    target_compile_options(opengl PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()

# --- Runtime resources -----------------------------------------------------------
# Shaders, models and textures are looked up relative to the working directory as
# "resources/...". Copy them next to the executable after every build.

add_custom_command(TARGET opengl POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
            ${PROJECT_SOURCE_DIR}/resources
            $<TARGET_FILE_DIR:opengl>/resources
    COMMENT "Copying resources next to the executable")
