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