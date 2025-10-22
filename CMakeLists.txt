cmake_minimum_required(VERSION 3.20)
project(luma-core LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Platform detection
if(APPLE)
    set(LUMA_PLATFORM_MACOS 1)
    message(STATUS "Building for macOS")
elseif(WIN32)
    set(LUMA_PLATFORM_WINDOWS 1)
    message(STATUS "Building for Windows")
elseif(UNIX)
    set(LUMA_PLATFORM_LINUX 1)
    message(STATUS "Building for Linux")
endif()

# Create the core library first
add_library(luma-core STATIC)

# Add source files - use the actual file paths
target_sources(luma-core PRIVATE
    src/core/CorePipeline.cpp          # Factory function
    src/core/CorePipelineImpl.cpp      # Implementation
    src/core/StreamReceiver.cpp
    src/core/Configuration.cpp
    src/network/UdpReceiver.cpp
    src/network/H264Parser.cpp
    src/codec/H264Decoder.cpp
    src/codec/FrameConverter.cpp
    src/platform/common/PlatformBase.cpp
)

# Add macOS-specific sources
if(LUMA_PLATFORM_MACOS)
    target_sources(luma-core PRIVATE
        src/platform/macos/PlatformMac.cpp
        src/platform/macos/VirtualCameraMac.cpp
    )
    # Include macOS-specific configuration
    include(src/platform/macos/CMakeLists.txt)
endif()

# Include directories
target_include_directories(luma-core PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>  # Add src directory for internal includes
    $<INSTALL_INTERFACE:include>
)

# Compiler options
target_compile_options(luma-core PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

# Now include platform configuration (AFTER creating the target)
include(cmake/PlatformConfig.cmake)

# Find and link dependencies (AFTER creating the target)
include(cmake/FindFFmpeg.cmake)

# Add examples
add_subdirectory(examples/simple_receiver)
add_subdirectory(examples/virtual_camera_test)