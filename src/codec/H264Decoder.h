#pragma once

#include <vector>
#include <memory>
#include <cstdint>

extern "C"
{
#include <libavcodec/avcodec.h>
#include <libavutil/avutil.h>
#include <libavutil/imgutils.h>
#include <libavutil/opt.h>
}

namespace luma
{

    class H264Decoder
    {
    public:
        H264Decoder();
        ~H264Decoder();

        bool initialize();
        void shutdown();

        // Decode a H.264 NAL unit
        bool decode(const uint8_t *data, size_t size,
                    std::vector<uint8_t> &outFrame,
                    int &outWidth, int &outHeight);

        // NEW: Decode with SPS/PPS (for proper frame assembly)
        bool decodeFrameWithSpsPps(const uint8_t *spsData, size_t spsSize,
                                   const uint8_t *ppsData, size_t ppsSize,
                                   const uint8_t *frameData, size_t frameSize,
                                   std::vector<uint8_t> &outFrame,
                                   int &outWidth, int &outHeight);

        bool isInitialized() const { return m_initialized; }
        int getWidth() const { return m_width; }
        int getHeight() const { return m_height; }

    private:
        bool convertYUVToRGBA(AVFrame *frame, std::vector<uint8_t> &outFrame);

        const AVCodec *m_codec = nullptr;
        AVCodecContext *m_codecContext = nullptr;
        AVFrame *m_frame = nullptr;

        bool m_initialized = false;
        int m_width = 0;
        int m_height = 0;
    };

} // namespace luma