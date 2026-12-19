add_executable(engine_tests
    main.cpp
    BoundsTests.cpp
    CameraControllerTests.cpp
    CameraTests.cpp
    FrustumTests.cpp
    MeshDataTests.cpp
    ObjLoaderTests.cpp
    TransformTests.cpp)

target_link_libraries(engine_tests PRIVATE engine::engine doctest)
target_compile_definitions(engine_tests PRIVATE ENGINE_TEST_RESOURCES="${PROJECT_SOURCE_DIR}/resources")
set_target_properties(engine_tests PROPERTIES CXX_EXTENSIONS OFF)
engine_set_warnings(engine_tests)

add_test(NAME engine_tests COMMAND engine_tests)
