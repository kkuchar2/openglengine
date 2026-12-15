# Third-party dependencies, fetched at configure time and pinned to exact versions.
include(FetchContent)

set(FETCHCONTENT_QUIET OFF)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)

# Some upstream projects (e.g. Bullet) still declare ancient cmake_minimum_required
# versions that CMake 4 refuses. This lets them configure under modern CMake.
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
set(CMAKE_POLICY_DEFAULT_CMP0072 NEW)

# --- GLFW -------------------------------------------------------------------
set(GLFW_BUILD_DOCS     OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL        OFF CACHE BOOL "" FORCE)
FetchContent_Declare(glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG        3.5.1
    GIT_SHALLOW    TRUE
    SYSTEM)

# --- GLM --------------------------------------------------------------------
set(GLM_BUILD_TESTS   OFF CACHE BOOL "" FORCE)
set(GLM_BUILD_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_Declare(glm
    GIT_REPOSITORY https://github.com/g-truc/glm.git
    GIT_TAG        1.0.3
    GIT_SHALLOW    TRUE
    SYSTEM)

# --- Bullet Physics -----------------------------------------------------------
set(BUILD_BULLET2_DEMOS      OFF CACHE BOOL "" FORCE)
set(BUILD_BULLET3            OFF CACHE BOOL "" FORCE)
set(BUILD_CPU_DEMOS          OFF CACHE BOOL "" FORCE)
set(BUILD_EXTRAS             OFF CACHE BOOL "" FORCE)
set(BUILD_OPENGL3_DEMOS      OFF CACHE BOOL "" FORCE)
set(BUILD_PYBULLET           OFF CACHE BOOL "" FORCE)
set(BUILD_UNIT_TESTS         OFF CACHE BOOL "" FORCE)
set(BUILD_ENET               OFF CACHE BOOL "" FORCE)
set(BUILD_CLSOCKET           OFF CACHE BOOL "" FORCE)
set(USE_GRAPHICAL_BENCHMARK  OFF CACHE BOOL "" FORCE)
set(INSTALL_LIBS             OFF CACHE BOOL "" FORCE)
set(INSTALL_CMAKE_FILES      OFF CACHE BOOL "" FORCE)
FetchContent_Declare(bullet
    URL      https://github.com/bulletphysics/bullet3/archive/refs/tags/3.25.tar.gz
    URL_HASH SHA256=c45afb6399e3f68036ddb641c6bf6f552bf332d5ab6be62f7e6c54eda05ceb77
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    SYSTEM)

# --- Dear ImGui (docking branch, no upstream CMake) ---------------------------
FetchContent_Declare(imgui
    GIT_REPOSITORY https://github.com/ocornut/imgui.git
    GIT_TAG        v1.93.1-docking
    GIT_SHALLOW    TRUE
    SYSTEM)

# --- Header-only / single-file libraries --------------------------------------
# SOURCE_SUBDIR points at a non-existent folder so their own CMake (if any) is skipped.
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

FetchContent_Declare(rose
    GIT_REPOSITORY https://github.com/kkuchar2/rose.git
    GIT_TAG        6e1ee14d6ad9f36be3c51f84d5f59127173b9ff6
    SOURCE_SUBDIR  _no_cmake_
    SYSTEM)

FetchContent_MakeAvailable(glfw glm bullet imgui stb tinyobjloader rose)

unset(CMAKE_POLICY_VERSION_MINIMUM)
unset(CMAKE_POLICY_DEFAULT_CMP0072)

# --- Local targets wrapping libraries that ship no usable CMake ----------------

add_library(glad STATIC ${PROJECT_SOURCE_DIR}/external/glad/src/glad.c)
target_include_directories(glad SYSTEM PUBLIC ${PROJECT_SOURCE_DIR}/external/glad/include)
target_link_libraries(glad PUBLIC ${CMAKE_DL_LIBS})

add_library(imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_demo.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp)
target_include_directories(imgui SYSTEM PUBLIC ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends)
target_link_libraries(imgui PUBLIC glfw)

add_library(stb INTERFACE)
target_include_directories(stb SYSTEM INTERFACE ${stb_SOURCE_DIR})

add_library(tinyobjloader INTERFACE)
target_include_directories(tinyobjloader SYSTEM INTERFACE ${tinyobjloader_SOURCE_DIR})

add_library(rose INTERFACE)
target_include_directories(rose SYSTEM INTERFACE ${rose_SOURCE_DIR}/cpp/src)

# Bullet's targets don't export their include directory.
add_library(bullet INTERFACE)
target_include_directories(bullet SYSTEM INTERFACE ${bullet_SOURCE_DIR}/src)
target_link_libraries(bullet INTERFACE BulletDynamics BulletCollision LinearMath)
