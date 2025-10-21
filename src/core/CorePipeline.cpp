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