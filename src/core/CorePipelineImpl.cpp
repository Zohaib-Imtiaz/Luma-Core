#include "CorePipelineImpl.h"
#include "../network/UdpReceiver.h"
#include "../network/H264Parser.h"
#include <iostream>
#include "../codec/H264Decoder.h"

namespace luma
{

    CorePipelineImpl::CorePipelineImpl()
        : m_udpReceiver(std::make_unique<UdpReceiver>()), m_h264Parser(std::make_unique<H264Parser>()), m_h264Decoder(std::make_unique<H264Decoder>())
    {

        m_h264Parser->setNalUnitCallback([this](const std::vector<uint8_t> &nalUnit, uint64_t timestamp)
                                         { onNalUnitReceived(nalUnit, timestamp); });

        std::cout << "CorePipelineImpl created" << std::endl;
    }

    CorePipelineImpl::~CorePipelineImpl()
    {
        stopStream();
        std::cout << "CorePipelineImpl destroyed" << std::endl;
    }

    bool CorePipelineImpl::initialize()
    {
        if (!m_h264Decoder->initialize())
        {
            std::cerr << "Failed to initialize H.264 decoder" << std::endl;
            return false;
        }
        std::cout << "CorePipelineImpl initialized" << std::endl;
        return true;
    }

    void CorePipelineImpl::startStream(const char *ip, uint16_t port)
    {
        if (m_state != StreamState::Stopped)
        {
            std::cerr << "Stream already running" << std::endl;
            return;
        }

        std::cout << "Starting stream from " << ip << ":" << port << std::endl;
        m_state = StreamState::Receiving;

        // Start UDP receiver
        if (!m_udpReceiver->start(port, [this](const std::vector<uint8_t> &data)
                                  { onUdpDataReceived(data); }))
        {
            std::cerr << "Failed to start UDP receiver" << std::endl;
            m_state = StreamState::Error;
            return;
        }

        std::cout << "Stream started successfully" << std::endl;
    }

    void CorePipelineImpl::stopStream()
    {
        if (m_state == StreamState::Stopped)
            return;

        std::cout << "Stopping stream" << std::endl;
        m_udpReceiver->stop();
        m_h264Parser->reset();
        m_state = StreamState::Stopped;
        m_frameCount = 0;

        std::cout << "Stream stopped" << std::endl;
    }

    StreamState CorePipelineImpl::getState() const
    {
        return m_state;
    }

    void CorePipelineImpl::setFrameCallback(FrameCallback callback, void *userdata)
    {
        m_frameCallback = callback;
        m_userdata = userdata;
        std::cout << "Frame callback set" << std::endl;
    }

    void CorePipelineImpl::onUdpDataReceived(const std::vector<uint8_t> &data)
    {
        if (m_state != StreamState::Receiving)
            return;

        static size_t totalBytes = 0;
        static size_t packetCount = 0;
        totalBytes += data.size();
        packetCount++;

        // Always log the first few packets to verify we're receiving data
        if (packetCount <= 5)
        {
            std::cout << "📦 UDP Packet #" << packetCount << ": " << data.size()
                      << " bytes" << std::endl;

            // Log first 16 bytes to verify format
            if (data.size() >= 8)
            {
                printf("   First 16 bytes: ");
                for (int i = 0; i < 16 && i < data.size(); i++)
                {
                    printf("%02x ", data[i]);
                }
                printf("\n");

                // Check for H.264 start code (0x00000001 or 0x000001)
                if (data.size() >= 4)
                {
                    if (data[0] == 0x00 && data[1] == 0x00 && data[2] == 0x00 && data[3] == 0x01)
                    {
                        std::cout << "   ✅ H.264 4-byte start code detected" << std::endl;
                    }
                    else if (data[0] == 0x00 && data[1] == 0x00 && data[2] == 0x01)
                    {
                        std::cout << "   ✅ H.264 3-byte start code detected" << std::endl;
                    }
                    else
                    {
                        std::cout << "   ❓ Unknown format - no H.264 start code" << std::endl;
                    }
                }
            }
        }
        // Then log every 50th packet
        else if (packetCount % 50 == 0)
        {
            std::cout << "📦 UDP Packet #" << packetCount << ": " << data.size()
                      << " bytes, total: " << totalBytes << " bytes" << std::endl;
        }

        // Parse H.264 data
        static uint64_t timestamp = 0;
        m_h264Parser->parseData(data, timestamp++);
    }

    void CorePipelineImpl::onNalUnitReceived(const std::vector<uint8_t> &nalUnit, uint64_t timestamp)
    {
        if (nalUnit.empty())
            return;

        m_frameCount++;

        // Get NAL unit type (first byte after start code, lower 5 bits)
        uint8_t nalType = nalUnit[0] & 0x1F;

        const char *nalTypeName = "UNKNOWN";
        switch (nalType)
        {
        case 1:
            nalTypeName = "SLICE";
            break;
        case 5:
            nalTypeName = "IDR";
            break;
        case 6:
            nalTypeName = "SEI";
            break;
        case 7:
            nalTypeName = "SPS";
            break;
        case 8:
            nalTypeName = "PPS";
            break;
        case 9:
            nalTypeName = "AUD";
            break;
        }

        // Always log SPS/PPS and first few frames
        if (nalType == 7 || nalType == 8 || m_frameCount <= 10)
        {
            std::cout << "🎯 NAL Unit #" << m_frameCount << ": " << nalTypeName
                      << " (" << static_cast<int>(nalType) << "), "
                      << nalUnit.size() << " bytes" << std::endl;
        }

        // Handle different NAL unit types
        switch (nalType)
        {
        case 7: // SPS
            m_spsData = nalUnit;
            std::cout << "💾 Stored SPS (" << nalUnit.size() << " bytes)" << std::endl;
            break;

        case 8: // PPS
            m_ppsData = nalUnit;
            std::cout << "💾 Stored PPS (" << nalUnit.size() << " bytes)" << std::endl;
            break;

        case 5: // IDR frame (keyframe)
        case 1: // Non-IDR frame
            // Try to decode the frame
            if (m_h264Decoder->isInitialized())
            {
                std::vector<uint8_t> decodedFrame;
                int width, height;

                if (m_h264Decoder->decode(nalUnit.data(), nalUnit.size(), decodedFrame, width, height))
                {
                    // We have a decoded frame!
                    if (m_frameCallback)
                    {
                        m_frameCallback(decodedFrame.data(), width, height, m_userdata);
                    }

                    // Log decoded frames
                    if (m_frameCount <= 10 || m_frameCount % 30 == 0)
                    {
                        std::cout << "🎉 Decoded frame #" << m_frameCount << ": "
                                  << width << "x" << height << std::endl;
                    }
                }
                else
                {
                    if (m_frameCount <= 5)
                    {
                        std::cout << "❌ Failed to decode NAL unit type " << nalTypeName << std::endl;
                    }
                }
            }
            else
            {
                if (m_frameCount <= 5)
                {
                    std::cout << "⚠️  Decoder not initialized, skipping frame" << std::endl;
                }
            }
            break;

        default:
            if (m_frameCount <= 10)
            {
                std::cout << "🔍 Other NAL type: " << nalTypeName << " (" << nalUnit.size() << " bytes)" << std::endl;
            }
            break;
        }
    }

} // namespace luma