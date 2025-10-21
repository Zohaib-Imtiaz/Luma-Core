#pragma once
#include "Export.h"
#include "Types.h"

namespace luma {

class LUMA_CORE_API CorePipeline {
public:
    static CorePipeline* create();
    virtual ~CorePipeline() = default;
    
    virtual bool initialize() = 0;
    virtual void startStream(const char* ip, uint16_t port) = 0;
    virtual void stopStream() = 0;
    virtual StreamState getState() const = 0;
    
    virtual void setFrameCallback(FrameCallback callback, void* userdata) = 0;
};

} // namespace luma