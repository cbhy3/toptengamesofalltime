cmake_minimum_required(VERSION 3.31)
project(untitled C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIGURATION>")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIGURATION>")

# This assumes the SDL source is available in vendored/SDL
add_subdirectory(vendored/SDL EXCLUDE_FROM_ALL)
add_executable(untitled main.c
        Pokemen.c
        Pokemen.h
)
target_link_libraries(untitled PRIVATE SDL3::SDL3)
target_include_directories(untitled PRIVATE ${CMAKE_SOURCE_DIR}/vcpkg/packages/cjson_x64-mingw-dynamic/include)

target_link_libraries(untitled PRIVATE
        ${CMAKE_SOURCE_DIR}/vcpkg/installed/x64-mingw-dynamic/debug/lib/libcjson.dll.a
)