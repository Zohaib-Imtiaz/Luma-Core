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