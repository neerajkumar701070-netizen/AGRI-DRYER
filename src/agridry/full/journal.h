#pragma once
#include "session.h"
#include <cstddef>
#include <cstdint>

namespace agridry {
namespace full {

struct StorageIO {
    void *context = nullptr;
    bool (*read)(void *, std::uint16_t, std::uint8_t *, std::size_t) = nullptr;
    bool (*write)(void *, std::uint16_t, const std::uint8_t *, std::size_t) = nullptr;
};

struct LogRecord {
    std::uint32_t sequence = 0;
    std::uint32_t utc = 0; // 0 means no trusted UTC clock; never fabricate an epoch.
    std::uint32_t activeSeconds = 0;
    float weightG = 0;
    float insideC = 0;
    float outsideC = 0;
    float insideRh = 0;
    float heaterPct = 0;
    Phase phase = Phase::Setup;
    bool valid = false;
};

class Journal {
  public:
    static const unsigned int capacity = 64;
    static const unsigned int baseIntervalSeconds = 300;
    static const unsigned int headerSize = 128;
    static const unsigned int recordSize = 28;
    static const unsigned int storageSize = 4096;
    bool begin(StorageIO storage);
    bool checkpoint(const SavedSession &session);
    bool append(const LogRecord &record, const SavedSession &session);
    bool clear(const SavedSession &session);
    bool persistent() const {
        return persistent_;
    }
    bool recovered() const {
        return recovered_;
    }
    bool damagedRecords() const {
        return damaged_;
    }
    unsigned int count() const {
        return count_;
    }
    unsigned int compactions() const {
        return compactions_;
    }
    std::uint32_t intervalSeconds() const {
        return baseIntervalSeconds << compactions_;
    }
    bool get(unsigned int oldestIndex, LogRecord &record) const;
    const SavedSession &session() const {
        return saved_;
    }

  private:
    bool writeHeader();
    bool writeRecord(unsigned index, const LogRecord &record);
    void compact();
    StorageIO io_;
    LogRecord records_[capacity];
    bool present_[capacity] = {};
    SavedSession saved_;
    std::uint32_t generation_ = 0, lastSequence_ = 0;
    unsigned int count_ = 0, slot_ = 0, bank_ = 0, compactions_ = 0;
    bool persistent_ = false, recovered_ = false, damaged_ = false;
};

std::uint32_t crc32(const std::uint8_t *bytes, std::size_t size);
void encodeCalibration(std::uint8_t *bytes, std::size_t size, float factor, std::int32_t offset,
                       bool calibrated, bool tared);
bool decodeCalibration(const std::uint8_t *bytes, std::size_t size, float &factor,
                       std::int32_t &offset, bool &calibrated, bool &tared);

} // namespace full
} // namespace agridry
