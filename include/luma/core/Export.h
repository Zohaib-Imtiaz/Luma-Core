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