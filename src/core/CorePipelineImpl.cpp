#include "CorePipelineImpl.h"
#include "../network/UdpReceiver.h"
#include "../network/H264Parser.h"
#include <iostream>
#include "../codec/H264Decoder.h"

namespace luma
{

    CorePipelineImpl::CorePipelineImpl()
        : m_udpReceiver(std::make_unique<UdpReceiver>()),
          m_h264Parser(std::make_unique<H264Parser>()),
          m_h264Decoder(std::make_unique<H264Decoder>()) // Initialize decoder here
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
            std::cerr << "❌ Failed to initialize H.264 decoder" << std::endl;
            return false;
        }
        std::cout << "✅ H264Decoder initialized successfully" << std::endl;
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

        // Enhanced logging for first packet to see ALL NAL units
        if (packetCount == 1)
        {
            std::cout << "🔍 FIRST PACKET ANALYSIS - " << data.size() << " bytes" << std::endl;
            std::cout << "   Full packet hex: ";
            for (int i = 0; i < std::min(64, (int)data.size()); i++)
            {
                printf("%02x ", data[i]);
            }
            printf("\n");

            // Look for all start codes in the first packet
            size_t startCodeCount = 0;
            for (size_t i = 0; i < data.size() - 3; i++)
            {
                if (data[i] == 0x00 && data[i + 1] == 0x00 && data[i + 2] == 0x00 && data[i + 3] == 0x01)
                {
                    startCodeCount++;
                    uint8_t nalType = (i + 4 < data.size()) ? (data[i + 4] & 0x1F) : 0;
                    std::cout << "   Start code #" << startCodeCount << " at position " << i
                              << " -> NAL type: " << (int)nalType << std::endl;
                }
            }
            std::cout << "   Total start codes found: " << startCodeCount << std::endl;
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

        // Get NAL unit type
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

        std::cout << "🎯 CorePipeline: NAL Unit #" << m_frameCount << ": " << nalTypeName
                  << " (" << static_cast<int>(nalType) << "), " << nalUnit.size() << " bytes" << std::endl;

        // Handle SPS/PPS storage
        switch (nalType)
        {
        case 7: // SPS
            m_spsData = nalUnit;
            m_hasSpsPps = !m_spsData.empty() && !m_ppsData.empty();
            std::cout << "💾 Stored SPS (" << nalUnit.size() << " bytes)" << std::endl;
            if (m_hasSpsPps)
            {
                std::cout << "✅ SPS/PPS now available for decoding" << std::endl;
            }
            break;

        case 8: // PPS
            m_ppsData = nalUnit;
            m_hasSpsPps = !m_spsData.empty() && !m_ppsData.empty();
            std::cout << "💾 Stored PPS (" << nalUnit.size() << " bytes)" << std::endl;
            if (m_hasSpsPps)
            {
                std::cout << "✅ SPS/PPS now available for decoding" << std::endl;
            }
            break;

        case 5: // IDR frame
        case 1: // SLICE frame
            if (!m_hasSpsPps)
            {
                std::cout << "⏳ Skipping frame - waiting for SPS/PPS data" << std::endl;
                break;
            }

            std::cout << "🚀 ATTEMPTING DECODE: " << nalTypeName << " frame, "
                      << nalUnit.size() << " bytes" << std::endl;

            if (m_h264Decoder && m_h264Decoder->isInitialized())
            {
                std::vector<uint8_t> decodedFrame;
                int width, height;

                bool success = m_h264Decoder->decodeFrameWithSpsPps(
                    m_spsData.data(), m_spsData.size(),
                    m_ppsData.data(), m_ppsData.size(),
                    nalUnit.data(), nalUnit.size(),
                    decodedFrame, width, height);

                if (success)
                {
                    std::cout << "🎉 DECODE SUCCESS: " << nalTypeName << " Frame #" << m_frameCount << ": "
                              << width << "x" << height << " (" << decodedFrame.size() << " bytes RGBA)" << std::endl;

                    if (m_frameCallback)
                    {
                        m_frameCallback(decodedFrame.data(), width, height, m_userdata);
                    }
                }
                else
                {
                    std::cout << "❌ DECODE FAILED: " << nalTypeName << " frame" << std::endl;
                }
            }
            else
            {
                std::cout << "⚠️  Decoder not ready" << std::endl;
            }
            break;

        default:
            std::cout << "🔍 Other NAL type: " << nalTypeName << std::endl;
            break;
        }
    }

} // namespace luma