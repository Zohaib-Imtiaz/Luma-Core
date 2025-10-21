#pragma once
#include <luma/core/CoreApi.h>
#include "../../core/CorePipelineImpl.h"

namespace luma {

class PlatformMac : public CorePipeline {
public:
    PlatformMac();
    ~PlatformMac() override;
    
    bool initialize() override;
    void startStream(const char* ip, uint16_t port) override;
    void stopStream() override;
    StreamState getState() const override;
    
    void setFrameCallback(FrameCallback callback, void* userdata) override;

private:
    CorePipelineImpl m_impl;
};

} // namespace luma