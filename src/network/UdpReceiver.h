#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <thread>
#include <atomic>
#include <vector>

namespace luma {

class UdpReceiver {
public:
    using DataCallback = std::function<void(const std::vector<uint8_t>& data)>;
    
    UdpReceiver();
    ~UdpReceiver();
    
    bool start(uint16_t port, DataCallback callback);
    void stop();
    bool isRunning() const;
    uint16_t getPort() const;

private:
    void run();
    
    std::thread m_receiverThread;
    std::atomic<bool> m_running{false};
    std::atomic<bool> m_shouldStop{false};
    int m_socket{-1};
    uint16_t m_port{0};
    DataCallback m_callback;
};

} // namespace luma