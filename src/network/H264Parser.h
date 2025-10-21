#pragma once

#include <cstdint>
#include <vector>
#include <functional>

namespace luma {

class H264Parser {
public:
    using NalUnitCallback = std::function<void(const std::vector<uint8_t>& nalUnit, uint64_t timestamp)>;
    
    H264Parser();
    
    void setNalUnitCallback(NalUnitCallback callback);
    void parseData(const std::vector<uint8_t>& data, uint64_t timestamp = 0);
    void reset();
    
    // Statistics
    size_t getNalUnitCount() const { return m_nalUnitCount; }
    size_t getTotalBytesProcessed() const { return m_totalBytesProcessed; }

private:
    void findAndProcessNalUnits(const uint8_t* data, size_t size, uint64_t timestamp);
    bool isStartCode(const uint8_t* data, size_t size, size_t pos);
    
    NalUnitCallback m_nalCallback;
    std::vector<uint8_t> m_buffer;
    size_t m_nalUnitCount{0};
    size_t m_totalBytesProcessed{0};
};

} // namespace luma