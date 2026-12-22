cmake_minimum_required(VERSION 3.20)
project(watermarker LANGUAGES CXX)

set(CMAKE_CXX_EXTENSIONS OFF)

add_library(bmp STATIC lib/bmp.cpp lib/bmp.hpp)
target_compile_features(bmp PUBLIC cxx_std_23)
target_include_directories(bmp PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/lib")

add_executable(watermark main.cpp lib/watermark.cpp lib/watermark.hpp)
target_link_libraries(watermark PRIVATE bmp)

include(CTest)
if(BUILD_TESTING)
    find_package(GTest 1.12 QUIET)
    if(NOT GTest_FOUND)
        include(FetchContent)
        if(POLICY CMP0135)
            cmake_policy(SET CMP0135 NEW)
        endif()
        set(INSTALL_GTEST OFF CACHE BOOL "")
        set(BUILD_GMOCK OFF CACHE BOOL "")
        set(gtest_force_shared_crt ON CACHE BOOL "")
        FetchContent_Declare(googletest
            URL https://codeload.github.com/google/googletest/tar.gz/refs/tags/v1.15.2
            URL_HASH SHA256=7b42b4d6ed48810c5362c265a17faebe90dc2373c885e5216439d37927f02926
        )
        FetchContent_MakeAvailable(googletest)
    endif()

    add_executable(bmp_test tests/bmp_test.cpp tests/watermark_test.cpp)
    target_link_libraries(bmp_test PRIVATE bmp GTest::gtest_main)
    target_compile_definitions(bmp_test PRIVATE WATERMARK_EXE="$<TARGET_FILE:watermark>")
    add_dependencies(bmp_test watermark)

    include(GoogleTest)
    gtest_discover_tests(bmp_test)
endif()
