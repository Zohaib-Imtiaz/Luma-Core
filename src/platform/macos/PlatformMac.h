#pragma once
#include <luma/core/CoreApi.h>
#include "../../core/CorePipelineImpl.h"
#include "VirtualCameraMac.h"

namespace luma
{

    class PlatformMac : public CorePipeline
    {
    public:
        PlatformMac();
        ~PlatformMac() override;

        bool initialize() override;
        void startStream(const char *ip, uint16_t port) override; // Changed to uint16_t
        void stopStream() override;
        StreamState getState() const override;

        void setFrameCallback(FrameCallback callback, void *userdata) override;
        void handleDecodedFrame(const uint8_t *data, uint32_t width, uint32_t height);

    private:
        void onFrameDecoded(const uint8_t *data, uint32_t width, uint32_t height);

        CorePipelineImpl m_impl;
        VirtualCameraMac m_virtualCamera;

        // Store user callback if needed
        FrameCallback m_userCallback{nullptr};
        void *m_userdata{nullptr};
    };

} // namespace luma