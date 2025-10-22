#include "PlatformMac.h"
#include <iostream>

namespace luma
{

    // Static wrapper function for the callback
    static void onFrameDecodedStatic(const uint8_t *data, uint32_t width, uint32_t height, void *userdata)
    {
        PlatformMac *platform = static_cast<PlatformMac *>(userdata);
        if (platform)
        {
            // Call a public method or use friend access
            // For now, we'll need to make onFrameDecoded public or use a different approach
            // Let's create a public method to handle this
            platform->handleDecodedFrame(data, width, height);
        }
    }

    PlatformMac::PlatformMac()
    {
        std::cout << "PlatformMac created" << std::endl;
    }

    PlatformMac::~PlatformMac()
    {
        std::cout << "PlatformMac destroyed" << std::endl;
    }

    bool PlatformMac::initialize()
    {
        // Initialize virtual camera with default resolution
        if (!m_virtualCamera.initialize(1920, 1080, 30))
        {
            std::cerr << "Failed to initialize virtual camera" << std::endl;
            // Continue without virtual camera
        }

        // Set frame callback using static wrapper
        m_impl.setFrameCallback(onFrameDecodedStatic, this);

        return m_impl.initialize();
    }

    void PlatformMac::startStream(const char *ip, uint16_t port)
    {
        // Start virtual camera first
        if (!m_virtualCamera.start())
        {
            std::cerr << "Failed to start virtual camera" << std::endl;
        }

        m_impl.startStream(ip, port);
    }

    void PlatformMac::stopStream()
    {
        m_virtualCamera.stop();
        m_impl.stopStream();
    }

    StreamState PlatformMac::getState() const
    {
        return m_impl.getState();
    }

    void PlatformMac::setFrameCallback(FrameCallback callback, void *userdata)
    {
        m_impl.setFrameCallback(callback, userdata);
    }

    // Public method to handle decoded frames
    void PlatformMac::handleDecodedFrame(const uint8_t *data, uint32_t width, uint32_t height)
    {
        // Forward decoded frames to virtual camera
        m_virtualCamera.pushFrame(data, width, height);

        // You could also forward to the user callback if needed
        // if (m_userCallback) {
        //     m_userCallback(data, width, height, m_userdata);
        // }
    }

    void PlatformMac::onFrameDecoded(const uint8_t *data, uint32_t width, uint32_t height)
    {
        // Forward decoded frames to virtual camera
        m_virtualCamera.pushFrame(data, width, height);

        // You could also forward to the user callback if needed
        // if (m_userCallback) {
        //     m_userCallback(data, width, height, m_userdata);
        // }
    }

} // namespace luma