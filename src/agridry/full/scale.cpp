#include "scale.h"
#include <cmath>
#include <limits>

namespace agridry {
namespace full {
void ScaleFilter::clear() {
    count_ = next_ = 0;
    hasSample_ = false;
    stableTiming_ = false;
    saturated_ = false;
}
bool ScaleFilter::connected(std::uint32_t now) const {
    return hasSample_ && static_cast<std::uint32_t>(now - sampledAtMs_) <= 2000;
}
void ScaleFilter::tick(std::uint32_t now) {
    if (hasSample_ && !connected(now))
        clear();
}
void ScaleFilter::push(std::int32_t raw, std::uint32_t now) {
    tick(now);
    samples_[next_] = raw;
    next_ = (next_ + 1) % 8;
    if (count_ < 8)
        ++count_;
    std::int32_t low = samples_[0], high = samples_[0];
    std::int64_t sum = 0;
    for (unsigned int i = 0; i < count_; ++i) {
        sum += samples_[i];
        if (samples_[i] < low)
            low = samples_[i];
        if (samples_[i] > high)
            high = samples_[i];
    }
    filtered_ = count_ >= 4 ? static_cast<double>(sum - low - high) / (count_ - 2)
                            : static_cast<double>(sum) / count_;
    spread_ = static_cast<double>(high) - low;
    sampledAtMs_ = now;
    hasSample_ = true;
    saturated_ = low <= -8388000 || high >= 8388000;
    const bool quiet = count_ == 8 && calibration_.calibrated && !saturated_ &&
                       spread_ / std::fabs(calibration_.countsPerGram) < 5;
    if (!quiet)
        stableTiming_ = false;
    else if (!stableTiming_) {
        stableTiming_ = true;
        stableSinceMs_ = now;
    }
}
float ScaleFilter::grams() const {
    return hasSample_ && calibration_.calibrated && !saturated_
               ? static_cast<float>((filtered_ - calibration_.offset) / calibration_.countsPerGram)
               : std::numeric_limits<float>::quiet_NaN();
}
bool ScaleFilter::stable(std::uint32_t now) const {
    return connected(now) && count_ == 8 && stableTiming_ && !overload() &&
           static_cast<std::uint32_t>(now - stableSinceMs_) >= 3000;
}
bool ScaleFilter::tare(std::uint32_t now) {
    if (!connected(now) || count_ != 8 || saturated_ || spread_ > 1000)
        return false;
    calibration_.offset = static_cast<std::int32_t>(std::round(filtered_));
    calibration_.tared = true;
    clear();
    return true;
}
bool ScaleFilter::calibrate(float referenceG, std::uint32_t now) {
    const double difference = filtered_ - calibration_.offset;
    if (!connected(now) || count_ != 8 || saturated_ || !calibration_.tared ||
        !std::isfinite(referenceG) || referenceG < 1 || referenceG > 50000 ||
        std::fabs(difference) < 100 || spread_ > std::fmax(100, std::fabs(difference) * 0.01))
        return false;
    const float factor = static_cast<float>(difference / referenceG);
    if (!std::isfinite(factor) || std::fabs(factor) < 0.001f || std::fabs(factor) > 1e9f)
        return false;
    calibration_.countsPerGram = factor;
    calibration_.calibrated = true;
    clear();
    return true;
}
bool ScaleFilter::restore(const Calibration &c) {
    if (!std::isfinite(c.countsPerGram) || std::fabs(c.countsPerGram) < 0.001f ||
        std::fabs(c.countsPerGram) > 1e9f || c.offset < -8388608 || c.offset > 8388607 ||
        (c.calibrated && !c.tared))
        return false;
    calibration_ = c;
    clear();
    return true;
}
} // namespace full
} // namespace agridry
