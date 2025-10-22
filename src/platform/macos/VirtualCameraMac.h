#pragma once
#include <cstdint>
#include <vector>
#include <string>
#include <atomic>

namespace luma
{

    class VirtualCameraMac
    {
    public:
        VirtualCameraMac();
        ~VirtualCameraMac();

        bool initialize(uint32_t width, uint32_t height, uint32_t fps);
        bool start();
        void stop();
        bool pushFrame(const uint8_t *rgbaData, uint32_t width, uint32_t height);

        bool isRunning() const { return m_running; }
        std::string getDeviceName() const { return "Luma Virtual Camera"; }

    private:
        bool createVirtualDevice();
        void cleanup();

        std::atomic<bool> m_running{false};
        std::atomic<bool> m_initialized{false};

        uint32_t m_width = 0;
        uint32_t m_height = 0;
        uint32_t m_fps = 30;

        // For now, we'll log frames. Replace with actual virtual camera implementation
        size_t m_frameCount = 0;
    };

} // namespace luma