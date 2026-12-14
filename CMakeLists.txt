cmake_minimum_required(VERSION 3.14)
project(BitmapTask LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)

add_executable(BitmapSimulator main.cpp)
target_link_libraries(BitmapSimulator PRIVATE Threads::Threads)

enable_testing()
find_package(GTest QUIET)
if(NOT GTest_FOUND)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/googletest/CMakeLists.txt")
        add_subdirectory(googletest)
    else()
        include(FetchContent)
        FetchContent_Declare(
            googletest
            URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
        )
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        FetchContent_MakeAvailable(googletest)
    endif()
endif()

add_executable(BitmapTest bitmap_test.cpp)
target_link_libraries(BitmapTest PRIVATE GTest::gtest GTest::gtest_main Threads::Threads)
add_test(NAME BitmapTest COMMAND BitmapTest)
