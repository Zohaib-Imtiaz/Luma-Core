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