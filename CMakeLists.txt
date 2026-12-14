cmake_minimum_required(VERSION 3.20)
project(ISRPO_lab6 LANGUAGES CXX)

set(CMAKE_CXX_EXTENSIONS OFF)

add_library(bmp STATIC bmp.cpp bmp.h)
target_compile_features(bmp PUBLIC cxx_std_23)
target_include_directories(bmp PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")

include(CTest)
if(BUILD_TESTING)
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    add_executable(bmp_test tests/bmp_test.cpp)
    target_link_libraries(bmp_test PRIVATE bmp)

    # В Release проверки assert тоже должны выполняться.
    if(MSVC)
        target_compile_options(bmp_test PRIVATE /UNDEBUG)
    else()
        target_compile_options(bmp_test PRIVATE -UNDEBUG)
    endif()

    add_test(NAME bmp_io COMMAND Python3::Interpreter
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/test_bmp.py" $<TARGET_FILE:bmp_test>)
endif()
