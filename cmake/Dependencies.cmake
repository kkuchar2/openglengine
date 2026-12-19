# Third-party dependencies, fetched at configure time and pinned to exact versions.
include(FetchContent)

set(FETCHCONTENT_QUIET OFF)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

# Some upstream projects still declare old cmake_minimum_required versions that
# CMake 4 refuses. This lets them configure under modern CMake.
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

# --- GLFW: window, context and input ---------------------------------------------
set(GLFW_BUILD_DOCS     OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL        OFF CACHE BOOL "" FORCE)
FetchContent_Declare(glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG        3.5.1
    GIT_SHALLOW    TRUE
    SYSTEM)

# --- GLM: math -------------------------------------------------------------------
set(GLM_BUILD_TESTS   OFF CACHE BOOL "" FORCE)
set(GLM_BUILD_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_Declare(glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG        1.0.3
    GIT_SHALLOW    TRUE
    SYSTEM)

# --- spdlog: logging -------------------------------------------------------------
FetchContent_Declare(spdlog
    GIT_REPOSITORY https://github.com/gabime/spdlog.git
    GIT_TAG        v1.17.0
    GIT_SHALLOW    TRUE
    SYSTEM)

# --- Jolt Physics ------------------------------------------------------------------
set(TARGET_UNIT_TESTS                   OFF CACHE BOOL "" FORCE)
set(TARGET_HELLO_WORLD                  OFF CACHE BOOL "" FORCE)
set(TARGET_PERFORMANCE_TEST             OFF CACHE BOOL "" FORCE)
set(TARGET_SAMPLES                      OFF CACHE BOOL "" FORCE)
set(TARGET_VIEWER                       OFF CACHE BOOL "" FORCE)
set(ENABLE_INSTALL                      OFF CACHE BOOL "" FORCE)
set(ENABLE_ALL_WARNINGS                 OFF CACHE BOOL "" FORCE)
set(OVERRIDE_CXX_FLAGS                  OFF CACHE BOOL "" FORCE)
set(INTERPROCEDURAL_OPTIMIZATION        OFF CACHE BOOL "" FORCE)
set(DEBUG_RENDERER_IN_DEBUG_AND_RELEASE OFF CACHE BOOL "" FORCE)
set(PROFILER_IN_DEBUG_AND_RELEASE       OFF CACHE BOOL "" FORCE)
set(JPH_USE_DX12                        OFF CACHE BOOL "" FORCE)
set(JPH_USE_VK                          OFF CACHE BOOL "" FORCE)
set(JPH_USE_MTL                         OFF CACHE BOOL "" FORCE)
set(JPH_USE_CPU_COMPUTE                 OFF CACHE BOOL "" FORCE)
set(CPP_RTTI_ENABLED                    ON  CACHE BOOL "" FORCE)
set(CPP_EXCEPTIONS_ENABLED              ON  CACHE BOOL "" FORCE)
set(USE_STATIC_MSVC_RUNTIME_LIBRARY     OFF CACHE BOOL "" FORCE)
FetchContent_Declare(JoltPhysics
    GIT_REPOSITORY https://github.com/jrouwe/JoltPhysics.git
    GIT_TAG        v5.7.0
    GIT_SHALLOW    TRUE
    SOURCE_SUBDIR  Build
    SYSTEM)

# --- Dear ImGui (docking branch, no upstream CMake) ---------------------------------
FetchContent_Declare(imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG        v1.93.1-docking
    GIT_SHALLOW    TRUE
    SYSTEM)

# --- Header-only / single-file libraries -------------------------------------------
# SOURCE_SUBDIR points at a non-existent folder so their own CMake (if any) is skipped.
FetchContent_Declare(entt
    GIT_REPOSITORY https://github.com/skypjack/entt.git
    GIT_TAG        v4.0.0
    GIT_SHALLOW    TRUE
    SOURCE_SUBDIR  _no_cmake_
    SYSTEM)

FetchContent_Declare(stb
    GIT_REPOSITORY https://github.com/nothings/stb.git
    GIT_TAG        21866938dc8288aec83f31bb02e655a0d3847cd7
    SOURCE_SUBDIR  _no_cmake_
    SYSTEM)

FetchContent_Declare(tinyobjloader
    GIT_REPOSITORY https://github.com/tinyobjloader/tinyobjloader.git
    GIT_TAG        v2.0.1
    GIT_SHALLOW    TRUE
    SOURCE_SUBDIR  _no_cmake_
    SYSTEM)

FetchContent_MakeAvailable(glfw glm spdlog JoltPhysics imgui entt stb tinyobjloader)

if(ENGINE_BUILD_TESTS)
    FetchContent_Declare(doctest
        GIT_REPOSITORY https://github.com/doctest/doctest.git
        GIT_TAG        v2.5.3
        GIT_SHALLOW    TRUE
        SOURCE_SUBDIR  _no_cmake_
        SYSTEM)
    FetchContent_MakeAvailable(doctest)

    add_library(doctest INTERFACE)
    target_include_directories(doctest SYSTEM INTERFACE ${doctest_SOURCE_DIR})
endif()

unset(CMAKE_POLICY_VERSION_MINIMUM)

# --- Local targets wrapping libraries that ship no usable CMake ----------------------

add_library(glad STATIC ${PROJECT_SOURCE_DIR}/external/glad/src/glad.c)
target_include_directories(glad SYSTEM PUBLIC ${PROJECT_SOURCE_DIR}/external/glad/include)
target_link_libraries(glad PUBLIC ${CMAKE_DL_LIBS})

add_library(imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_demo.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/misc/cpp/imgui_stdlib.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp)
target_include_directories(imgui SYSTEM PUBLIC ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends)
target_link_libraries(imgui PUBLIC glfw)

add_library(entt INTERFACE)
target_include_directories(entt SYSTEM INTERFACE ${entt_SOURCE_DIR}/src)
target_compile_features(entt INTERFACE cxx_std_20)

add_library(stb INTERFACE)
target_include_directories(stb SYSTEM INTERFACE ${stb_SOURCE_DIR})

add_library(tinyobjloader INTERFACE)
target_include_directories(tinyobjloader SYSTEM INTERFACE ${tinyobjloader_SOURCE_DIR})
