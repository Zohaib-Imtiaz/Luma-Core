#include <iostream>
#include <luma/core/CoreApi.h>
#include <thread>
#include <chrono>

int main() {
    std::cout << "Luma Core Test Receiver" << std::endl;
    std::cout << "This will listen for H.264 stream on UDP port 5000" << std::endl;
    
    auto pipeline = luma::CorePipeline::create();
    if (!pipeline) {
        std::cout << "Failed to create core pipeline" << std::endl;
        return 1;
    }
    
    if (pipeline->initialize()) {
        std::cout << "Core pipeline initialized successfully" << std::endl;
        
        // Set frame callback to see received data
        pipeline->setFrameCallback([](const uint8_t* data, uint32_t width, uint32_t height, void* userdata) {
            static int frameCount = 0;
            frameCount++;
            
            if (frameCount % 10 == 0) {
                std::cout << "Received frame #" << frameCount 
                          << " (NAL unit: " << width << " bytes)" << std::endl;
            }
        }, nullptr);
        
        // Start listening on port 5000 (ignoring IP for UDP server)
        pipeline->startStream("0.0.0.0", 5000);
        
        std::cout << "Listening for stream... Press Enter to stop." << std::endl;
        std::cin.get();
        
        pipeline->stopStream();
    } else {
        std::cout << "Failed to initialize pipeline" << std::endl;
    }
    
    delete pipeline;
    return 0;
}