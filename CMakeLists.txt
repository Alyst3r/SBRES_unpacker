cmake_minimum_required(VERSION 3.25)

set(CMAKE_CXX_STANDARD 17)

project(SBRES_unpacker LANGUAGES CXX)

set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

set(ENABLE_APP OFF CACHE BOOL "Build applications (bzip2, and bzip2recover)" FORCE)
set(ENABLE_SHARED_LIB OFF CACHE BOOL "Build libbz2 as a shared library" FORCE)
set(ENABLE_STATIC_LIB ON CACHE BOOL "Build libbz2 in static mode also" FORCE)
set(ENABLE_TESTS OFF CACHE BOOL "Build/enable unit tests." FORCE)
add_subdirectory(libs/bzip2)

set(ZLIB_INSTALL OFF CACHE BOOL "Enable installation of zlib" FORCE)
set(ZLIB_BUILD_SHARED OFF CACHE BOOL "Enable building zlib shared library" FORCE)
set(ZLIB_BUILD_TESTING OFF CACHE BOOL "Enable Zlib Examples as tests" FORCE)
add_subdirectory(libs/zlib-1.3.2)

file(GLOB_RECURSE unpacker_sources CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.inl"
)

file (GLOB_RECURSE zlib_includes CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/libs/zlib-1.3.2/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/libs/zlib-1.3.2/*.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/libs/zlib-1.3.2/*.inl"
)

file (GLOB_RECURSE bzip2_includes CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/libs/bzip2/*.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/libs/bzip2/*.hpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/libs/bzip2/*.inl"
)

set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT SBRES_unpacker)

add_executable(SBRES_unpacker 
   ${unpacker_sources} 
)

target_link_libraries(SBRES_unpacker PRIVATE zlibstatic bz2_static)

target_include_directories(SBRES_unpacker PUBLIC
    ${CMAKE_SOURCE_DIR}/include
    ${bzip2_includes}
    ${zlib_includes}
)
