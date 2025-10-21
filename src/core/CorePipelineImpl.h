#pragma once

#include <luma/core/CoreApi.h>
#include <memory>
#include <atomic>
#include <vector>
#include <vector>
#include <memory>

// Forward declarations
namespace luma
{
    class UdpReceiver;
    class H264Parser;
    class H264Decoder;
}

namespace luma
{

    class CorePipelineImpl
    {
    public:
        CorePipelineImpl();
        ~CorePipelineImpl();

        bool initialize();
        void startStream(const char *ip, uint16_t port);
        void stopStream();
        StreamState getState() const;

        void setFrameCallback(FrameCallback callback, void *userdata);

    private:
        void onUdpDataReceived(const std::vector<uint8_t> &data);
        void onNalUnitReceived(const std::vector<uint8_t> &nalUnit, uint64_t timestamp);

        std::unique_ptr<UdpReceiver> m_udpReceiver;
        std::unique_ptr<H264Parser> m_h264Parser;

        std::atomic<StreamState> m_state{StreamState::Stopped};
        FrameCallback m_frameCallback{nullptr};
        void *m_userdata{nullptr};

        uint64_t m_frameCount{0};

        std::unique_ptr<H264Decoder> m_h264Decoder;
        bool m_hasSpsPps = false;
        std::vector<uint8_t> m_spsData;
        std::vector<uint8_t> m_ppsData;
    };

} // namespace luma