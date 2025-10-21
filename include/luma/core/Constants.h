#pragma once
#include <cstdint>
#include <cstddef>

namespace luma {

namespace constants {
    // Network defaults matching Android app
    constexpr const char* DEFAULT_RECEIVER_IP = "192.168.0.101";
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