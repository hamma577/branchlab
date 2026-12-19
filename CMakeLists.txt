cmake_minimum_required(VERSION 3.20)
project(branchlab VERSION 0.0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
  add_compile_options(/W4 /permissive-)
endif()

add_library(branchlab_core src/core/version.cpp src/core/vm.cpp src/core/snapshot.cpp)
target_include_directories(branchlab_core PUBLIC include)

include(FetchContent)
FetchContent_Declare(googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()
add_executable(branchlab_tests tests/unit/version_test.cpp tests/unit/isa_test.cpp tests/unit/vm_test.cpp tests/unit/snapshot_test.cpp)
target_link_libraries(branchlab_tests PRIVATE branchlab_core GTest::gtest_main)
add_test(NAME branchlab_tests COMMAND branchlab_tests)
add_executable(branchlab_bench bench/vm_bench.cpp)
target_link_libraries(branchlab_bench PRIVATE branchlab_core)
