add_library(engine STATIC
    src/engine/assets/AssetManager.cpp
    src/engine/assets/ObjLoader.cpp
    src/engine/core/Application.cpp
    src/engine/core/Log.cpp
    src/engine/core/Paths.cpp
    src/engine/editor/Editor.cpp
    src/engine/editor/EditorStyle.cpp
    src/engine/editor/ShaderPlayground.cpp
    src/engine/editor/ViewGizmo.cpp
    src/engine/editor/Widgets.cpp
    src/engine/gfx/Buffer.cpp
    src/engine/gfx/Framebuffer.cpp
    src/engine/gfx/GlDebug.cpp
    src/engine/gfx/ShaderProgram.cpp
    src/engine/gfx/Texture.cpp
    src/engine/physics/PhysicsWorld.cpp
    src/engine/platform/Input.cpp
    src/engine/platform/Window.cpp
    src/engine/render/Camera.cpp
    src/engine/render/CameraController.cpp
    src/engine/render/Mesh.cpp
    src/engine/render/MeshData.cpp
    src/engine/render/ParticleSystem.cpp
    src/engine/render/Primitives.cpp
    src/engine/render/Renderer.cpp
    src/engine/scene/Scene.cpp
    src/engine/scene/Systems.cpp)

add_library(engine::engine ALIAS engine)

target_include_directories(engine PUBLIC src)
target_compile_features(engine PUBLIC cxx_std_20)
set_target_properties(engine PROPERTIES CXX_EXTENSIONS OFF)

# GLAD provides the GL declarations; stop GLFW from pulling in system GL headers.
target_compile_definitions(engine PUBLIC GLFW_INCLUDE_NONE)

target_link_libraries(engine
    PUBLIC
        glad
        glfw
        glm::glm
        imgui
        entt
        spdlog::spdlog
    PRIVATE
        Jolt
        stb
        tinyobjloader)

if(MSVC)
    target_compile_options(engine PUBLIC /utf-8)
endif()

engine_set_warnings(engine)

# Copies the shared resources folder next to an executable after it is built.
function(engine_copy_resources target)
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                ${PROJECT_SOURCE_DIR}/resources
                $<TARGET_FILE_DIR:${target}>/resources
        COMMENT "Copying resources for ${target}")
endfunction()
