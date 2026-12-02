#pragma once

#include <cstdint>

namespace agridry {
namespace full {

enum class Phase : std::uint8_t { Setup, Drying, Paused, TargetReached, Finished, Fault };
enum class Problem : std::uint8_t {
    None,
    Configuration,
    Environment,
    StaleEnvironment,
    Scale,
    StaleScale,
    Overload,
    LoadChanged,
    Io,
    OverTemperature,
    NoTemperatureRise,
    RunTimeout,
    Airflow
};

struct Recipe {
    float initialMoisturePct = 55.0f;
    float finalMoisturePct = 11.0f;
    float setpointC = 40.0f;
};

struct Limits {
    float maximumC = 55.0f;
    float minimumLoadG = 50.0f;
    float maximumLoadG = 50000.0f;
    float stableBandG = 5.0f;
    std::uint32_t environmentTimeoutMs = 10000;
    std::uint32_t scaleTimeoutMs = 2000;
    std::uint32_t ioTimeoutMs = 500;
    std::uint32_t targetConfirmMs = 60000;
    std::uint32_t maximumRunMs = 24UL * 60UL * 60UL * 1000UL;
    std::uint32_t noRiseTimeoutMs = 15UL * 60UL * 1000UL;
    bool monitorPhysicalHeating = false;
};

struct Reading {
    float insideC = 0;
    float insideRh = 0;
    float outsideC = 0;
    float outsideRh = 0;
    float maximumObservedC = 0;
    float weightG = 0;
    std::uint32_t environmentAtMs = 0;
    std::uint32_t weightAtMs = 0;
    std::uint32_t ioAtMs = 0;
    bool environmentValid = false;
    bool scaleConnected = false;
    bool calibrated = false;
    bool stable = false;
    bool overload = false;
    bool ioHealthy = false;
    bool doorClosed = false;
    bool airflowProven = false;
};

struct Demand {
    float heaterPct = 0;
    bool fan = false;
};

struct SavedSession {
    Recipe recipe;
    Phase phase = Phase::Setup;
    float startWeightG = 0;
    std::uint32_t activeSeconds = 0;
};

class Session {
  public:
    explicit Session(const Limits &limits = Limits());
    void update(const Reading &reading, std::uint32_t nowMs);
    bool configure(const Recipe &recipe);
    bool setTemperature(float temperatureC);
    bool start(std::uint32_t nowMs);
    bool pause(std::uint32_t nowMs);
    bool resume(std::uint32_t nowMs);
    bool continueTo(float finalMoisturePct, std::uint32_t nowMs);
    bool finish(std::uint32_t nowMs);
    bool newBatch();
    bool resetFault(std::uint32_t nowMs);
    bool restore(const SavedSession &saved, std::uint32_t nowMs);
    SavedSession saved() const;

    Phase phase() const {
        return phase_;
    }
    Problem problem() const {
        return problem_;
    }
    const char *pauseReason() const {
        return pauseReason_;
    }
    const Recipe &recipe() const {
        return recipe_;
    }
    const Reading &reading() const {
        return reading_;
    }
    Demand demand() const {
        return demand_;
    }
    float startWeightG() const {
        return startWeightG_;
    }
    float targetWeightG() const;
    float dryMatterG() const;
    float estimatedMoisturePct() const;
    float progressPct() const;
    float etaSeconds() const;
    bool etaMeasured() const {
        return rateGph_ >= 0.5f && reading_.stable && activeMs_ - lastMassPointMs_ <= 90000;
    }
    bool etaWindowReady() const {
        return rateWindowReady_;
    }
    std::uint32_t activeSeconds() const {
        return activeMs_ / 1000;
    }
    bool environmentReady(std::uint32_t nowMs) const;
    bool scaleReady(std::uint32_t nowMs) const;
    bool ready(std::uint32_t nowMs) const;
    bool configurationEditable() const {
        return phase_ == Phase::Setup;
    }
    bool scaleEditable() const {
        return phase_ == Phase::Setup;
    }
    bool targetConfirming() const {
        return confirming_;
    }
    bool hasBatch() const {
        return startWeightG_ > 0;
    }

  private:
    void fail(Problem problem);
    void regulate(std::uint32_t nowMs, float dtSeconds);
    void resetRegulation();
    void accountTime(std::uint32_t nowMs);
    void updateMassRegression();

    Limits limits_;
    Recipe recipe_;
    Reading reading_;
    Demand demand_;
    Phase phase_ = Phase::Setup;
    Phase phaseBeforeFault_ = Phase::Setup;
    Problem problem_ = Problem::None;
    const char *pauseReason_ = "none";
    float startWeightG_ = 0;
    float integral_ = 0;
    float rateGph_ = 0;
    struct MassPoint {
        std::uint32_t activeMs = 0;
        float grams = 0;
    };
    MassPoint massPoints_[32];
    unsigned massPointCount_ = 0, nextMassPoint_ = 0;
    float noRiseReferenceC_ = 0;
    std::uint32_t activeMs_ = 0;
    std::uint32_t lastUpdateMs_ = 0;
    std::uint32_t targetSinceMs_ = 0;
    std::uint32_t nextFanMs_ = 0;
    std::uint32_t noRiseSinceMs_ = 0;
    std::uint32_t lastMassPointMs_ = 0;
    std::uint32_t random_ = 0x4a719e32UL;
    bool hasClock_ = false;
    bool awaitingRestoredSamples_ = false;
    bool confirming_ = false;
    bool fanScheduled_ = false;
    bool fanTimerSet_ = false;
    bool humidityVent_ = false;
    bool thermalVent_ = false;
    bool noRiseTiming_ = false;
    bool rateWindowReady_ = false;
};

bool validRecipe(const Recipe &recipe, const Limits &limits = Limits());
const char *phaseName(Phase phase);
const char *problemName(Problem problem);
bool parseFiniteNumber(const char *text, float &value);

} // namespace full
} // namespace agridry
