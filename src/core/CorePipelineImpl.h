#pragma once

#include <luma/core/CoreApi.h>
#include <memory>
#include <atomic>
#include <vector>

// Forward declarations
namespace luma {
    class UdpReceiver;
    class H264Parser;
}

namespace luma {

class CorePipelineImpl {
public:
    CorePipelineImpl();
    ~CorePipelineImpl();
    
    bool initialize();
    void startStream(const char* ip, uint16_t port);
    void stopStream();
    StreamState getState() const;
    
    void setFrameCallback(FrameCallback callback, void* userdata);

private:
    void onUdpDataReceived(const std::vector<uint8_t>& data);
    void onNalUnitReceived(const std::vector<uint8_t>& nalUnit, uint64_t timestamp);
    
    std::unique_ptr<UdpReceiver> m_udpReceiver;
    std::unique_ptr<H264Parser> m_h264Parser;
    
    std::atomic<StreamState> m_state{StreamState::Stopped};
    FrameCallback m_frameCallback{nullptr};
    void* m_userdata{nullptr};
    
    uint64_t m_frameCount{0};
};

} // namespace luma