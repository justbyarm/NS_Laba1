cmake_minimum_required(VERSION 3.16)
project(avl_lab LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(avl_lab src/main.cpp)
target_include_directories(avl_lab PRIVATE include benchmarks)

add_executable(avl_tests tests/tests.cpp)
target_include_directories(avl_tests PRIVATE include)

enable_testing()
add_test(NAME avl_tests COMMAND avl_tests)

if(MSVC)
    target_compile_options(avl_lab PRIVATE /utf-8)
    target_compile_options(avl_tests PRIVATE /utf-8)
endif()
