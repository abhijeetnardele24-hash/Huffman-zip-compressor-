include(FetchContent)

FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
)

set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

include(GoogleTest)

add_executable(huffzip_tests
    test_codetrie.cpp
    test_minheap.cpp
    test_huffmantree.cpp
    test_splaytree.cpp
    test_rlecodec.cpp
    test_compressioncontroller.cpp
)

target_link_libraries(huffzip_tests
    PRIVATE
        huffzip_core
        GTest::gtest_main
)

target_compile_features(huffzip_tests PRIVATE cxx_std_17)

gtest_discover_tests(huffzip_tests)
