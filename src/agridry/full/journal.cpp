#include "journal.h"
#include <cmath>
#include <cstring>
#include <limits>

namespace agridry {
namespace full {
namespace {
void put16(std::uint8_t* p, std::uint16_t v) { p[0] = v & 255; p[1] = v >> 8; }
void put32(std::uint8_t* p, std::uint32_t v) { for (unsigned i = 0; i < 4; ++i) p[i] = (v >> (i * 8)) & 255; }
std::uint16_t get16(const std::uint8_t* p) { return static_cast<std::uint16_t>(p[0] | (p[1] << 8)); }
std::uint32_t get32(const std::uint8_t* p) { return static_cast<std::uint32_t>(p[0]) | (static_cast<std::uint32_t>(p[1]) << 8) | (static_cast<std::uint32_t>(p[2]) << 16) | (static_cast<std::uint32_t>(p[3]) << 24); }
void putFloat(std::uint8_t* p, float value) { std::uint32_t bits; static_assert(sizeof(bits) == sizeof(value), "32-bit float required"); std::memcpy(&bits, &value, 4); put32(p, bits); }
float getFloat(const std::uint8_t* p) { const std::uint32_t bits = get32(p); float value; std::memcpy(&value, &bits, 4); return value; }
std::int16_t temperature(float v) { return std::isfinite(v) && v >= -100 && v <= 150 ? static_cast<std::int16_t>(std::lround(v * 100)) : -32768; }
float temperature(std::uint16_t value) { const auto v = static_cast<std::int16_t>(value); return v == -32768 ? std::numeric_limits<float>::quiet_NaN() : static_cast<float>(v) / 100; }
std::uint8_t percent(float v) { return std::isfinite(v) && v >= 0 && v <= 100 ? static_cast<std::uint8_t>(std::lround(v)) : 255; }
float percent(std::uint8_t v) { return v <= 100 ? static_cast<float>(v) : std::numeric_limits<float>::quiet_NaN(); }
bool headerValid(const std::uint8_t* b) {
    return get32(b) == 0x32444741UL && get16(b + 4) == 2 && get16(b + 6) == Journal::recordSize &&
           get32(b + 124) == crc32(b, 124) && get16(b + 16) <= Journal::capacity &&
           get16(b + 18) < Journal::capacity && b[20] <= static_cast<unsigned>(Phase::Fault);
}
void encodeRecord(std::uint8_t* b, const LogRecord& r) {
    put32(b, r.sequence); put32(b + 4, r.utc); put32(b + 8, r.activeSeconds); putFloat(b + 12, r.weightG);
    put16(b + 16, static_cast<std::uint16_t>(temperature(r.insideC)));
    put16(b + 18, static_cast<std::uint16_t>(temperature(r.outsideC)));
    b[20] = percent(r.insideRh); b[21] = percent(r.heaterPct); b[22] = static_cast<std::uint8_t>(r.phase); b[23] = r.valid ? 1 : 0;
    put32(b + 24, crc32(b, 24));
}
bool decodeRecord(const std::uint8_t* b, std::uint32_t expected, LogRecord& r) {
    if (get32(b) != expected || get32(b + 24) != crc32(b, 24) || b[22] > static_cast<unsigned>(Phase::Fault) || b[23] > 1) return false;
    r.sequence = get32(b); r.utc = get32(b + 4); r.activeSeconds = get32(b + 8); r.weightG = getFloat(b + 12);
    r.insideC = temperature(get16(b + 16)); r.outsideC = temperature(get16(b + 18));
    r.insideRh = percent(b[20]); r.heaterPct = percent(b[21]); r.phase = static_cast<Phase>(b[22]); r.valid = b[23] != 0;
    return true;
}
}

std::uint32_t crc32(const std::uint8_t* bytes, std::size_t size) {
    std::uint32_t crc = 0xffffffffUL;
    for (std::size_t i = 0; i < size; ++i) {
        crc ^= bytes[i];
        for (unsigned bit = 0; bit < 8; ++bit) crc = (crc >> 1) ^ ((crc & 1) ? 0xedb88320UL : 0);
    }
    return ~crc;
}

bool Journal::begin(StorageIO storage) {
    io_ = storage; count_ = head_ = slot_ = 0; generation_ = lastSequence_ = 0;
    recovered_ = damaged_ = false; saved_ = SavedSession();
    for (unsigned i = 0; i < capacity; ++i) present_[i] = false;
    std::uint8_t a[headerSize] = {}, b[headerSize] = {};
    const bool readA = io_.read && io_.read(io_.context, 0, a, headerSize);
    const bool readB = io_.read && io_.read(io_.context, headerSize, b, headerSize);
    persistent_ = (readA || readB) && io_.write;
    const bool validA = readA && headerValid(a), validB = readB && headerValid(b);
    if (!validA && !validB) return false;
    slot_ = validB && (!validA || static_cast<std::int32_t>(get32(b + 8) - get32(a + 8)) > 0) ? 1 : 0;
    const std::uint8_t* h = slot_ ? b : a;
    generation_ = get32(h + 8); lastSequence_ = get32(h + 12); count_ = get16(h + 16); head_ = get16(h + 18);
    saved_.phase = static_cast<Phase>(h[20]); saved_.recipe.initialMoisturePct = getFloat(h + 24);
    saved_.recipe.finalMoisturePct = getFloat(h + 28); saved_.recipe.setpointC = getFloat(h + 32);
    saved_.startWeightG = getFloat(h + 36); saved_.activeSeconds = get32(h + 40);
    Session validator;
    if (!validator.restore(saved_, 0)) { count_ = head_ = 0; saved_ = SavedSession(); return false; }
    for (unsigned i = 0; i < count_; ++i) {
        const unsigned index = (head_ + capacity - count_ + i) % capacity;
        std::uint8_t bytes[recordSize];
        present_[index] = io_.read(io_.context, static_cast<std::uint16_t>(2 * headerSize + index * recordSize), bytes, recordSize) &&
            decodeRecord(bytes, lastSequence_ - count_ + 1 + i, records_[index]);
        if (!present_[index]) damaged_ = true;
    }
    recovered_ = true;
    return true;
}

bool Journal::writeHeader() {
    if (!persistent_) return false;
    std::uint8_t b[headerSize] = {};
    put32(b, 0x32444741UL); put16(b + 4, 2); put16(b + 6, recordSize); put32(b + 8, generation_ + 1);
    put32(b + 12, lastSequence_); put16(b + 16, static_cast<std::uint16_t>(count_)); put16(b + 18, static_cast<std::uint16_t>(head_));
    b[20] = static_cast<std::uint8_t>(saved_.phase); putFloat(b + 24, saved_.recipe.initialMoisturePct);
    putFloat(b + 28, saved_.recipe.finalMoisturePct); putFloat(b + 32, saved_.recipe.setpointC);
    putFloat(b + 36, saved_.startWeightG); put32(b + 40, saved_.activeSeconds); put32(b + 124, crc32(b, 124));
    const unsigned target = slot_ ^ 1;
    std::uint8_t verify[headerSize];
    if (!io_.write(io_.context, static_cast<std::uint16_t>(target * headerSize), b, headerSize) ||
        !io_.read(io_.context, static_cast<std::uint16_t>(target * headerSize), verify, headerSize) ||
        std::memcmp(b, verify, headerSize) != 0) { persistent_ = false; return false; }
    slot_ = target; ++generation_; return true;
}
bool Journal::checkpoint(const SavedSession& session) { saved_ = session; return writeHeader(); }
bool Journal::append(const LogRecord& input, const SavedSession& session) {
    LogRecord r = input; r.sequence = ++lastSequence_;
    records_[head_] = r; present_[head_] = true;
    if (persistent_) {
        std::uint8_t b[recordSize], verify[recordSize]; encodeRecord(b, r);
        const auto offset = static_cast<std::uint16_t>(2 * headerSize + head_ * recordSize);
        if (!io_.write(io_.context, offset, b, recordSize) || !io_.read(io_.context, offset, verify, recordSize) ||
            std::memcmp(b, verify, recordSize) != 0) persistent_ = false;
    }
    head_ = (head_ + 1) % capacity; if (count_ < capacity) ++count_;
    saved_ = session; return writeHeader();
}
bool Journal::clear(const SavedSession& session) {
    count_ = head_ = 0; saved_ = session; damaged_ = false;
    for (unsigned i = 0; i < capacity; ++i) present_[i] = false;
    return writeHeader();
}
bool Journal::get(unsigned int i, LogRecord& record) const {
    if (i >= count_) return false;
    const unsigned index = (head_ + capacity - count_ + i) % capacity;
    if (!present_[index]) return false;
    record = records_[index]; return true;
}

void encodeCalibration(std::uint8_t* b, std::size_t size, float f, std::int32_t offset, bool calibrated, bool tared) {
    if (size < 24) return;
    std::memset(b, 0, 24); put32(b, 0x324c4143UL); putFloat(b + 4, f); put32(b + 8, static_cast<std::uint32_t>(offset));
    b[12] = calibrated ? 1 : 0; b[13] = tared ? 1 : 0; put32(b + 20, crc32(b, 20));
}
bool decodeCalibration(const std::uint8_t* b, std::size_t size, float& f, std::int32_t& offset, bool& calibrated, bool& tared) {
    if (size < 24 || get32(b) != 0x324c4143UL || get32(b + 20) != crc32(b, 20) || b[12] > 1 || b[13] > 1) return false;
    f = getFloat(b + 4); offset = static_cast<std::int32_t>(get32(b + 8)); calibrated = b[12] != 0; tared = b[13] != 0;
    return std::isfinite(f) && std::fabs(f) >= 0.001f && std::fabs(f) <= 1e9f && offset >= -8388608 && offset <= 8388607 && (!calibrated || tared);
}
} // namespace full
} // namespace agridry
