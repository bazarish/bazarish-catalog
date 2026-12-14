# Bazarish project (c) 2026
cmake_minimum_required(VERSION 3.20)
project(bazarish-catalog CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(BAZARISH_COMMON_DIR "${CMAKE_CURRENT_SOURCE_DIR}/common" CACHE PATH
    "Path to the bazarish common library repository")
if(NOT EXISTS "${BAZARISH_COMMON_DIR}/CMakeLists.txt")
    message(FATAL_ERROR "no common library at ${BAZARISH_COMMON_DIR}"
        " - run: git submodule update --init --recursive")
endif()
set(BAZARISH_WITH_CLIENT OFF CACHE BOOL "Build the client core library")
set(BAZARISH_WITH_CATALOG_NODE ON CACHE BOOL "Build the catalog node library" FORCE)
add_subdirectory(${BAZARISH_COMMON_DIR} bazarish-common)

add_executable(bazarish-catalog src/Main.cpp)
target_link_libraries(bazarish-catalog PRIVATE bazarish_catalog_node)
target_compile_options(bazarish-catalog PRIVATE -Wall -Wextra -Werror)

enable_testing()
