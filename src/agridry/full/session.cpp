#include "session.h"
#include "../controller.h"

#include <cerrno>
#include <cmath>
#include <cstdlib>
#include <limits>

namespace agridry {
namespace full {
namespace {
bool range(float v, float low, float high) {
    return std::isfinite(v) && v >= low && v <= high;
}
float clamp(float v, float low, float high) {
    return v < low ? low : (v > high ? high : v);
}
float unavailable() {
    return std::numeric_limits<float>::quiet_NaN();
}
bool interval(std::uint32_t v) {
    return v > 0 && v < 0x80000000UL;
}
} // namespace

bool validRecipe(const Recipe &r, const Limits &l) {
    return range(r.initialMoisturePct, 5, 90) && range(r.finalMoisturePct, 5, 20) &&
           r.finalMoisturePct < r.initialMoisturePct && range(r.setpointC, 30, 50) &&
           r.setpointC + 2 < l.maximumC;
}

Session::Session(const Limits &limits) : limits_(limits) {
    if (!range(limits_.maximumC, 40, 70) || !range(limits_.minimumLoadG, 1, 10000) ||
        !range(limits_.maximumLoadG, 100, 50000) || limits_.minimumLoadG >= limits_.maximumLoadG ||
        !range(limits_.stableBandG, 0.1f, 100) || !interval(limits_.environmentTimeoutMs) ||
        !interval(limits_.scaleTimeoutMs) || !interval(limits_.ioTimeoutMs) ||
        !interval(limits_.targetConfirmMs) || !interval(limits_.maximumRunMs) ||
        !interval(limits_.noRiseTimeoutMs) || !validRecipe(recipe_, limits_)) {
        fail(Problem::Configuration);
    }
}

void Session::accountTime(std::uint32_t now) {
    if (hasClock_ && phase_ == Phase::Drying) {
        const std::uint32_t delta = now - lastUpdateMs_;
        activeMs_ =
            delta >= limits_.maximumRunMs - activeMs_ ? limits_.maximumRunMs : activeMs_ + delta;
    }
    lastUpdateMs_ = now;
    hasClock_ = true;
}

bool Session::environmentReady(std::uint32_t now) const {
    return reading_.environmentValid && range(reading_.insideC, -20, 80) &&
           range(reading_.outsideC, -20, 80) && range(reading_.insideRh, 0, 100) &&
           range(reading_.outsideRh, 0, 100) &&
           static_cast<std::uint32_t>(now - reading_.environmentAtMs) <=
               limits_.environmentTimeoutMs;
}
bool Session::scaleReady(std::uint32_t now) const {
    return reading_.scaleConnected && reading_.calibrated && !reading_.overload &&
           range(reading_.weightG, 0, limits_.maximumLoadG) &&
           static_cast<std::uint32_t>(now - reading_.weightAtMs) <= limits_.scaleTimeoutMs;
}
bool Session::ready(std::uint32_t now) const {
    return environmentReady(now) && scaleReady(now) && reading_.stable && reading_.doorClosed &&
           reading_.ioHealthy &&
           static_cast<std::uint32_t>(now - reading_.ioAtMs) <= limits_.ioTimeoutMs &&
           reading_.insideC < limits_.maximumC &&
           (!limits_.monitorPhysicalHeating || reading_.airflowProven);
}

void Session::resetRegulation() {
    demand_ = Demand();
    integral_ = 0;
    confirming_ = false;
    noRiseTiming_ = false;
    fanScheduled_ = false;
    fanTimerSet_ = false;
    humidityVent_ = false;
    thermalVent_ = false;
    massPointCount_ = nextMassPoint_ = 0;
    rateGph_ = 0;
    rateWindowReady_ = false;
}

void Session::fail(Problem reason) {
    if (phase_ != Phase::Fault) {
        phaseBeforeFault_ = phase_;
        phase_ = Phase::Fault;
        problem_ = reason;
    }
    demand_.heaterPct = 0;
    demand_.fan = reading_.doorClosed && reading_.ioHealthy;
    confirming_ = false;
    integral_ = 0;
    noRiseTiming_ = false;
}

void Session::update(const Reading &r, std::uint32_t now) {
    const float dt =
        hasClock_
            ? clamp(static_cast<float>(static_cast<std::uint32_t>(now - lastUpdateMs_)) / 1000, 0,
                    2.5f)
            : 0;
    accountTime(now);
    reading_ = r;
    if (phase_ == Phase::Fault) {
        demand_.heaterPct = 0;
        demand_.fan = r.ioHealthy && r.doorClosed &&
                      static_cast<std::uint32_t>(now - r.ioAtMs) <= limits_.ioTimeoutMs;
        return;
    }
    if ((std::isfinite(r.maximumObservedC) && r.maximumObservedC >= limits_.maximumC) ||
        (r.environmentValid && r.insideC >= limits_.maximumC)) {
        fail(Problem::OverTemperature);
        return;
    }
    if (phase_ == Phase::Setup || phase_ == Phase::Finished) {
        demand_ = Demand();
        return;
    }
    if (awaitingRestoredSamples_) {
        demand_ = Demand();
        if (!ready(now))
            return; // After reboot, wait for real readings without heating.
        awaitingRestoredSamples_ = false;
    }
    if (!r.environmentValid || !range(r.insideC, -20, 80) || !range(r.outsideC, -20, 80) ||
        !range(r.insideRh, 0, 100) || !range(r.outsideRh, 0, 100)) {
        fail(Problem::Environment);
        return;
    }
    if (!environmentReady(now)) {
        fail(Problem::StaleEnvironment);
        return;
    }
    if (r.overload || (std::isfinite(r.weightG) && r.weightG > limits_.maximumLoadG)) {
        fail(Problem::Overload);
        return;
    }
    if (!r.scaleConnected || !r.calibrated || !range(r.weightG, 0, limits_.maximumLoadG)) {
        fail(Problem::Scale);
        return;
    }
    if (!scaleReady(now)) {
        fail(Problem::StaleScale);
        return;
    }
    if (!r.ioHealthy || static_cast<std::uint32_t>(now - r.ioAtMs) > limits_.ioTimeoutMs) {
        fail(Problem::Io);
        return;
    }
    if (r.weightG < dryMatterG() - limits_.stableBandG || r.weightG > startWeightG_ * 1.15f + 50) {
        fail(Problem::LoadChanged);
        return;
    }
    if (phase_ == Phase::Drying && limits_.monitorPhysicalHeating && !r.airflowProven) {
        fail(Problem::Airflow);
        return;
    }
    if (phase_ == Phase::Drying && activeMs_ >= limits_.maximumRunMs) {
        fail(Problem::RunTimeout);
        return;
    }
    if (phase_ == Phase::Drying && !r.doorClosed) {
        phase_ = Phase::Paused;
        pauseReason_ = "door_open";
        resetRegulation();
    }
    if (phase_ != Phase::Drying) {
        demand_.heaterPct = 0;
        demand_.fan = r.doorClosed && r.insideC >= recipe_.setpointC + 2;
        return;
    }
    if (r.stable && r.doorClosed && r.weightG <= targetWeightG()) {
        if (!confirming_) {
            confirming_ = true;
            targetSinceMs_ = now;
        }
        if (static_cast<std::uint32_t>(now - targetSinceMs_) >= limits_.targetConfirmMs) {
            phase_ = Phase::TargetReached;
            resetRegulation();
            return;
        }
    } else {
        confirming_ = false; // Unstable/open/above-target samples break CONTINUOUS confirmation.
    }
    regulate(now, dt);
}

void Session::regulate(std::uint32_t now, float dt) {
    if (!fanTimerSet_ || static_cast<std::int32_t>(now - nextFanMs_) >= 0) {
        if (fanTimerSet_)
            fanScheduled_ = !fanScheduled_;
        random_ ^= random_ << 13;
        random_ ^= random_ >> 17;
        random_ ^= random_ << 5;
        const std::uint32_t duration = fanScheduled_ ? 30 + random_ % 91 : 120 + random_ % 361;
        nextFanMs_ = now + duration * 1000;
        fanTimerSet_ = true;
    }
    if (reading_.insideC >= recipe_.setpointC + 2)
        thermalVent_ = true;
    else if (reading_.insideC <= recipe_.setpointC + 0.3f)
        thermalVent_ = false;
    const float advantage = absoluteHumidityGm3(reading_.insideC, reading_.insideRh) -
                            absoluteHumidityGm3(reading_.outsideC, reading_.outsideRh);
    if (reading_.insideRh >= 85 && advantage >= 0.5f)
        humidityVent_ = true;
    else if (reading_.insideRh <= 75 || advantage <= 0)
        humidityVent_ = false;
    demand_.fan = thermalVent_ || humidityVent_ || fanScheduled_;

    const float error = recipe_.setpointC - reading_.insideC;
    if (std::fabs(error) <= 2)
        integral_ = clamp(integral_ + 0.15f * error * dt, 0, 100);
    demand_.heaterPct =
        reading_.insideC >= recipe_.setpointC + 2 ? 0 : clamp(30 * error + integral_, 0, 100);
    if (limits_.monitorPhysicalHeating && demand_.heaterPct >= 90) {
        if (!noRiseTiming_ || reading_.insideC - noRiseReferenceC_ >= 1) {
            noRiseTiming_ = true;
            noRiseSinceMs_ = now;
            noRiseReferenceC_ = reading_.insideC;
        } else if (static_cast<std::uint32_t>(now - noRiseSinceMs_) >= limits_.noRiseTimeoutMs) {
            fail(Problem::NoTemperatureRise);
            return;
        }
    } else
        noRiseTiming_ = false;

    updateMassRegression();
}

void Session::updateMassRegression() {
    // Fixed-memory OLS over up to 32 stable readings at 30-second intervals.
    // Use active (not wall-clock) time; reset the window on any pause/continue/restore.
    if (!reading_.stable || (massPointCount_ && activeMs_ - lastMassPointMs_ < 30000))
        return;
    MassPoint &point = massPoints_[nextMassPoint_];
    point.activeMs = activeMs_;
    point.grams = reading_.weightG;
    nextMassPoint_ = (nextMassPoint_ + 1) % 32;
    if (massPointCount_ < 32)
        ++massPointCount_;
    lastMassPointMs_ = activeMs_;
    rateGph_ = 0;
    rateWindowReady_ = false;
    if (massPointCount_ < 5)
        return;
    const unsigned oldest = (nextMassPoint_ + 32 - massPointCount_) % 32;
    const std::uint32_t origin = massPoints_[oldest].activeMs;
    if (activeMs_ - origin < 120000)
        return;
    rateWindowReady_ = true;
    // Center sums for stability at long runtimes and large loads. Seconds are relative
    // to the oldest sample, so millis rollover and long pauses never distort the fit.
    double meanX = 0, meanY = 0;
    for (unsigned i = 0; i < massPointCount_; ++i) {
        const MassPoint &p = massPoints_[(oldest + i) % 32];
        meanX += static_cast<double>(p.activeMs - origin) / 1000;
        meanY += p.grams;
    }
    meanX /= massPointCount_;
    meanY /= massPointCount_;
    double xx = 0, xy = 0;
    for (unsigned i = 0; i < massPointCount_; ++i) {
        const MassPoint &p = massPoints_[(oldest + i) % 32];
        const double dx = static_cast<double>(p.activeMs - origin) / 1000 - meanX;
        xx += dx * dx;
        xy += dx * (p.grams - meanY);
    }
    if (xx <= 0)
        return;
    const double slope = xy / xx; // grams/second; drying requires a negative slope.
    const double fittedLoss = -slope * static_cast<double>(activeMs_ - origin) / 1000;
    if (std::isfinite(slope) && slope <= -.5 / 3600 && fittedLoss >= limits_.stableBandG)
        rateGph_ = static_cast<float>(-slope * 3600);
}

bool Session::configure(const Recipe &recipe) {
    if (!configurationEditable() || !validRecipe(recipe, limits_))
        return false;
    recipe_ = recipe;
    return true;
}
bool Session::setTemperature(float value) {
    Recipe candidate = recipe_;
    candidate.setpointC = value;
    if (phase_ == Phase::Fault || !validRecipe(candidate, limits_))
        return false;
    recipe_ = candidate;
    integral_ = 0;
    return true;
}
bool Session::start(std::uint32_t now) {
    update(reading_, now);
    if (phase_ != Phase::Setup || !ready(now) || reading_.weightG < limits_.minimumLoadG ||
        !validRecipe(recipe_, limits_))
        return false;
    startWeightG_ = reading_.weightG;
    activeMs_ = 0;
    phase_ = Phase::Drying;
    pauseReason_ = "none";
    resetRegulation();
    lastUpdateMs_ = now;
    hasClock_ = true;
    regulate(now, 0);
    return true;
}
bool Session::pause(std::uint32_t now) {
    update(reading_, now);
    if (phase_ != Phase::Drying)
        return false;
    phase_ = Phase::Paused;
    pauseReason_ = "operator";
    resetRegulation();
    return true;
}
bool Session::resume(std::uint32_t now) {
    update(reading_, now);
    if (phase_ != Phase::Paused || !ready(now) || activeMs_ >= limits_.maximumRunMs)
        return false;
    phase_ = Phase::Drying;
    pauseReason_ = "none";
    resetRegulation();
    regulate(now, 0);
    return true;
}
bool Session::continueTo(float finalMoisture, std::uint32_t now) {
    update(reading_, now);
    Recipe next = recipe_;
    next.finalMoisturePct = finalMoisture;
    if (phase_ != Phase::TargetReached || !validRecipe(next, limits_) ||
        finalMoisture >= recipe_.finalMoisturePct || !ready(now))
        return false;
    const float nextWeight = dryMatterG() / (1 - finalMoisture / 100);
    if (reading_.weightG <= nextWeight)
        return false;
    recipe_ = next;
    phase_ = Phase::Drying;
    resetRegulation();
    regulate(now, 0);
    return true;
}
bool Session::finish(std::uint32_t now) {
    update(reading_, now);
    if (phase_ != Phase::Drying && phase_ != Phase::Paused && phase_ != Phase::TargetReached)
        return false;
    phase_ = Phase::Finished;
    resetRegulation();
    return true;
}
bool Session::newBatch() {
    if (phase_ != Phase::Setup && phase_ != Phase::Finished)
        return false;
    phase_ = Phase::Setup;
    startWeightG_ = 0;
    activeMs_ = 0;
    rateGph_ = 0;
    problem_ = Problem::None;
    pauseReason_ = "none";
    resetRegulation();
    return true;
}
bool Session::resetFault(std::uint32_t now) {
    if (phase_ != Phase::Fault || problem_ == Problem::Configuration || !ready(now) ||
        reading_.insideC > limits_.maximumC - 2 ||
        (std::isfinite(reading_.maximumObservedC) &&
         reading_.maximumObservedC > limits_.maximumC - 2) ||
        (hasBatch() && (reading_.weightG < dryMatterG() - limits_.stableBandG ||
                        reading_.weightG > startWeightG_ * 1.15f + 50)))
        return false;
    problem_ = Problem::None;
    phase_ = hasBatch() ? Phase::Paused : Phase::Setup;
    pauseReason_ = hasBatch() ? "fault_reset" : "none";
    resetRegulation();
    lastUpdateMs_ = now;
    hasClock_ = true;
    return true;
}

bool Session::restore(const SavedSession &s, std::uint32_t now) {
    if (problem_ == Problem::Configuration || !validRecipe(s.recipe, limits_) ||
        static_cast<unsigned>(s.phase) > static_cast<unsigned>(Phase::Fault) ||
        s.activeSeconds > limits_.maximumRunMs / 1000 ||
        ((s.phase == Phase::Setup || (s.phase == Phase::Fault && s.startWeightG == 0))
             ? s.startWeightG != 0
             : !range(s.startWeightG, limits_.minimumLoadG, limits_.maximumLoadG)))
        return false;
    recipe_ = s.recipe;
    startWeightG_ = s.startWeightG;
    activeMs_ = s.activeSeconds * 1000;
    phase_ = s.phase;
    if (phase_ == Phase::Drying || phase_ == Phase::Paused || phase_ == Phase::Fault) {
        phase_ = hasBatch() ? Phase::Paused : Phase::Setup;
        pauseReason_ = "power_restore";
    }
    problem_ = Problem::None;
    resetRegulation();
    lastUpdateMs_ = now;
    hasClock_ = true;
    awaitingRestoredSamples_ = phase_ != Phase::Setup && phase_ != Phase::Finished;
    return true;
}
SavedSession Session::saved() const {
    SavedSession s;
    s.recipe = recipe_;
    s.phase = phase_;
    s.startWeightG = startWeightG_;
    s.activeSeconds = activeSeconds();
    return s;
}
float Session::dryMatterG() const {
    return startWeightG_ * (1 - recipe_.initialMoisturePct / 100);
}
float Session::targetWeightG() const {
    return hasBatch() ? dryMatterG() / (1 - recipe_.finalMoisturePct / 100) : unavailable();
}
float Session::estimatedMoisturePct() const {
    return hasBatch() && reading_.scaleConnected && reading_.calibrated &&
                   std::isfinite(reading_.weightG) && reading_.weightG > 0 &&
                   reading_.weightG >= dryMatterG()
               ? (reading_.weightG - dryMatterG()) / reading_.weightG * 100
               : unavailable();
}
float Session::progressPct() const {
    return hasBatch() && std::isfinite(reading_.weightG)
               ? clamp((startWeightG_ - reading_.weightG) / (startWeightG_ - targetWeightG()) * 100,
                       0, 100)
               : 0;
}
float Session::etaSeconds() const {
    if (phase_ != Phase::Drying || !scaleReady(lastUpdateMs_) || !reading_.stable ||
        (rateWindowReady_ && !etaMeasured()))
        return unavailable();
    const float rate = etaMeasured() ? rateGph_ : startWeightG_ * 0.015f;
    return clamp((reading_.weightG - targetWeightG()) / rate * 3600, 0, 999 * 3600);
}

const char *phaseName(Phase p) {
    switch (p) {
    case Phase::Setup:
        return "setup";
    case Phase::Drying:
        return "drying";
    case Phase::Paused:
        return "paused";
    case Phase::TargetReached:
        return "target_reached";
    case Phase::Finished:
        return "finished";
    case Phase::Fault:
        return "fault";
    }
    return "unknown";
}
const char *problemName(Problem p) {
    switch (p) {
    case Problem::None:
        return "none";
    case Problem::Configuration:
        return "configuration";
    case Problem::Environment:
        return "environment_sensor";
    case Problem::StaleEnvironment:
        return "stale_environment";
    case Problem::Scale:
        return "scale_invalid";
    case Problem::StaleScale:
        return "stale_scale";
    case Problem::Overload:
        return "overload";
    case Problem::LoadChanged:
        return "load_changed";
    case Problem::Io:
        return "io_unavailable";
    case Problem::OverTemperature:
        return "over_temperature";
    case Problem::NoTemperatureRise:
        return "no_temperature_rise";
    case Problem::RunTimeout:
        return "run_timeout";
    case Problem::Airflow:
        return "airflow_lost";
    }
    return "unknown";
}
bool parseFiniteNumber(const char *text, float &value) {
    if (text == nullptr || *text == '\0')
        return false;
    char *end = nullptr;
    errno = 0;
    const float parsed = std::strtof(text, &end);
    if (end == text || *end != '\0' || errno == ERANGE || !std::isfinite(parsed))
        return false;
    value = parsed;
    return true;
}
} // namespace full
} // namespace agridry
