#include "CorePipelineImpl.h"
#include "../network/UdpReceiver.h"
#include "../network/H264Parser.h"
#include <iostream>

namespace luma {

CorePipelineImpl::CorePipelineImpl() 
    : m_udpReceiver(std::make_unique<UdpReceiver>())
    , m_h264Parser(std::make_unique<H264Parser>()) {
    
    // Set up the parser callback
    m_h264Parser->setNalUnitCallback([this](const std::vector<uint8_t>& nalUnit, uint64_t timestamp) {
        onNalUnitReceived(nalUnit, timestamp);
    });
    
    std::cout << "CorePipelineImpl created" << std::endl;
}

CorePipelineImpl::~CorePipelineImpl() {
    stopStream();
    std::cout << "CorePipelineImpl destroyed" << std::endl;
}

bool CorePipelineImpl::initialize() {
    std::cout << "CorePipelineImpl initialized" << std::endl;
    return true;
}

void CorePipelineImpl::startStream(const char* ip, uint16_t port) {
    if (m_state != StreamState::Stopped) {
        std::cerr << "Stream already running" << std::endl;
        return;
    }
    
    std::cout << "Starting stream from " << ip << ":" << port << std::endl;
    m_state = StreamState::Receiving;
    
    // Start UDP receiver
    if (!m_udpReceiver->start(port, [this](const std::vector<uint8_t>& data) {
        onUdpDataReceived(data);
    })) {
        std::cerr << "Failed to start UDP receiver" << std::endl;
        m_state = StreamState::Error;
        return;
    }
    
    std::cout << "Stream started successfully" << std::endl;
}

void CorePipelineImpl::stopStream() {
    if (m_state == StreamState::Stopped) return;
    
    std::cout << "Stopping stream" << std::endl;
    m_udpReceiver->stop();
    m_h264Parser->reset();
    m_state = StreamState::Stopped;
    m_frameCount = 0;
    
    std::cout << "Stream stopped" << std::endl;
}

StreamState CorePipelineImpl::getState() const {
    return m_state;
}

void CorePipelineImpl::setFrameCallback(FrameCallback callback, void* userdata) {
    m_frameCallback = callback;
    m_userdata = userdata;
    std::cout << "Frame callback set" << std::endl;
}

void CorePipelineImpl::onUdpDataReceived(const std::vector<uint8_t>& data) {
    if (m_state != StreamState::Receiving) return;
    
    // Parse H.264 data
    static uint64_t timestamp = 0;
    m_h264Parser->parseData(data, timestamp++);
    
    // Simple statistics
    if (m_frameCount % 30 == 0) { // Log every 30 frames
        std::cout << "Received UDP packet: " << data.size() << " bytes, " 
                  << m_h264Parser->getNalUnitCount() << " NAL units total" << std::endl;
    }
}

void CorePipelineImpl::onNalUnitReceived(const std::vector<uint8_t>& nalUnit, uint64_t timestamp) {
    if (nalUnit.empty()) return;
    
    m_frameCount++;
    
    // Get NAL unit type (first byte after start code, lower 5 bits)
    uint8_t nalType = nalUnit[0] & 0x1F;
    
    // Log different NAL unit types
    const char* nalTypeName = "UNKNOWN";
    switch (nalType) {
        case 1: nalTypeName = "SLICE"; break;
        case 5: nalTypeName = "IDR"; break;
        case 6: nalTypeName = "SEI"; break;
        case 7: nalTypeName = "SPS"; break;
        case 8: nalTypeName = "PPS"; break;
        case 9: nalTypeName = "AUD"; break;
    }
    
    if (m_frameCount % 30 == 0) {
        std::cout << "NAL Unit #" << m_frameCount << ": " << nalTypeName 
                  << " (" << static_cast<int>(nalType) << "), " 
                  << nalUnit.size() << " bytes" << std::endl;
    }
    
    // If we have a frame callback, call it with the raw NAL unit for now
    // Later we'll decode and convert to RGB
    if (m_frameCallback) {
        // For now, pass the NAL unit as "frame data"
        // In the next step, we'll decode this to actual video frames
        m_frameCallback(nalUnit.data(), nalUnit.size(), 0, m_userdata);
    }
}

} // namespace luma