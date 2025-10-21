#include "UdpReceiver.h"
#include <iostream>
#include <system_error>

// Platform-specific includes
#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib")
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <unistd.h>
    #include <arpa/inet.h>
#endif

namespace luma {

UdpReceiver::UdpReceiver() {
#ifdef _WIN32
    static bool winsockInitialized = false;
    if (!winsockInitialized) {
        WSADATA wsaData;
        if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
            throw std::runtime_error("Failed to initialize Winsock");
        }
        winsockInitialized = true;
    }
#endif
}

UdpReceiver::~UdpReceiver() {
    stop();
}

bool UdpReceiver::start(uint16_t port, DataCallback callback) {
    if (m_running) {
        std::cerr << "UDP receiver already running" << std::endl;
        return false;
    }

    m_socket = socket(AF_INET, SOCK_DGRAM, 0);
    if (m_socket < 0) {
        std::cerr << "Failed to create socket" << std::endl;
        return false;
    }

    // Set socket options
    int enable = 1;
#ifdef _WIN32
    setsockopt(m_socket, SOL_SOCKET, SO_REUSEADDR, (const char*)&enable, sizeof(enable));
#else
    setsockopt(m_socket, SOL_SOCKET, SO_REUSEADDR, &enable, sizeof(enable));
    setsockopt(m_socket, SOL_SOCKET, SO_REUSEPORT, &enable, sizeof(enable));
#endif

    sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    serverAddr.sin_port = htons(port);

    if (bind(m_socket, (sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
        std::cerr << "Failed to bind to port " << port << std::endl;
#ifdef _WIN32
        closesocket(m_socket);
#else
        close(m_socket);
#endif
        return false;
    }

    m_port = port;
    m_callback = callback;
    m_running = true;
    m_shouldStop = false;
    
    m_receiverThread = std::thread(&UdpReceiver::run, this);
    
    std::cout << "UDP receiver started on port " << port << std::endl;
    return true;
}

void UdpReceiver::stop() {
    if (!m_running) return;
    
    m_shouldStop = true;
    m_running = false;
    
    // Force socket to wake up
    if (m_socket != -1) {
        sockaddr_in tempAddr{};
        tempAddr.sin_family = AF_INET;
        tempAddr.sin_addr.s_addr = inet_addr("127.0.0.1");
        tempAddr.sin_port = htons(m_port);
        
        // Send a dummy packet to wake up recvfrom
        sendto(m_socket, "X", 1, 0, (sockaddr*)&tempAddr, sizeof(tempAddr));
        
#ifdef _WIN32
        closesocket(m_socket);
#else
        close(m_socket);
#endif
        m_socket = -1;
    }
    
    if (m_receiverThread.joinable()) {
        m_receiverThread.join();
    }
    
    std::cout << "UDP receiver stopped" << std::endl;
}

bool UdpReceiver::isRunning() const {
    return m_running;
}

uint16_t UdpReceiver::getPort() const {
    return m_port;
}

void UdpReceiver::run() {
    const size_t bufferSize = 65536; // Max UDP packet size
    std::vector<uint8_t> buffer(bufferSize);
    
    sockaddr_in clientAddr{};
#ifdef _WIN32
    int clientAddrLen = sizeof(clientAddr);
#else
    socklen_t clientAddrLen = sizeof(clientAddr);
#endif

    std::cout << "UDP receiver thread started" << std::endl;
    
    while (m_running && !m_shouldStop) {
        ssize_t bytesReceived = recvfrom(
            m_socket, 
            reinterpret_cast<char*>(buffer.data()), 
            bufferSize, 
            0,
            (sockaddr*)&clientAddr, 
            &clientAddrLen
        );

        if (bytesReceived < 0) {
            if (m_shouldStop) {
                break; // Expected when stopping
            }
            std::cerr << "recvfrom error" << std::endl;
            continue;
        }

        if (bytesReceived > 0 && m_callback) {
            std::vector<uint8_t> data(buffer.begin(), buffer.begin() + bytesReceived);
            m_callback(data);
        }
    }
    
    std::cout << "UDP receiver thread exiting" << std::endl;
}

} // namespace luma