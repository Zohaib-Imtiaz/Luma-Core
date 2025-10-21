#include "H264Decoder.h"
#include <iostream>
#include <cstring>

namespace luma {

H264Decoder::H264Decoder() {
    // FFmpeg initialization is done automatically
}

H264Decoder::~H264Decoder() {
    shutdown();
}

bool H264Decoder::initialize() {
    if (m_initialized) {
        return true;
    }

    // Find H.264 decoder
    m_codec = avcodec_find_decoder(AV_CODEC_ID_H264);
    if (!m_codec) {
        std::cerr << "H264Decoder: H.264 codec not found" << std::endl;
        return false;
    }

    m_codecContext = avcodec_alloc_context3(m_codec);
    if (!m_codecContext) {
        std::cerr << "H264Decoder: Could not allocate codec context" << std::endl;
        return false;
    }

    // Configure codec context for low latency
    m_codecContext->flags |= AV_CODEC_FLAG_LOW_DELAY;
    m_codecContext->flags2 |= AV_CODEC_FLAG2_FAST;
    
    // Open codec
    if (avcodec_open2(m_codecContext, m_codec, nullptr) < 0) {
        std::cerr << "H264Decoder: Could not open codec" << std::endl;
        avcodec_free_context(&m_codecContext);
        return false;
    }

    // Allocate frame and packet
    m_frame = av_frame_alloc();
    m_packet = av_packet_alloc();
    
    if (!m_frame || !m_packet) {
        std::cerr << "H264Decoder: Could not allocate frame or packet" << std::endl;
        shutdown();
        return false;
    }

    m_initialized = true;
    std::cout << "H264Decoder initialized successfully" << std::endl;
    return true;
}

void H264Decoder::shutdown() {
    if (m_packet) {
        av_packet_free(&m_packet);
        m_packet = nullptr;
    }
    
    if (m_frame) {
        av_frame_free(&m_frame);
        m_frame = nullptr;
    }
    
    if (m_codecContext) {
        // Use avcodec_free_context instead of avcodec_close (deprecated)
        avcodec_free_context(&m_codecContext);
        m_codecContext = nullptr;
    }
    
    m_initialized = false;
    std::cout << "H264Decoder shutdown" << std::endl;
}

bool H264Decoder::decode(const uint8_t* data, size_t size, 
                        std::vector<uint8_t>& outFrame,
                        int& outWidth, int& outHeight) {
    if (!m_initialized || !data || size == 0) {
        return false;
    }

    // Reset packet
    av_packet_unref(m_packet);
    
    // Create a copy of the data since we can't guarantee the input data lifetime
    uint8_t* packetData = static_cast<uint8_t*>(av_malloc(size + AV_INPUT_BUFFER_PADDING_SIZE));
    if (!packetData) {
        return false;
    }
    memcpy(packetData, data, size);
    memset(packetData + size, 0, AV_INPUT_BUFFER_PADDING_SIZE);

    m_packet->data = packetData;
    m_packet->size = static_cast<int>(size);

    // Send packet to decoder
    int ret = avcodec_send_packet(m_codecContext, m_packet);
    av_freep(&packetData); // Free our copy
    
    if (ret < 0) {
        // Don't print error for every packet - some are expected to fail
        if (ret != AVERROR(EAGAIN) && ret != AVERROR_EOF) {
            std::cerr << "H264Decoder: Error sending packet: " << ret << std::endl;
        }
        return false;
    }

    // Receive frame from decoder
    ret = avcodec_receive_frame(m_codecContext, m_frame);
    if (ret == AVERROR(EAGAIN) || ret == AVERROR_EOF) {
        // No frame available yet or end of stream - this is normal
        return false;
    } else if (ret < 0) {
        std::cerr << "H264Decoder: Error receiving frame: " << ret << std::endl;
        return false;
    }

    // We got a frame!
    outWidth = m_frame->width;
    outHeight = m_frame->height;
    m_width = outWidth;
    m_height = outHeight;

    // Calculate required buffer size for YUV420P
    size_t ySize = m_frame->width * m_frame->height;
    size_t uSize = ((m_frame->width + 1) / 2) * ((m_frame->height + 1) / 2);
    size_t vSize = uSize;
    size_t totalSize = ySize + uSize + vSize;

    outFrame.resize(totalSize);

    // Copy Y plane
    for (int y = 0; y < m_frame->height; y++) {
        memcpy(outFrame.data() + y * m_frame->width,
               m_frame->data[0] + y * m_frame->linesize[0],
               m_frame->width);
    }

    // Copy U plane
    uint8_t* uDest = outFrame.data() + ySize;
    for (int y = 0; y < (m_frame->height + 1) / 2; y++) {
        memcpy(uDest + y * ((m_frame->width + 1) / 2),
               m_frame->data[1] + y * m_frame->linesize[1],
               (m_frame->width + 1) / 2);
    }

    // Copy V plane  
    uint8_t* vDest = outFrame.data() + ySize + uSize;
    for (int y = 0; y < (m_frame->height + 1) / 2; y++) {
        memcpy(vDest + y * ((m_frame->width + 1) / 2),
               m_frame->data[2] + y * m_frame->linesize[2],
               (m_frame->width + 1) / 2);
    }

    // Simple logging - remove frame count reference
    std::cout << "H264Decoder: Decoded " << outWidth << "x" << outHeight 
              << " frame (" << totalSize << " bytes)" << std::endl;
    
    return true;
}

} // namespace luma