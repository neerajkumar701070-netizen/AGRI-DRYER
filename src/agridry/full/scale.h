#pragma once
#include <cstdint>

namespace agridry {
namespace full {
struct Calibration {
    float countsPerGram = 1;
    std::int32_t offset = 0;
    bool calibrated = false;
    bool tared = false;
};

class ScaleFilter {
  public:
    void push(std::int32_t raw, std::uint32_t nowMs);
    void tick(std::uint32_t nowMs);
    bool tare(std::uint32_t nowMs);
    bool calibrate(float referenceG, std::uint32_t nowMs);
    bool restore(const Calibration &calibration);
    const Calibration &calibration() const {
        return calibration_;
    }
    bool connected(std::uint32_t nowMs) const;
    bool stable(std::uint32_t nowMs) const;
    bool overload() const {
        return saturated_ || (calibration_.calibrated && grams() > 50000);
    }
    float grams() const;
    double raw() const {
        return filtered_;
    }
    std::uint32_t sampledAtMs() const {
        return sampledAtMs_;
    }

  private:
    void clear();
    Calibration calibration_;
    std::int32_t samples_[8] = {};
    unsigned int count_ = 0, next_ = 0;
    double filtered_ = 0, spread_ = 0;
    std::uint32_t sampledAtMs_ = 0, stableSinceMs_ = 0;
    bool hasSample_ = false, stableTiming_ = false, saturated_ = false;
};
} // namespace full
} // namespace agridry
