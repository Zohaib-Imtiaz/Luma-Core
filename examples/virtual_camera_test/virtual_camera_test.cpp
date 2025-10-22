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