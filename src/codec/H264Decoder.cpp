#include "H264Decoder.h"
#include <iostream>
#include <cstring>

namespace luma
{

    H264Decoder::H264Decoder()
    {
        // FFmpeg initialization is done automatically
    }

    H264Decoder::~H264Decoder()
    {
        shutdown();
    }

    bool H264Decoder::initialize()
    {
        if (m_initialized)
        {
            return true;
        }

        // Find H.264 decoder
        m_codec = avcodec_find_decoder(AV_CODEC_ID_H264);
        if (!m_codec)
        {
            std::cerr << "H264Decoder: H.264 codec not found" << std::endl;
            return false;
        }

        m_codecContext = avcodec_alloc_context3(m_codec);
        if (!m_codecContext)
        {
            std::cerr << "H264Decoder: Could not allocate codec context" << std::endl;
            return false;
        }

        // Configure for live streaming
        m_codecContext->flags |= AV_CODEC_FLAG_LOW_DELAY;
        m_codecContext->flags2 |= AV_CODEC_FLAG2_FAST;
        m_codecContext->workaround_bugs = 1;
        m_codecContext->err_recognition = AV_EF_CAREFUL;

        // Important: Set packet timebase for real-time streams
        m_codecContext->pkt_timebase = (AVRational){1, 90000}; // 90kHz clock

        // Open codec
        if (avcodec_open2(m_codecContext, m_codec, nullptr) < 0)
        {
            std::cerr << "H264Decoder: Could not open codec" << std::endl;
            avcodec_free_context(&m_codecContext);
            return false;
        }

        // Allocate frame
        m_frame = av_frame_alloc();
        if (!m_frame)
        {
            std::cerr << "H264Decoder: Could not allocate frame" << std::endl;
            avcodec_free_context(&m_codecContext);
            return false;
        }

        m_initialized = true;
        std::cout << "H264Decoder initialized successfully" << std::endl;
        return true;
    }

    void H264Decoder::shutdown()
    {
        if (m_frame)
        {
            av_frame_free(&m_frame);
            m_frame = nullptr;
        }

        if (m_codecContext)
        {
            // Free extradata if it was allocated
            if (m_codecContext->extradata)
            {
                av_freep(&m_codecContext->extradata);
                m_codecContext->extradata_size = 0;
            }
            avcodec_free_context(&m_codecContext);
            m_codecContext = nullptr;
        }

        m_initialized = false;
        std::cout << "H264Decoder shutdown" << std::endl;
    }

    bool H264Decoder::decode(const uint8_t *data, size_t size,
                             std::vector<uint8_t> &outFrame,
                             int &outWidth, int &outHeight)
    {
        if (!m_initialized || !data || size == 0)
        {
            std::cout << "❌ H264Decoder: Not initialized or invalid data" << std::endl;
            return false;
        }

        std::cout << "🔍 H264Decoder: Attempting to decode " << size << " bytes" << std::endl;

        AVPacket *packet = av_packet_alloc();
        if (!packet)
        {
            std::cout << "❌ H264Decoder: Failed to allocate packet" << std::endl;
            return false;
        }

        // FFmpeg expects Annex B format WITH start codes
        // Add 4-byte start code: 00 00 00 01
        size_t totalSize = size + 4;
        uint8_t *packetData = static_cast<uint8_t *>(av_malloc(totalSize + AV_INPUT_BUFFER_PADDING_SIZE));
        if (!packetData)
        {
            std::cout << "❌ H264Decoder: Failed to allocate packet data" << std::endl;
            av_packet_free(&packet);
            return false;
        }

        // Add start code
        packetData[0] = 0x00;
        packetData[1] = 0x00;
        packetData[2] = 0x00;
        packetData[3] = 0x01;

        // Copy the NAL unit data
        memcpy(packetData + 4, data, size);
        memset(packetData + totalSize, 0, AV_INPUT_BUFFER_PADDING_SIZE);

        packet->data = packetData;
        packet->size = static_cast<int>(totalSize);

        std::cout << "📦 H264Decoder: Sending packet with start code (" << totalSize << " bytes total)" << std::endl;

        // Send packet to decoder
        int ret = avcodec_send_packet(m_codecContext, packet);
        av_freep(&packetData);
        av_packet_free(&packet);

        if (ret < 0)
        {
            std::cout << "❌ H264Decoder: Error sending packet: " << ret << " - " << av_err2str(ret) << std::endl;
            return false;
        }

        std::cout << "✅ H264Decoder: Packet sent successfully, receiving frame..." << std::endl;

        // Receive frame from decoder
        ret = avcodec_receive_frame(m_codecContext, m_frame);
        if (ret == AVERROR(EAGAIN))
        {
            std::cout << "⚠️  H264Decoder: No frame available yet (EAGAIN) - need more packets" << std::endl;
            return false;
        }
        else if (ret == AVERROR_EOF)
        {
            std::cout << "⚠️  H264Decoder: End of stream (EOF)" << std::endl;
            return false;
        }
        else if (ret < 0)
        {
            std::cout << "❌ H264Decoder: Error receiving frame: " << ret << " - " << av_err2str(ret) << std::endl;
            return false;
        }

        // We have a decoded frame!
        outWidth = m_frame->width;
        outHeight = m_frame->height;

        std::cout << "🎉 H264Decoder: SUCCESS! Frame received: " << outWidth << "x" << outHeight
                  << ", format: " << m_frame->format << std::endl;

        // Convert YUV to RGBA for virtual camera
        return convertYUVToRGBA(m_frame, outFrame);
    }

    bool H264Decoder::convertYUVToRGBA(AVFrame *frame, std::vector<uint8_t> &outFrame)
    {
        if (!frame)
        {
            return false;
        }

        int width = frame->width;
        int height = frame->height;

        if (width <= 0 || height <= 0)
        {
            std::cout << "❌ H264Decoder: Invalid frame dimensions: " << width << "x" << height << std::endl;
            return false;
        }

        size_t rgbaSize = width * height * 4; // RGBA
        outFrame.resize(rgbaSize);

        std::cout << "🎨 H264Decoder: Converting to RGBA: " << width << "x" << height
                  << " (" << rgbaSize << " bytes)" << std::endl;

        // Simple YUV to RGB conversion
        for (int y = 0; y < height; y++)
        {
            for (int x = 0; x < width; x++)
            {
                int Y, U, V;

                // Get Y component
                if (y < frame->height && x < frame->width && frame->data[0])
                {
                    Y = frame->data[0][y * frame->linesize[0] + x];
                }
                else
                {
                    Y = 0;
                }

                // Get U and V components (subsampled in YUV420)
                int uv_x = x / 2;
                int uv_y = y / 2;

                if (uv_y < (frame->height + 1) / 2 && uv_x < (frame->width + 1) / 2)
                {
                    if (frame->data[1])
                        U = frame->data[1][uv_y * frame->linesize[1] + uv_x];
                    else
                        U = 128;

                    if (frame->data[2])
                        V = frame->data[2][uv_y * frame->linesize[2] + uv_x];
                    else
                        V = 128;
                }
                else
                {
                    U = 128;
                    V = 128;
                }

                // YUV to RGB conversion
                int R = Y + 1.402 * (V - 128);
                int G = Y - 0.344 * (U - 128) - 0.714 * (V - 128);
                int B = Y + 1.772 * (U - 128);

                // Clamp values
                R = (R < 0) ? 0 : (R > 255) ? 255
                                            : R;
                G = (G < 0) ? 0 : (G > 255) ? 255
                                            : G;
                B = (B < 0) ? 0 : (B > 255) ? 255
                                            : B;

                // Store as RGBA
                size_t idx = (y * width + x) * 4;
                outFrame[idx] = static_cast<uint8_t>(R);     // R
                outFrame[idx + 1] = static_cast<uint8_t>(G); // G
                outFrame[idx + 2] = static_cast<uint8_t>(B); // B
                outFrame[idx + 3] = 255;                     // A
            }
        }

        std::cout << "✅ H264Decoder: YUV to RGBA conversion complete" << std::endl;
        return true;
    }

    bool H264Decoder::decodeFrameWithSpsPps(const uint8_t *spsData, size_t spsSize,
                                            const uint8_t *ppsData, size_t ppsSize,
                                            const uint8_t *frameData, size_t frameSize,
                                            std::vector<uint8_t> &outFrame,
                                            int &outWidth, int &outHeight)
    {
        if (!m_initialized || !frameData || frameSize == 0)
        {
            return false;
        }

        std::cout << "🔍 H264Decoder: Decoding frame with SPS/PPS" << std::endl;

        AVPacket *packet = av_packet_alloc();
        if (!packet)
        {
            return false;
        }

        // Combine SPS + PPS + Frame data with start codes
        std::vector<uint8_t> combinedData;

        // Add SPS with start code (if available)
        if (spsData && spsSize > 0)
        {
            combinedData.push_back(0x00);
            combinedData.push_back(0x00);
            combinedData.push_back(0x00);
            combinedData.push_back(0x01);
            combinedData.insert(combinedData.end(), spsData, spsData + spsSize);
            std::cout << "   Added SPS: " << spsSize << " bytes" << std::endl;
        }

        // Add PPS with start code (if available)
        if (ppsData && ppsSize > 0)
        {
            combinedData.push_back(0x00);
            combinedData.push_back(0x00);
            combinedData.push_back(0x00);
            combinedData.push_back(0x01);
            combinedData.insert(combinedData.end(), ppsData, ppsData + ppsSize);
            std::cout << "   Added PPS: " << ppsSize << " bytes" << std::endl;
        }

        // Add frame with start code
        combinedData.push_back(0x00);
        combinedData.push_back(0x00);
        combinedData.push_back(0x00);
        combinedData.push_back(0x01);
        combinedData.insert(combinedData.end(), frameData, frameData + frameSize);
        std::cout << "   Added Frame: " << frameSize << " bytes" << std::endl;

        uint8_t *packetData = static_cast<uint8_t *>(av_malloc(combinedData.size() + AV_INPUT_BUFFER_PADDING_SIZE));
        if (!packetData)
        {
            av_packet_free(&packet);
            return false;
        }

        memcpy(packetData, combinedData.data(), combinedData.size());
        memset(packetData + combinedData.size(), 0, AV_INPUT_BUFFER_PADDING_SIZE);

        packet->data = packetData;
        packet->size = static_cast<int>(combinedData.size());

        std::cout << "📦 H264Decoder: Sending combined packet (" << combinedData.size() << " bytes total)" << std::endl;

        // Send packet to decoder
        int ret = avcodec_send_packet(m_codecContext, packet);
        av_freep(&packetData);
        av_packet_free(&packet);

        if (ret < 0)
        {
            std::cout << "❌ H264Decoder: Error sending packet: " << ret << " - " << av_err2str(ret) << std::endl;
            return false;
        }

        std::cout << "✅ H264Decoder: Combined packet sent successfully" << std::endl;

        // Receive frame from decoder
        ret = avcodec_receive_frame(m_codecContext, m_frame);
        if (ret == AVERROR(EAGAIN))
        {
            std::cout << "⚠️  H264Decoder: No frame available yet (EAGAIN)" << std::endl;
            return false;
        }
        else if (ret == AVERROR_EOF)
        {
            std::cout << "⚠️  H264Decoder: End of stream (EOF)" << std::endl;
            return false;
        }
        else if (ret < 0)
        {
            std::cout << "❌ H264Decoder: Error receiving frame: " << ret << " - " << av_err2str(ret) << std::endl;
            return false;
        }

        // We have a decoded frame!
        outWidth = m_frame->width;
        outHeight = m_frame->height;

        std::cout << "🎉 H264Decoder: SUCCESS! Frame received: " << outWidth << "x" << outHeight << std::endl;

        // Convert YUV to RGBA for virtual camera
        return convertYUVToRGBA(m_frame, outFrame);
    }

} // namespace luma