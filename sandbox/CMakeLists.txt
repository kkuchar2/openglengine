add_executable(sandbox
    src/main.cpp
    src/Demos.cpp
    src/Demos.h)

target_link_libraries(sandbox PRIVATE engine::engine)
set_target_properties(sandbox PROPERTIES CXX_EXTENSIONS OFF)
engine_set_warnings(sandbox)
engine_copy_resources(sandbox)
