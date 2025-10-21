#include "H264Parser.h"
#include <iostream>
#include <cstring>

namespace luma {

H264Parser::H264Parser() {
    m_buffer.reserve(1024 * 1024); // 1MB initial buffer
}

void H264Parser::setNalUnitCallback(NalUnitCallback callback) {
    m_nalCallback = callback;
}

void H264Parser::parseData(const std::vector<uint8_t>& data, uint64_t timestamp) {
    if (data.empty()) return;
    
    m_totalBytesProcessed += data.size();
    
    // Append new data to buffer
    size_t oldSize = m_buffer.size();
    m_buffer.resize(oldSize + data.size());
    std::memcpy(m_buffer.data() + oldSize, data.data(), data.size());
    
    // Process NAL units in the buffer
    findAndProcessNalUnits(m_buffer.data(), m_buffer.size(), timestamp);
}

void H264Parser::reset() {
    m_buffer.clear();
    m_nalUnitCount = 0;
    m_totalBytesProcessed = 0;
}

void H264Parser::findAndProcessNalUnits(const uint8_t* data, size_t size, uint64_t timestamp) {
    size_t start = 0;
    size_t nalStart = 0;
    
    while (start < size - 3) {
        // Look for start code: 0x000001 or 0x00000001
        if (isStartCode(data, size, start)) {
            // If we found a start code and we have a previous NAL unit
            if (nalStart != 0 && start > nalStart) {
                // Extract NAL unit (without start code)
                size_t nalSize = start - nalStart;
                std::vector<uint8_t> nalUnit(data + nalStart, data + start);
                
                if (m_nalCallback) {
                    m_nalCallback(nalUnit, timestamp);
                }
                m_nalUnitCount++;
            }
            
            // Skip the start code
            if (start + 4 < size && data[start] == 0x00 && data[start + 1] == 0x00 && 
                data[start + 2] == 0x00 && data[start + 3] == 0x01) {
                start += 4;
            } else {
                start += 3;
            }
            
            nalStart = start;
        } else {
            start++;
        }
    }
    
    // Keep unprocessed data in buffer
    if (nalStart < size) {
        std::vector<uint8_t> remaining(data + nalStart, data + size);
        m_buffer = std::move(remaining);
    } else {
        m_buffer.clear();
    }
}

bool H264Parser::isStartCode(const uint8_t* data, size_t size, size_t pos) {
    if (pos + 2 >= size) return false;
    
    // Check for 3-byte start code: 0x000001
    if (data[pos] == 0x00 && data[pos + 1] == 0x00 && data[pos + 2] == 0x01) {
        return true;
    }
    
    // Check for 4-byte start code: 0x00000001
    if (pos + 3 < size && data[pos] == 0x00 && data[pos + 1] == 0x00 && 
        data[pos + 2] == 0x00 && data[pos + 3] == 0x01) {
        return true;
    }
    
    return false;
}

} // namespace luma