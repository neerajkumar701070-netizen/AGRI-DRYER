#pragma once

#include <cstdint>

namespace agridry {

enum class State { Idle, Running, Fault };
enum class Fault { None, Configuration, InvalidSensor, StaleSensor, OverTemperature, RunTimeout };

struct ControlConfig {
    float targetC = 40.0f;
    float maximumC = 55.0f;
    float temperatureHysteresisC = 2.0f;
    float ventilationRhPct = 70.0f;
    float humidityHysteresisPct = 5.0f;
    float dryingAdvantageGm3 = 0.5f;
    std::uint32_t sensorTimeoutMs = 10000;
    std::uint32_t maximumRunMs = 6UL * 60UL * 60UL * 1000UL;
    bool allowHeater = false;
};

struct SensorSample {
    std::uint32_t sampledAtMs = 0;
    float chamberC = 0.0f;
    float chamberRhPct = 0.0f;
    float ambientC = 0.0f;
    float ambientRhPct = 0.0f;
    bool valid = false;
};

struct Outputs {
    bool fan = false;
    bool heater = false;
};

// This portable controller never touches GPIO, Wi-Fi, or the system clock.
class Controller {
public:
    explicit Controller(const ControlConfig& config = ControlConfig());
    void observe(const SensorSample& sample, std::uint32_t nowMs);
    void tick(std::uint32_t nowMs);
    bool start(std::uint32_t nowMs);
    void stop();
    bool reset(std::uint32_t nowMs);

    State state() const { return state_; }
    Fault fault() const { return fault_; }
    Outputs outputs() const { return outputs_; }
    const SensorSample& sample() const { return sample_; }
    bool hasSample() const { return hasSample_; }
    bool sensorReady(std::uint32_t nowMs) const;
    bool heaterPermitted() const { return config_.allowHeater; }

private:
    void latchFault(Fault fault);
    void regulate();

    ControlConfig config_;
    SensorSample sample_;
    Outputs outputs_;
    State state_ = State::Idle;
    Fault fault_ = Fault::None;
    bool hasSample_ = false;
    bool thermalVentilation_ = false;
    bool humidityVentilation_ = false;
    std::uint32_t startedAtMs_ = 0;
};

bool validConfiguration(const ControlConfig& config);
bool validSample(const SensorSample& sample);
float absoluteHumidityGm3(float temperatureC, float relativeHumidityPct);
const char* stateName(State state);
const char* faultName(Fault fault);

} // namespace agridry
