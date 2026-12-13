# Zanop.cpp - SDK library for Zanop OS.
#
# Targets:
#   zanop        - the SDK static library (link apps against this)
#   zanop-demo   - the root main.cpp self-check/demo app
#   hello, lister - example apps (built with ZANOP_BUILD_EXAMPLES=ON)
#
# Build modes:
#   Host build (default): the syscall glue links against a small shim
#     (src/host_shim.cpp) so the SDK compiles and runs on a POSIX host.
#   ZANOP_KERNEL_TARGET=ON: built against the Zanop kernel sources
#     (sibling zanop-kernel folder); syscalls go straight to
#     Syscall::posix_invoke().
cmake_minimum_required(VERSION 3.16)
project(ZanopSDK VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(zanop STATIC
    src/syscall.cpp
    src/errno.cpp
    src/fs.cpp
    src/process.cpp
    src/console.cpp
    src/gui.cpp
    src/office.cpp
)
add_library(Zanop::zanop ALIAS zanop)

target_include_directories(zanop PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_compile_features(zanop PUBLIC cxx_std_20)
target_compile_options(zanop PRIVATE -Wall -Wextra)

if(ZANOP_KERNEL_TARGET)
    target_compile_definitions(zanop PUBLIC ZANOP_KERNEL_TARGET)
    # Kernel sources live in the sibling zanop-kernel folder.
    target_include_directories(zanop PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/../zanop-kernel/src")
else()
    target_sources(zanop PRIVATE src/host_shim.cpp)
endif()

# Demo app from the root main.cpp.
add_executable(zanop-demo main.cpp)
target_link_libraries(zanop-demo PRIVATE zanop)

# Optional example apps.
option(ZANOP_BUILD_EXAMPLES "Build the example apps" ON)
if(ZANOP_BUILD_EXAMPLES)
    foreach(example hello lister gui_demo writer)
        add_executable(${example} examples/${example}.cpp)
        target_link_libraries(${example} PRIVATE zanop)
    endforeach()
endif()

# install/export so other projects can find_package(Zanop).
include(GNUInstallDirs)
install(TARGETS zanop ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
