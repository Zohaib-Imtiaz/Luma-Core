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