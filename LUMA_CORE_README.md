# Luma Desktop Core

C++ core library for receiving and processing H.264 streams from Android LumaCamera app.

## Current Status

✅ macOS environment setup  
✅ CMake build system  
✅ FFmpeg integration  
✅ UDP network receiver  
✅ H.264 NAL unit parser  
🔄 H.264 decoding (next)  
🔲 Frame conversion  
🔲 Virtual camera output  
🔲 Windows/Linux support

## Project Structure

### Summary View

luma-core/
├── src/
│ ├── core/ # Platform-agnostic core
│ ├── network/ # UDP receiver & H.264 parser
│ ├── codec/ # H.264 decoder & frame converter
│ └── platform/ # Platform-specific implementations
├── include/luma/ # Public API headers
└── examples/ # Test applications

### Detailed View

luma-core/
├── CMakeLists.txt # Root CMake configuration
├── cmake/ # CMake modules
│ ├── FindFFmpeg.cmake
│ ├── PlatformConfig.cmake
│ ├── dependencies.cmake
│ └── GenerateExportHeader.cmake
├── src/
│ ├── core/ # Platform-agnostic core
│ │ ├── CorePipeline.cpp
│ │ ├── CorePipelineImpl.cpp
│ │ ├── CorePipelineImpl.h
│ │ ├── StreamReceiver.cpp
│ │ ├── StreamReceiver.h
│ │ ├── Configuration.cpp
│ │ └── Configuration.h
│ ├── network/
│ │ ├── UdpReceiver.cpp
│ │ ├── UdpReceiver.h
│ │ ├── H264Parser.cpp
│ │ └── H264Parser.h
│ ├── codec/
│ │ ├── H264Decoder.cpp
│ │ ├── H264Decoder.h
│ │ ├── FrameConverter.cpp
│ │ ├── FrameConverter.h
│ │ ├── HardwareAccelerator.cpp
│ │ └── HardwareAccelerator.h
│ └── platform/ # Platform abstraction layer
│ ├── interfaces/ # Pure virtual interfaces
│ │ ├── IVirtualCamera.h
│ │ ├── IPlatformNetwork.h
│ │ └── IHardwareContext.h
│ ├── common/ # Common implementations
│ │ ├── PlatformBase.cpp
│ │ ├── PlatformBase.h
│ │ └── FFmpegDecoder.cpp
│ ├── windows/
│ │ ├── PlatformWindows.cpp
│ │ ├── PlatformWindows.h
│ │ ├── VirtualCameraWindows.cpp
│ │ ├── VirtualCameraWindows.h
│ │ ├── D3D11Context.cpp
│ │ └── D3D11Context.h
│ ├── macos/
│ │ ├── PlatformMac.cpp
│ │ ├── PlatformMac.h
│ │ ├── VirtualCameraMac.cpp
│ │ ├── VirtualCameraMac.h
│ │ ├── MetalContext.cpp
│ │ └── MetalContext.h
│ └── linux/
│ ├── PlatformLinux.cpp
│ ├── PlatformLinux.h
│ ├── VirtualCameraLinux.cpp
│ ├── VirtualCameraLinux.h
│ ├── VAAPIContext.cpp
│ └── VAAPIContext.h
├── include/
│ └── luma/
│ ├── core/
│ │ ├── CoreApi.h
│ │ ├── Types.h
│ │ ├── Constants.h
│ │ ├── Export.h
│ │ └── Version.h
│ └── platform/
│ ├── PlatformConfig.h
│ └── PlatformDetection.h
├── third_party/
│ ├── ffmpeg/ # FFmpeg binaries per platform
│ │ ├── windows/
│ │ │ ├── include/
│ │ │ └── lib/
│ │ ├── macos/
│ │ │ ├── include/
│ │ │ └── lib/
│ │ └── linux/
│ │ ├── include/
│ │ └── lib/
│ └── cmake/ # CMake find scripts for system libs
│ ├── FindDXVA2.cmake
│ ├── FindVideoToolbox.cmake
│ └── FindVAAPI.cmake
├── tests/
│ ├── unit/
│ │ ├── test_core.cpp
│ │ ├── test_network.cpp
│ │ └── test_decoder.cpp
│ └── integration/
│ ├── test_android_stream.cpp
│ └── test_virtual_camera.cpp
└── examples/ # Example usage (no UI)
├── simple_receiver/
│ ├── CMakeLists.txt
│ └── simple_receiver.cpp
└── virtual_camera_test/
├── CMakeLists.txt
└── virtual_camera_test.cpp

## Building on macOS

```bash
# Install dependencies
brew install cmake pkg-config ffmpeg

# Build
mkdir build && cd build
cmake .. && cmake --build .

# Test
./examples/simple_receiver/simple_receiver
```

### API Usage

```cpp
#include <luma/core/CoreApi.h>

auto pipeline = luma::CorePipeline::create();
pipeline->initialize();
pipeline->startStream("192.168.0.101", 5000);
```

## Code Files

### CmakeLists.txt

```txt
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
```

### cmake

#### FindFFmpeg.cmake

```cmake
# Find FFmpeg using direct Homebrew paths
set(HOMEBREW_FFMPEG_PREFIX "/opt/homebrew/Cellar/ffmpeg/8.0_1")

if(EXISTS "${HOMEBREW_FFMPEG_PREFIX}")
    message(STATUS "Found FFmpeg at: ${HOMEBREW_FFMPEG_PREFIX}")

    set(FFMPEG_INCLUDE_DIR "${HOMEBREW_FFMPEG_PREFIX}/include")
    set(FFMPEG_LIB_DIR "${HOMEBREW_FFMPEG_PREFIX}/lib")

    # Find libraries with exact paths
    find_library(AVCODEC_LIB
        NAMES avcodec
        PATHS ${FFMPEG_LIB_DIR}
        NO_DEFAULT_PATH
        REQUIRED
    )
    find_library(AVFORMAT_LIB
        NAMES avformat
        PATHS ${FFMPEG_LIB_DIR}
        NO_DEFAULT_PATH
        REQUIRED
    )
    find_library(AVUTIL_LIB
        NAMES avutil
        PATHS ${FFMPEG_LIB_DIR}
        NO_DEFAULT_PATH
        REQUIRED
    )
    find_library(SWSCALE_LIB
        NAMES swscale
        PATHS ${FFMPEG_LIB_DIR}
        NO_DEFAULT_PATH
        REQUIRED
    )

    if(AVCODEC_LIB AND AVFORMAT_LIB AND AVUTIL_LIB AND SWSCALE_LIB)
        message(STATUS "Found FFmpeg libraries:")
        message(STATUS "  avcodec: ${AVCODEC_LIB}")
        message(STATUS "  avformat: ${AVFORMAT_LIB}")
        message(STATUS "  avutil: ${AVUTIL_LIB}")
        message(STATUS "  swscale: ${SWSCALE_LIB}")

        # Create imported target with absolute paths
        add_library(FFmpeg::FFmpeg INTERFACE IMPORTED)

        target_include_directories(FFmpeg::FFmpeg INTERFACE ${FFMPEG_INCLUDE_DIR})
        target_link_libraries(FFmpeg::FFmpeg INTERFACE
            ${AVCODEC_LIB}
            ${AVFORMAT_LIB}
            ${AVUTIL_LIB}
            ${SWSCALE_LIB}
        )

        target_link_libraries(luma-core PRIVATE FFmpeg::FFmpeg)

        message(STATUS "Successfully linked FFmpeg")
    else()
        message(WARNING "Could not find all FFmpeg libraries")
    endif()
else()
    # Fallback to pkg-config
    find_package(PkgConfig)
    if(PKG_CONFIG_FOUND)
        pkg_check_modules(FFMPEG libavcodec libavformat libavutil libswscale)
        if(FFMPEG_FOUND)
            message(STATUS "Found FFmpeg via pkg-config")
            target_link_libraries(luma-core PRIVATE ${FFMPEG_LIBRARIES})
            target_include_directories(luma-core PRIVATE ${FFMPEG_INCLUDE_DIRS})
        else()
            message(WARNING "FFmpeg not found - video decoding disabled")
        endif()
    else()
        message(WARNING "pkg-config not available - FFmpeg disabled")
    endif()
endif()
```

#### GenerateExportHeader.cmake

```cmake
# empty
```

#### PlatformConfig.cmake

```cmake
# Platform-specific configuration

if(LUMA_PLATFORM_MACOS)
    message(STATUS "Configuring for macOS")

    # Find macOS frameworks
    find_library(VIDEO_TOOLBOX VideoToolbox)
    find_library(CORE_MEDIA CoreMedia)
    find_library(CORE_VIDEO CoreVideo)
    find_library(FOUNDATION Foundation)

    if(VIDEO_TOOLBOX AND CORE_MEDIA)
        message(STATUS "Found VideoToolbox: ${VIDEO_TOOLBOX}")
        message(STATUS "Found CoreMedia: ${CORE_MEDIA}")

        target_link_libraries(luma-core PRIVATE
            ${VIDEO_TOOLBOX}
            ${CORE_MEDIA}
            ${CORE_VIDEO}
            ${FOUNDATION}
        )
        target_compile_definitions(luma-core PRIVATE LUMA_HAS_VIDEO_TOOLBOX=1)
    else()
        message(WARNING "VideoToolbox not found - hardware acceleration disabled")
    endif()

elseif(LUMA_PLATFORM_WINDOWS)
    message(STATUS "Configuring for Windows")
    # Windows config will go here

elseif(LUMA_PLATFORM_LINUX)
    message(STATUS "Configuring for Linux")
    # Linux config will go here
endif()
```

#### dependencies.cmake

```cmake
# empty
```

### include/luma/core

#### Constants.h

```h
#pragma once
#include <cstdint>
#include <cstddef>

namespace luma {

namespace constants {
    // Network defaults matching Android app
    constexpr const char* DEFAULT_RECEIVER_IP = "192.168.1.100";
    constexpr uint16_t DEFAULT_RECEIVER_PORT = 5000;
    constexpr uint16_t DEFAULT_DEVICE_PORT = 8555;

    // Video defaults
    constexpr uint32_t DEFAULT_WIDTH = 1920;
    constexpr uint32_t DEFAULT_HEIGHT = 1080;
    constexpr uint32_t DEFAULT_FPS = 30;

    // Buffer sizes
    constexpr size_t MAX_UDP_PACKET_SIZE = 65536;
}

} // namespace luma
```

#### CoreApi.h

```h
#pragma once
#include "Export.h"
#include "Types.h"

namespace luma {

class LUMA_CORE_API CorePipeline {
public:
    static CorePipeline* create();
    virtual ~CorePipeline() = default;

    virtual bool initialize() = 0;
    virtual void startStream(const char* ip, uint16_t port) = 0;
    virtual void stopStream() = 0;
    virtual StreamState getState() const = 0;

    virtual void setFrameCallback(FrameCallback callback, void* userdata) = 0;
};

} // namespace luma
```

#### Export.h

```h
#pragma once

#if defined(_WIN32)
    #ifdef LUMA_CORE_BUILD
        #define LUMA_CORE_API __declspec(dllexport)
    #else
        #define LUMA_CORE_API __declspec(dllimport)
    #endif
#else
    #define LUMA_CORE_API __attribute__((visibility("default")))
#endif
```

#### Types.h

```h
#pragma once
#include <cstdint>
#include <string>
#include <memory>

namespace luma {

struct Resolution {
    uint32_t width;
    uint32_t height;
    uint32_t fps;

    Resolution(uint32_t w = 1920, uint32_t h = 1080, uint32_t f = 30)
        : width(w), height(h), fps(f) {}

    std::string toString() const {
        return std::to_string(width) + "x" +
               std::to_string(height) + "@" +
               std::to_string(fps) + "fps";
    }
};

enum class StreamState {
    Stopped,
    Receiving,
    Decoding,
    Error
};

// Frame callback type
using FrameCallback = void(*)(const uint8_t* data, uint32_t width, uint32_t height, void* userdata);

} // namespace luma
```

#### Version.h

```h
// empty
```

### include/luma/platform

#### PlatformConfig.h

```h
// empty
```

#### PlatformDetection.h

```h
#pragma once

#if defined(__APPLE__)
    #include <TargetConditionals.h>
    #if TARGET_OS_MAC
        #define LUMA_PLATFORM_MACOS 1
    #else
        #error "Unsupported Apple platform"
    #endif
#elif defined(_WIN32)
    #define LUMA_PLATFORM_WINDOWS 1
#elif defined(__linux__)
    #define LUMA_PLATFORM_LINUX 1
#else
    #error "Unknown platform"
#endif
```

### src/codec

#### FrameConverter.cpp

```cpp
#include "FrameConverter.h"

namespace luma {

// Implementation coming soon

} // namespace luma
```

#### FrameConverter.h

```h
#pragma once

namespace luma {

class FrameConverter {
    // Implementation coming soon
};

} // namespace luma
```

#### H264Decoder.cpp

```cpp
#include "H264Decoder.h"
#include <iostream>
#include <cstring>

namespace luma {

H264Decoder::H264Decoder() {
    // FFmpeg initialization is done automatically
}

H264Decoder::~H264Decoder() {
    shutdown();
}

bool H264Decoder::initialize() {
    if (m_initialized) {
        return true;
    }

    // Find H.264 decoder
    m_codec = avcodec_find_decoder(AV_CODEC_ID_H264);
    if (!m_codec) {
        std::cerr << "H264Decoder: H.264 codec not found" << std::endl;
        return false;
    }

    m_codecContext = avcodec_alloc_context3(m_codec);
    if (!m_codecContext) {
        std::cerr << "H264Decoder: Could not allocate codec context" << std::endl;
        return false;
    }

    // Configure codec context for low latency
    m_codecContext->flags |= AV_CODEC_FLAG_LOW_DELAY;
    m_codecContext->flags2 |= AV_CODEC_FLAG2_FAST;

    // Open codec
    if (avcodec_open2(m_codecContext, m_codec, nullptr) < 0) {
        std::cerr << "H264Decoder: Could not open codec" << std::endl;
        avcodec_free_context(&m_codecContext);
        return false;
    }

    // Allocate frame and packet
    m_frame = av_frame_alloc();
    m_packet = av_packet_alloc();

    if (!m_frame || !m_packet) {
        std::cerr << "H264Decoder: Could not allocate frame or packet" << std::endl;
        shutdown();
        return false;
    }

    m_initialized = true;
    std::cout << "H264Decoder initialized successfully" << std::endl;
    return true;
}

void H264Decoder::shutdown() {
    if (m_packet) {
        av_packet_free(&m_packet);
        m_packet = nullptr;
    }

    if (m_frame) {
        av_frame_free(&m_frame);
        m_frame = nullptr;
    }

    if (m_codecContext) {
        // Use avcodec_free_context instead of avcodec_close (deprecated)
        avcodec_free_context(&m_codecContext);
        m_codecContext = nullptr;
    }

    m_initialized = false;
    std::cout << "H264Decoder shutdown" << std::endl;
}

bool H264Decoder::decode(const uint8_t* data, size_t size,
                        std::vector<uint8_t>& outFrame,
                        int& outWidth, int& outHeight) {
    if (!m_initialized || !data || size == 0) {
        return false;
    }

    // Reset packet
    av_packet_unref(m_packet);

    // Create a copy of the data since we can't guarantee the input data lifetime
    uint8_t* packetData = static_cast<uint8_t*>(av_malloc(size + AV_INPUT_BUFFER_PADDING_SIZE));
    if (!packetData) {
        return false;
    }
    memcpy(packetData, data, size);
    memset(packetData + size, 0, AV_INPUT_BUFFER_PADDING_SIZE);

    m_packet->data = packetData;
    m_packet->size = static_cast<int>(size);

    // Send packet to decoder
    int ret = avcodec_send_packet(m_codecContext, m_packet);
    av_freep(&packetData); // Free our copy

    if (ret < 0) {
        // Don't print error for every packet - some are expected to fail
        if (ret != AVERROR(EAGAIN) && ret != AVERROR_EOF) {
            std::cerr << "H264Decoder: Error sending packet: " << ret << std::endl;
        }
        return false;
    }

    // Receive frame from decoder
    ret = avcodec_receive_frame(m_codecContext, m_frame);
    if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF) {
        // No frame available yet or end of stream - this is normal
        return false;
    } else if (ret < 0) {
        std::cerr << "H264Decoder: Error receiving frame: " << ret << std::endl;
        return false;
    }

    // We got a frame!
    outWidth = m_frame->width;
    outHeight = m_frame->height;
    m_width = outWidth;
    m_height = outHeight;

    // Calculate required buffer size for YUV420P
    size_t ySize = m_frame->width * m_frame->height;
    size_t uSize = ((m_frame->width + 1) / 2) * ((m_frame->height + 1) / 2);
    size_t vSize = uSize;
    size_t totalSize = ySize + uSize + vSize;

    outFrame.resize(totalSize);

    // Copy Y plane
    for (int y = 0; y < m_frame->height; y++) {
        memcpy(outFrame.data() + y * m_frame->width,
               m_frame->data[0] + y * m_frame->linesize[0],
               m_frame->width);
    }

    // Copy U plane
    uint8_t* uDest = outFrame.data() + ySize;
    for (int y = 0; y < (m_frame->height + 1) / 2; y++) {
        memcpy(uDest + y * ((m_frame->width + 1) / 2),
               m_frame->data[1] + y * m_frame->linesize[1],
               (m_frame->width + 1) / 2);
    }

    // Copy V plane
    uint8_t* vDest = outFrame.data() + ySize + uSize;
    for (int y = 0; y < (m_frame->height + 1) / 2; y++) {
        memcpy(vDest + y * ((m_frame->width + 1) / 2),
               m_frame->data[2] + y * m_frame->linesize[2],
               (m_frame->width + 1) / 2);
    }

    // Simple logging - remove frame count reference
    std::cout << "H264Decoder: Decoded " << outWidth << "x" << outHeight
              << " frame (" << totalSize << " bytes)" << std::endl;

    return true;
}

} // namespace luma
```

#### H264Decoder.h

```h
#pragma once

#include <vector>
#include <memory>
#include <cstdint>

// Use the correct FFmpeg includes for your version
extern "C" {
#include <libavcodec/avcodec.h>
#include <libavutil/avutil.h>
#include <libavutil/imgutils.h>
#include <libavutil/opt.h>
}

namespace luma {

class H264Decoder {
public:
    H264Decoder();
    ~H264Decoder();

    bool initialize();
    void shutdown();

    // Decode a H.264 NAL unit
    bool decode(const uint8_t* data, size_t size,
                std::vector<uint8_t>& outFrame,
                int& outWidth, int& outHeight);

    bool isInitialized() const { return m_initialized; }
    int getWidth() const { return m_width; }
    int getHeight() const { return m_height; }

private:
    const AVCodec* m_codec = nullptr;  // Changed to const
    AVCodecContext* m_codecContext = nullptr;
    AVFrame* m_frame = nullptr;
    AVPacket* m_packet = nullptr;

    bool m_initialized = false;
    int m_width = 0;
    int m_height = 0;
};

} // namespace luma
```

#### HardwareAccelerator.cpp

```cpp
#include "HardwareAccelerator.h"

namespace luma {

// Implementation coming soon

} // namespace luma
```

#### HardwareAccelerator.h

```h
#pragma once

namespace luma {

class HardwareAccelerator {
    // Implementation coming soon
};

} // namespace luma
```

### src/core

#### Configuration.cpp

```cpp
#include "Configuration.h"

namespace luma {

// Implementation coming soon

} // namespace luma
```

#### Configuration.h

```h
#pragma once

namespace luma {

class Configuration {
    // Implementation coming soon
};

} // namespace luma
```

#### CorePipeline.cpp

```cpp
#include <luma/core/CoreApi.h>
#include <iostream>

// Include platform detection
#include <luma/platform/PlatformDetection.h>

#ifdef LUMA_PLATFORM_MACOS
#include "../platform/macos/PlatformMac.h"
#endif

namespace luma {

CorePipeline* CorePipeline::create() {
#ifdef LUMA_PLATFORM_MACOS
    std::cout << "Creating PlatformMac instance" << std::endl;
    return new PlatformMac();
#else
    std::cerr << "Platform not supported. Current platform: ";

    // Check using compiler-defined macros instead of CMake variables
#if defined(__APPLE__)
    std::cerr << "Apple (but LUMA_PLATFORM_MACOS not defined)";
#elif defined(_WIN32)
    std::cerr << "Windows";
#elif defined(__linux__)
    std::cerr << "Linux";
#else
    std::cerr << "Unknown";
#endif
    std::cerr << std::endl;
    return nullptr;
#endif
}

} // namespace luma
```

#### CorePipelineImpl.cpp

```cpp
#include "CorePipelineImpl.h"
#include "../network/UdpReceiver.h"
#include "../network/H264Parser.h"
#include <iostream>
#include "../codec/H264Decoder.h"

namespace luma
{

    CorePipelineImpl::CorePipelineImpl()
        : m_udpReceiver(std::make_unique<UdpReceiver>()),
          m_h264Parser(std::make_unique<H264Parser>()),
          m_h264Decoder(std::make_unique<H264Decoder>()) // Initialize decoder here
    {
        m_h264Parser->setNalUnitCallback([this](const std::vector<uint8_t> &nalUnit, uint64_t timestamp)
                                         { onNalUnitReceived(nalUnit, timestamp); });

        std::cout << "CorePipelineImpl created" << std::endl;
    }

    CorePipelineImpl::~CorePipelineImpl()
    {
        stopStream();
        std::cout << "CorePipelineImpl destroyed" << std::endl;
    }

    bool CorePipelineImpl::initialize()
    {
        if (!m_h264Decoder->initialize())
        {
            std::cerr << "❌ Failed to initialize H.264 decoder" << std::endl;
            return false;
        }
        std::cout << "✅ H264Decoder initialized successfully" << std::endl;
        std::cout << "CorePipelineImpl initialized" << std::endl;
        return true;
    }

    void CorePipelineImpl::startStream(const char *ip, uint16_t port)
    {
        if (m_state != StreamState::Stopped)
        {
            std::cerr << "Stream already running" << std::endl;
            return;
        }

        std::cout << "Starting stream from " << ip << ":" << port << std::endl;
        m_state = StreamState::Receiving;

        // Start UDP receiver
        if (!m_udpReceiver->start(port, [this](const std::vector<uint8_t> &data)
                                  { onUdpDataReceived(data); }))
        {
            std::cerr << "Failed to start UDP receiver" << std::endl;
            m_state = StreamState::Error;
            return;
        }

        std::cout << "Stream started successfully" << std::endl;
    }

    void CorePipelineImpl::stopStream()
    {
        if (m_state == StreamState::Stopped)
            return;

        std::cout << "Stopping stream" << std::endl;
        m_udpReceiver->stop();
        m_h264Parser->reset();
        m_state = StreamState::Stopped;
        m_frameCount = 0;

        std::cout << "Stream stopped" << std::endl;
    }

    StreamState CorePipelineImpl::getState() const
    {
        return m_state;
    }

    void CorePipelineImpl::setFrameCallback(FrameCallback callback, void *userdata)
    {
        m_frameCallback = callback;
        m_userdata = userdata;
        std::cout << "Frame callback set" << std::endl;
    }

    void CorePipelineImpl::onUdpDataReceived(const std::vector<uint8_t> &data)
    {
        if (m_state != StreamState::Receiving)
            return;

        static size_t totalBytes = 0;
        static size_t packetCount = 0;
        totalBytes += data.size();
        packetCount++;

        // Enhanced logging for first packet to see ALL NAL units
        if (packetCount == 1)
        {
            std::cout << "🔍 FIRST PACKET ANALYSIS - " << data.size() << " bytes" << std::endl;
            std::cout << "   Full packet hex: ";
            for (int i = 0; i < std::min(64, (int)data.size()); i++)
            {
                printf("%02x ", data[i]);
            }
            printf("\n");

            // Look for all start codes in the first packet
            size_t startCodeCount = 0;
            for (size_t i = 0; i < data.size() - 3; i++)
            {
                if (data[i] == 0x00 && data[i + 1] == 0x00 && data[i + 2] == 0x00 && data[i + 3] == 0x01)
                {
                    startCodeCount++;
                    uint8_t nalType = (i + 4 < data.size()) ? (data[i + 4] & 0x1F) : 0;
                    std::cout << "   Start code #" << startCodeCount << " at position " << i
                              << " -> NAL type: " << (int)nalType << std::endl;
                }
            }
            std::cout << "   Total start codes found: " << startCodeCount << std::endl;
        }

        // Parse H.264 data
        static uint64_t timestamp = 0;
        m_h264Parser->parseData(data, timestamp++);
    }

    void CorePipelineImpl::onNalUnitReceived(const std::vector<uint8_t> &nalUnit, uint64_t timestamp)
    {
        if (nalUnit.empty())
            return;

        m_frameCount++;

        // Get NAL unit type (first byte after start code, lower 5 bits)
        uint8_t nalType = nalUnit[0] & 0x1F;

        const char *nalTypeName = "UNKNOWN";
        switch (nalType)
        {
        case 1:
            nalTypeName = "SLICE";
            break;
        case 5:
            nalTypeName = "IDR";
            break;
        case 6:
            nalTypeName = "SEI";
            break;
        case 7:
            nalTypeName = "SPS";
            break;
        case 8:
            nalTypeName = "PPS";
            break;
        case 9:
            nalTypeName = "AUD";
            break;
        }

        std::cout << "🎯 CorePipeline: NAL Unit #" << m_frameCount << ": " << nalTypeName
                  << " (" << static_cast<int>(nalType) << "), "
                  << nalUnit.size() << " bytes" << std::endl;

        // Handle different NAL unit types
        switch (nalType)
        {
        case 7: // SPS
            m_spsData = nalUnit;
            std::cout << "💾 Stored SPS (" << nalUnit.size() << " bytes)" << std::endl;
            break;

        case 8: // PPS
            m_ppsData = nalUnit;
            std::cout << "💾 Stored PPS (" << nalUnit.size() << " bytes)" << std::endl;
            break;

        case 5: // IDR frame (keyframe)
            std::cout << "🚀 ATTEMPTING DECODE: IDR frame, " << nalUnit.size() << " bytes" << std::endl;

            if (m_h264Decoder && m_h264Decoder->isInitialized())
            {
                std::vector<uint8_t> decodedFrame;
                int width, height;

                // Use the new method that combines SPS/PPS with the frame
                bool success = m_h264Decoder->decodeFrameWithSpsPps(
                    m_spsData.data(), m_spsData.size(),
                    m_ppsData.data(), m_ppsData.size(),
                    nalUnit.data(), nalUnit.size(),
                    decodedFrame, width, height);

                if (success)
                {
                    std::cout << "🎉 DECODE SUCCESS: Frame #" << m_frameCount << ": "
                              << width << "x" << height << " (" << decodedFrame.size() << " bytes RGBA)" << std::endl;

                    if (m_frameCallback)
                    {
                        m_frameCallback(decodedFrame.data(), width, height, m_userdata);
                    }
                }
                else
                {
                    std::cout << "❌ DECODE FAILED: " << nalTypeName << " frame" << std::endl;
                }
            }
            else
            {
                std::cout << "⚠️  Decoder not ready" << std::endl;
            }
            break;

        case 1: // Non-IDR frame
            std::cout << "📹 SLICE frame, " << nalUnit.size() << " bytes (not decoding slices yet)" << std::endl;
            break;

        default:
            std::cout << "🔍 Other NAL type: " << nalTypeName << std::endl;
            break;
        }
    }

} // namespace luma
```

#### CorePipelineImpl.h

```h
#pragma once

#include <luma/core/CoreApi.h>
#include <memory>
#include <atomic>
#include <vector>
#include <vector>
#include <memory>

// Forward declarations
namespace luma
{
    class UdpReceiver;
    class H264Parser;
    class H264Decoder;
}

namespace luma
{

    class CorePipelineImpl
    {
    public:
        CorePipelineImpl();
        ~CorePipelineImpl();

        bool initialize();
        void startStream(const char *ip, uint16_t port);
        void stopStream();
        StreamState getState() const;

        void setFrameCallback(FrameCallback callback, void *userdata);

    private:
        void onUdpDataReceived(const std::vector<uint8_t> &data);
        void onNalUnitReceived(const std::vector<uint8_t> &nalUnit, uint64_t timestamp);

        std::unique_ptr<UdpReceiver> m_udpReceiver;
        std::unique_ptr<H264Parser> m_h264Parser;

        std::atomic<StreamState> m_state{StreamState::Stopped};
        FrameCallback m_frameCallback{nullptr};
        void *m_userdata{nullptr};

        uint64_t m_frameCount{0};

        std::unique_ptr<H264Decoder> m_h264Decoder;
        bool m_hasSpsPps = false;
        std::vector<uint8_t> m_spsData;
        std::vector<uint8_t> m_ppsData;
    };

} // namespace luma
```

#### StreamReceiver.cpp

```cpp
#include "StreamReceiver.h"

namespace luma {

// Implementation coming soon

} // namespace luma
```

#### StreamReceiver.h

```h
#pragma once

namespace luma {

class StreamReceiver {
    // Implementation coming soon
};

} // namespace luma
```

### src/network

#### H264Parser.cpp

```cpp
#include "H264Parser.h"
#include <iostream>
#include <cstring>

namespace luma
{

    H264Parser::H264Parser()
    {
        m_buffer.reserve(1024 * 1024); // 1MB initial buffer
    }

    void H264Parser::setNalUnitCallback(NalUnitCallback callback)
    {
        m_nalCallback = callback;
    }

    void H264Parser::parseData(const std::vector<uint8_t> &data, uint64_t timestamp)
    {
        if (data.empty())
            return;

        m_totalBytesProcessed += data.size();

        // Append new data to buffer
        size_t oldSize = m_buffer.size();
        m_buffer.resize(oldSize + data.size());
        std::memcpy(m_buffer.data() + oldSize, data.data(), data.size());

        // Process NAL units in the buffer
        findAndProcessNalUnits(m_buffer.data(), m_buffer.size(), timestamp);
    }

    void H264Parser::reset()
    {
        m_buffer.clear();
        m_nalUnitCount = 0;
        m_totalBytesProcessed = 0;
    }

    void H264Parser::findAndProcessNalUnits(const uint8_t *data, size_t size, uint64_t timestamp)
    {
        size_t start = 0;
        size_t nalStart = 0;
        bool foundNal = false;

        // DEBUG: For first few packets, log all start codes
        static int packetCount = 0;
        packetCount++;

        if (packetCount <= 3)
        {
            std::cout << "🔍 H264Parser: Packet #" << packetCount << " - " << size << " bytes" << std::endl;

            // Count start codes
            int startCodeCount = 0;
            for (size_t i = 0; i < size - 3; i++)
            {
                if (isStartCode(data, size, i))
                {
                    startCodeCount++;
                    uint8_t nalType = (i + 4 < size) ? (data[i + 4] & 0x1F) : 0;
                    std::cout << "   Start code " << startCodeCount << " at " << i
                              << " -> NAL type: " << (int)nalType << std::endl;
                    // Skip this start code in the main loop
                    if (isStartCode(data, size, i + 3))
                        i += 2; // 3-byte code
                    else if (isStartCode(data, size, i + 4))
                        i += 3; // 4-byte code
                }
            }
            std::cout << "   Total start codes: " << startCodeCount << std::endl;
        }

        while (start < size - 3)
        {
            // Look for start code: 0x000001 or 0x00000001
            if (isStartCode(data, size, start))
            {
                // If we found a start code and we have a previous NAL unit
                if (nalStart != 0 && start > nalStart)
                {
                    // Extract NAL unit (without start code)
                    size_t nalSize = start - nalStart;
                    std::vector<uint8_t> nalUnit(data + nalStart, data + start);

                    // Get NAL type for logging
                    uint8_t nalType = nalUnit.empty() ? 0 : (nalUnit[0] & 0x1F);

                    std::cout << "🎯 H264Parser: Found NAL unit #" << (m_nalUnitCount + 1)
                              << " - Type: " << (int)nalType << ", Size: " << nalSize << " bytes" << std::endl;

                    if (m_nalCallback)
                    {
                        m_nalCallback(nalUnit, timestamp);
                    }
                    m_nalUnitCount++;
                    foundNal = true;
                }

                // Skip the start code
                if (start + 4 < size && data[start] == 0x00 && data[start + 1] == 0x00 &&
                    data[start + 2] == 0x00 && data[start + 3] == 0x01)
                {
                    start += 4;
                }
                else
                {
                    start += 3;
                }

                nalStart = start;
            }
            else
            {
                start++;
            }
        }

        // Handle the last NAL unit in the buffer
        if (nalStart < size && nalStart != 0)
        {
            size_t nalSize = size - nalStart;
            std::vector<uint8_t> nalUnit(data + nalStart, data + size);

            // Get NAL type for logging
            uint8_t nalType = nalUnit.empty() ? 0 : (nalUnit[0] & 0x1F);

            std::cout << "🎯 H264Parser: Found FINAL NAL unit #" << (m_nalUnitCount + 1)
                      << " - Type: " << (int)nalType << ", Size: " << nalSize << " bytes" << std::endl;

            if (m_nalCallback)
            {
                m_nalCallback(nalUnit, timestamp);
            }
            m_nalUnitCount++;
            foundNal = true;

            // Clear buffer since we processed everything
            m_buffer.clear();
        }
        else if (nalStart == 0 && !foundNal)
        {
            // No NAL units found in this data - keep it in buffer for next time
            std::cout << "⚠️  H264Parser: No complete NAL units found, keeping " << size << " bytes in buffer" << std::endl;
        }
    }

    bool H264Parser::isStartCode(const uint8_t *data, size_t size, size_t pos)
    {
        if (pos + 2 >= size)
            return false;

        // Check for 3-byte start code: 0x000001
        if (data[pos] == 0x00 && data[pos + 1] == 0x00 && data[pos + 2] == 0x01)
        {
            return true;
        }

        // Check for 4-byte start code: 0x00000001
        if (pos + 3 < size && data[pos] == 0x00 && data[pos + 1] == 0x00 &&
            data[pos + 2] == 0x00 && data[pos + 3] == 0x01)
        {
            return true;
        }

        return false;
    }

} // namespace luma
```

#### H264Parser.h

```h
#pragma once

#include <cstdint>
#include <vector>
#include <functional>

namespace luma {

class H264Parser {
public:
    using NalUnitCallback = std::function<void(const std::vector<uint8_t>& nalUnit, uint64_t timestamp)>;

    H264Parser();

    void setNalUnitCallback(NalUnitCallback callback);
    void parseData(const std::vector<uint8_t>& data, uint64_t timestamp = 0);
    void reset();

    // Statistics
    size_t getNalUnitCount() const { return m_nalUnitCount; }
    size_t getTotalBytesProcessed() const { return m_totalBytesProcessed; }

private:
    void findAndProcessNalUnits(const uint8_t* data, size_t size, uint64_t timestamp);
    bool isStartCode(const uint8_t* data, size_t size, size_t pos);

    NalUnitCallback m_nalCallback;
    std::vector<uint8_t> m_buffer;
    size_t m_nalUnitCount{0};
    size_t m_totalBytesProcessed{0};
};

} // namespace luma
```

#### UdpReceiver.cpp

```cpp
#include "UdpReceiver.h"
#include <iostream>
#include <system_error>

// Platform-specific includes
#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib")
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <unistd.h>
    #include <arpa/inet.h>
#endif

namespace luma {

UdpReceiver::UdpReceiver() {
#ifdef _WIN32
    static bool winsockInitialized = false;
    if (!winsockInitialized) {
        WSADATA wsaData;
        if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
            throw std::runtime_error("Failed to initialize Winsock");
        }
        winsockInitialized = true;
    }
#endif
}

UdpReceiver::~UdpReceiver() {
    stop();
}

bool UdpReceiver::start(uint16_t port, DataCallback callback) {
    if (m_running) {
        std::cerr << "UDP receiver already running" << std::endl;
        return false;
    }

    m_socket = socket(AF_INET, SOCK_DGRAM, 0);
    if (m_socket < 0) {
        std::cerr << "Failed to create socket" << std::endl;
        return false;
    }

    // Set socket options
    int enable = 1;
#ifdef _WIN32
    setsockopt(m_socket, SOL_SOCKET, SO_REUSEADDR, (const char*)&enable, sizeof(enable));
#else
    setsockopt(m_socket, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(enable));
    setsockopt(m_socket, SOL_SOCKET, SO_REUSEPORT, &enable, sizeof(enable));
#endif

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(port);

    if (bind(m_socket, (sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
        std::cerr << "Failed to bind to port " << port << std::endl;
#ifdef _WIN32
        closesocket(m_socket);
#else
        close(m_socket);
#endif
        return false;
    }

    m_port = port;
    m_callback = callback;
    m_running = true;
    m_shouldStop = false;

    m_receiverThread = std::thread(&UdpReceiver::run, this);

    std::cout << "UDP receiver started on port " << port << std::endl;
    return true;
}

void UdpReceiver::stop() {
    if (!m_running) return;

    m_shouldStop = true;
    m_running = false;

    // Force socket to wake up
    if (m_socket != -1) {
        sockaddr_in tempAddr{};
        tempAddr.sin_family = AF_INET;
        tempAddr.sin_addr.s_addr = inet_addr("127.0.0.1");
        tempAddr.sin_port = htons(m_port);

        // Send a dummy packet to wake up recvfrom
        sendto(m_socket, "X", 1, 0, (sockaddr*)&tempAddr, sizeof(tempAddr));

#ifdef _WIN32
        closesocket(m_socket);
#else
        close(m_socket);
#endif
        m_socket = -1;
    }

    if (m_receiverThread.joinable()) {
        m_receiverThread.join();
    }

    std::cout << "UDP receiver stopped" << std::endl;
}

bool UdpReceiver::isRunning() const {
    return m_running;
}

uint16_t UdpReceiver::getPort() const {
    return m_port;
}

void UdpReceiver::run() {
    const size_t bufferSize = 65536; // Max UDP packet size
    std::vector<uint8_t> buffer(bufferSize);

    sockaddr_in clientAddr{};
#ifdef _WIN32
    int clientAddrLen = sizeof(clientAddr);
#else
    socklen_t clientAddrLen = sizeof(clientAddr);
#endif

    std::cout << "UDP receiver thread started" << std::endl;

    while (m_running && !m_shouldStop) {
        ssize_t bytesReceived = recvfrom(
            m_socket,
            reinterpret_cast<char*>(buffer.data()),
            bufferSize,
            0,
            (sockaddr*)&clientAddr,
            &clientAddrLen
        );

        if (bytesReceived < 0) {
            if (m_shouldStop) {
                break; // Expected when stopping
            }
            std::cerr << "recvfrom error" << std::endl;
            continue;
        }

        if (bytesReceived > 0 && m_callback) {
            std::vector<uint8_t> data(buffer.begin(), buffer.begin() + bytesReceived);
            m_callback(data);
        }
    }

    std::cout << "UDP receiver thread exiting" << std::endl;
}

} // namespace luma
```

#### UdpReceiver.h

```h
#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <thread>
#include <atomic>
#include <vector>

namespace luma {

class UdpReceiver {
public:
    using DataCallback = std::function<void(const std::vector<uint8_t>& data)>;

    UdpReceiver();
    ~UdpReceiver();

    bool start(uint16_t port, DataCallback callback);
    void stop();
    bool isRunning() const;
    uint16_t getPort() const;

private:
    void run();

    std::thread m_receiverThread;
    std::atomic<bool> m_running{false};
    std::atomic<bool> m_shouldStop{false};
    int m_socket{-1};
    uint16_t m_port{0};
    DataCallback m_callback;
};

} // namespace luma
```

### src/output

#### FileWriter.cpp

```cpp
// empty
```

#### VirtualCamera.cpp

```cpp
// empty
```

### src/platform/common

#### FFmpegDecoder.cpp

```cpp
// empty
```

#### PlatformBase.cpp

```cpp
#include "PlatformBase.h"

namespace luma {

// Implementation coming soon

} // namespace luma
```

#### PlatformBase.h

```h
#pragma once

namespace luma {

class PlatformBase {
    // Implementation coming soon
};

} // namespace luma
```

### src/platform/interfaces

#### IHardwareContext.h

```h
// empty
```

#### IPlatformNetwork.h

```h
// empty
```

#### IVirtualCamera.h

```h
// empty
```

### src/platform/linux

#### PlatformLinux.cpp

```cpp
// empty
```

#### PlatformLinux.h

```h
// empty
```

#### VAAPIContext.cpp

```cpp
// empty
```

#### VAAPIContext.h

```h
// empty
```

#### VirtualCameraLinux.cpp

```cpp
// empty
```

#### VirtualCameraLinux.h

```h
// empty
```

### src/platform/macos

#### CmakeLists.txt

```txt
# macOS-specific source files
target_sources(luma-core PRIVATE
    src/platform/macos/PlatformMac.cpp
    src/platform/macos/VirtualCameraMac.cpp
)

# macOS frameworks
find_library(COCOA Cocoa)
find_library(CORE_FOUNDATION CoreFoundation)
find_library(CORE_VIDEO CoreVideo)
find_library(CORE_MEDIA CoreMedia)
find_library(VIDEO_TOOLBOX VideoToolbox)

target_link_libraries(luma-core PRIVATE
    ${COCOA}
    ${CORE_FOUNDATION}
    ${CORE_VIDEO}
    ${CORE_MEDIA}
    ${VIDEO_TOOLBOX}
)

# Include directories
target_include_directories(luma-core PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/src/platform/macos
)
```

#### MetalContext.cpp

```cpp
// empty
```

#### MetalContext.h

```h
// empty
```

#### PlatformMac.cpp

```cpp
#include "PlatformMac.h"
#include <iostream>

namespace luma
{

    // Static wrapper function for the callback
    static void onFrameDecodedStatic(const uint8_t *data, uint32_t width, uint32_t height, void *userdata)
    {
        PlatformMac *platform = static_cast<PlatformMac *>(userdata);
        if (platform)
        {
            // Call a public method or use friend access
            // For now, we'll need to make onFrameDecoded public or use a different approach
            // Let's create a public method to handle this
            platform->handleDecodedFrame(data, width, height);
        }
    }

    PlatformMac::PlatformMac()
    {
        std::cout << "PlatformMac created" << std::endl;
    }

    PlatformMac::~PlatformMac()
    {
        std::cout << "PlatformMac destroyed" << std::endl;
    }

    bool PlatformMac::initialize()
    {
        // Initialize virtual camera with default resolution
        if (!m_virtualCamera.initialize(1920, 1080, 30))
        {
            std::cerr << "Failed to initialize virtual camera" << std::endl;
            // Continue without virtual camera
        }

        // Set frame callback using static wrapper
        m_impl.setFrameCallback(onFrameDecodedStatic, this);

        return m_impl.initialize();
    }

    void PlatformMac::startStream(const char *ip, uint16_t port)
    {
        // Start virtual camera first
        if (!m_virtualCamera.start())
        {
            std::cerr << "Failed to start virtual camera" << std::endl;
        }

        m_impl.startStream(ip, port);
    }

    void PlatformMac::stopStream()
    {
        m_virtualCamera.stop();
        m_impl.stopStream();
    }

    StreamState PlatformMac::getState() const
    {
        return m_impl.getState();
    }

    void PlatformMac::setFrameCallback(FrameCallback callback, void *userdata)
    {
        m_impl.setFrameCallback(callback, userdata);
    }

    // Public method to handle decoded frames
    void PlatformMac::handleDecodedFrame(const uint8_t *data, uint32_t width, uint32_t height)
    {
        // Forward decoded frames to virtual camera
        m_virtualCamera.pushFrame(data, width, height);

        // You could also forward to the user callback if needed
        // if (m_userCallback) {
        //     m_userCallback(data, width, height, m_userdata);
        // }
    }

    void PlatformMac::onFrameDecoded(const uint8_t *data, uint32_t width, uint32_t height)
    {
        // Forward decoded frames to virtual camera
        m_virtualCamera.pushFrame(data, width, height);

        // You could also forward to the user callback if needed
        // if (m_userCallback) {
        //     m_userCallback(data, width, height, m_userdata);
        // }
    }

} // namespace luma
```

#### PlatformMac.h

```h
#pragma once
#include <luma/core/CoreApi.h>
#include "../../core/CorePipelineImpl.h"
#include "VirtualCameraMac.h"

namespace luma
{

    class PlatformMac : public CorePipeline
    {
    public:
        PlatformMac();
        ~PlatformMac() override;

        bool initialize() override;
        void startStream(const char *ip, uint16_t port) override; // Changed to uint16_t
        void stopStream() override;
        StreamState getState() const override;

        void setFrameCallback(FrameCallback callback, void *userdata) override;
        void handleDecodedFrame(const uint8_t *data, uint32_t width, uint32_t height);

    private:
        void onFrameDecoded(const uint8_t *data, uint32_t width, uint32_t height);

        CorePipelineImpl m_impl;
        VirtualCameraMac m_virtualCamera;

        // Store user callback if needed
        FrameCallback m_userCallback{nullptr};
        void *m_userdata{nullptr};
    };

} // namespace luma
```

#### VirtualCameraMac.cpp

```cpp
#include "VirtualCameraMac.h"
#include <iostream>
#include <chrono>
#include <thread>

namespace luma
{

    VirtualCameraMac::VirtualCameraMac()
    {
        std::cout << "VirtualCameraMac created" << std::endl;
    }

    VirtualCameraMac::~VirtualCameraMac()
    {
        stop();
        cleanup();
        std::cout << "VirtualCameraMac destroyed" << std::endl;
    }

    bool VirtualCameraMac::initialize(uint32_t width, uint32_t height, uint32_t fps)
    {
        m_width = width;
        m_height = height;
        m_fps = fps;

        std::cout << "VirtualCameraMac initialized: " << width << "x" << height << "@" << fps << "fps" << std::endl;
        std::cout << "NOTE: Virtual camera output will be implemented in next phase" << std::endl;

        m_initialized = true;
        return true;
    }

    bool VirtualCameraMac::start()
    {
        if (!m_initialized)
        {
            return false;
        }

        m_running = true;
        m_frameCount = 0;

        std::cout << "VirtualCameraMac started - ready to receive frames" << std::endl;
        std::cout << "Virtual camera would appear as: " << getDeviceName() << std::endl;

        return true;
    }

    void VirtualCameraMac::stop()
    {
        if (!m_running)
            return;

        m_running = false;
        std::cout << "VirtualCameraMac stopped. Processed " << m_frameCount << " frames" << std::endl;
    }

    bool VirtualCameraMac::pushFrame(const uint8_t *rgbaData, uint32_t width, uint32_t height)
    {
        if (!m_running || !rgbaData)
            return false;

        m_frameCount++;

        // Log first few frames and then periodically
        if (m_frameCount <= 10 || m_frameCount % 30 == 0)
        {
            std::cout << "VirtualCameraMac: Frame #" << m_frameCount
                      << " - " << width << "x" << height
                      << " (" << (width * height * 4) << " bytes RGBA)" << std::endl;

            // Log some pixel data for verification
            if (m_frameCount <= 5 && rgbaData)
            {
                std::cout << "  First pixel: R=" << (int)rgbaData[0]
                          << " G=" << (int)rgbaData[1]
                          << " B=" << (int)rgbaData[2]
                          << " A=" << (int)rgbaData[3] << std::endl;
            }
        }

        // TODO: Implement actual virtual camera output using:
        // - CoreMediaIO/DAL plugin for system-wide virtual camera
        // - Syphon for inter-app video sharing
        // - NDI for network video

        return true;
    }

    void VirtualCameraMac::cleanup()
    {
        m_initialized = false;
    }

} // namespace luma
```

#### VirtualCameraMac.h

```h
#pragma once
#include <cstdint>
#include <vector>
#include <string>
#include <atomic>

namespace luma
{

    class VirtualCameraMac
    {
    public:
        VirtualCameraMac();
        ~VirtualCameraMac();

        bool initialize(uint32_t width, uint32_t height, uint32_t fps);
        bool start();
        void stop();
        bool pushFrame(const uint8_t *rgbaData, uint32_t width, uint32_t height);

        bool isRunning() const { return m_running; }
        std::string getDeviceName() const { return "Luma Virtual Camera"; }

    private:
        bool createVirtualDevice();
        void cleanup();

        std::atomic<bool> m_running{false};
        std::atomic<bool> m_initialized{false};

        uint32_t m_width = 0;
        uint32_t m_height = 0;
        uint32_t m_fps = 30;

        // For now, we'll log frames. Replace with actual virtual camera implementation
        size_t m_frameCount = 0;
    };

} // namespace luma
```

### src/platform/windows

#### D3D11Context.cpp

```cpp
// empty
```

#### D3D11Context.h

```h
// empty
```

#### PlatformWindows.cpp

```cpp
// empty
```

#### PlatformWindows.h

```h
// empty
```

#### VirtualCameraWindows.cpp

```cpp
// empty
```

#### VirtualCameraWindows.h

```h
// empty
```

### tests/unit

#### test_core.cpp

```cpp
// empty
```

#### test_decoder.cpp

```cpp
// empty
```

#### test_network.cpp

```cpp
// empty
```

### tests/integration

#### test_android_stream.cpp

```cpp
// empty
```

#### test_virtual_camera.cpp

```cpp
// empty
```

### third_party/cmake

#### FindDXVA2.cmake

```cmake
# empty
```

#### FindVAAPI.cmake

```cmake
# empty
```

#### FindVideoToolbox.cmake

```cmake
# empty
```

### third_party/ffmpeg

#### linux/{include,libs}

Folders include and libs inside of linux folder are totally empty

#### macos/{include,libs}

Folders include and libs inside of macos folder are totally empty

#### windows/{include,libs}

Folders include and libs inside of windows folder are totally empty

### examples/simple_receiver

#### CMakeLists.txt

```txt
add_executable(simple_receiver simple_receiver.cpp)
target_link_libraries(simple_receiver PRIVATE luma-core)
```

#### simple_receiver.cpp

```cpp
#include <iostream>
#include <luma/core/CoreApi.h>
#include <thread>
#include <chrono>

int main()
{
    std::cout << "Luma Core Test Receiver" << std::endl;
    std::cout << "This will listen for H.264 stream on UDP port 5000" << std::endl;

    auto pipeline = luma::CorePipeline::create();
    if (!pipeline)
    {
        std::cout << "Failed to create core pipeline" << std::endl;
        return 1;
    }

    if (pipeline->initialize())
    {
        std::cout << "Core pipeline initialized successfully" << std::endl;

        // Set frame callback to see received data
        pipeline->setFrameCallback([](const uint8_t *data, uint32_t width, uint32_t height, void *userdata)
                                   {
    static int frameCount = 0;
    frameCount++;

    if (frameCount % 10 == 0) {
        std::cout << "Decoded frame #" << frameCount
                  << ": " << width << "x" << height << std::endl;
    } }, nullptr);

        // Start listening on port 5000 (ignoring IP for UDP server)
        pipeline->startStream("0.0.0.0", 5000);

        std::cout << "Listening for stream... Press Enter to stop." << std::endl;
        std::cin.get();

        pipeline->stopStream();
    }
    else
    {
        std::cout << "Failed to initialize pipeline" << std::endl;
    }

    delete pipeline;
    return 0;
}
```

### examples/virtual_camera_test

#### CMakeLists.txt

```txt
add_executable(virtual_camera_test virtual_camera_test.cpp)
target_link_libraries(virtual_camera_test PRIVATE luma-core)
```

#### virtual_camera_test.cpp

```cpp
#include <iostream>
#include <luma/core/CoreApi.h>
#include <thread>
#include <chrono>

int main() {
    std::cout << "🎥 Luma Virtual Camera Test" << std::endl;
    std::cout << "============================" << std::endl;
    std::cout << "This test will:" << std::endl;
    std::cout << "1. Receive H.264 stream from Android on UDP port 5000" << std::endl;
    std::cout << "2. Decode frames to RGBA format" << std::endl;
    std::cout << "3. Process frames through virtual camera system" << std::endl;
    std::cout << "4. Log frame information for verification" << std::endl;
    std::cout << std::endl;

    auto pipeline = luma::CorePipeline::create();
    if (!pipeline) {
        std::cout << "❌ Failed to create core pipeline" << std::endl;
        return 1;
    }

    std::cout << "✅ Core pipeline created successfully" << std::endl;

    if (pipeline->initialize()) {
        std::cout << "✅ Core pipeline initialized successfully" << std::endl;

        // Set frame callback to see decoded frames
        pipeline->setFrameCallback([](const uint8_t* data, uint32_t width, uint32_t height, void* userdata) {
            static int frameCount = 0;
            frameCount++;

            if (frameCount <= 10 || frameCount % 30 == 0) {
                std::cout << "🎯 Decoded frame #" << frameCount
                          << ": " << width << "x" << height
                          << " (" << (width * height * 4) << " bytes RGBA)" << std::endl;

                // Log first pixel values for first few frames
                if (frameCount <= 5 && data) {
                    std::cout << "   First pixel - R:" << (int)data[0]
                              << " G:" << (int)data[1]
                              << " B:" << (int)data[2]
                              << " A:" << (int)data[3] << std::endl;
                }
            }
        }, nullptr);

        // Start listening on port 5000
        std::cout << "📡 Starting stream listener on port 5000..." << std::endl;
        pipeline->startStream("0.0.0.0", 5000);

        std::cout << std::endl;
        std::cout << "🎥 Virtual Camera Test Active" << std::endl;
        std::cout << "=============================" << std::endl;
        std::cout << "• Listening for Android stream on UDP port 5000" << std::endl;
        std::cout << "• Frames will be decoded and processed" << std::endl;
        std::cout << "• Virtual camera system is ready" << std::endl;
        std::cout << "• Press Enter to stop..." << std::endl;
        std::cout << std::endl;

        std::cin.get();

        std::cout << "🛑 Stopping virtual camera test..." << std::endl;
        pipeline->stopStream();
    } else {
        std::cout << "❌ Failed to initialize pipeline" << std::endl;
    }

    delete pipeline;
    std::cout << "👋 Virtual camera test completed" << std::endl;
    return 0;
}
```
