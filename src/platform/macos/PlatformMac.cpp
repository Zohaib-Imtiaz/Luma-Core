#include "PlatformMac.h"
#include <iostream>

namespace luma {

PlatformMac::PlatformMac() {
    std::cout << "PlatformMac created" << std::endl;
}

PlatformMac::~PlatformMac() {
    std::cout << "PlatformMac destroyed" << std::endl;
}

bool PlatformMac::initialize() {
    return m_impl.initialize();
}

void PlatformMac::startStream(const char* ip, uint16_t port) {
    m_impl.startStream(ip, port);
}

void PlatformMac::stopStream() {
    m_impl.stopStream();
}

StreamState PlatformMac::getState() const {
    return m_impl.getState();
}

void PlatformMac::setFrameCallback(FrameCallback callback, void* userdata) {
    m_impl.setFrameCallback(callback, userdata);
}

} // namespace luma