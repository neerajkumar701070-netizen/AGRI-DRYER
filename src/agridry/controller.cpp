#include "controller.h"

#include <cmath>

namespace agridry {
namespace {
const std::uint32_t kMaximumInterval = 0x7fffffffUL;

bool inRange(float value, float low, float high) {
    return std::isfinite(value) && value >= low && value <= high;
}
} // namespace

bool validConfiguration(const ControlConfig& c) {
    return inRange(c.targetC, -10.0f, 70.0f) &&
           inRange(c.maximumC, 0.0f, 80.0f) &&
           inRange(c.temperatureHysteresisC, 0.1f, 10.0f) &&
           c.targetC - c.temperatureHysteresisC >= -20.0f &&
           c.targetC + c.temperatureHysteresisC < c.maximumC &&
           inRange(c.ventilationRhPct, 1.0f, 100.0f) &&
           inRange(c.humidityHysteresisPct, 0.1f, 50.0f) &&
           c.humidityHysteresisPct < c.ventilationRhPct &&
           inRange(c.dryingAdvantageGm3, 0.01f, 20.0f) &&
           c.sensorTimeoutMs > 0 && c.sensorTimeoutMs <= kMaximumInterval &&
           c.maximumRunMs > 0 && c.maximumRunMs <= kMaximumInterval;
}

bool validSample(const SensorSample& s) {
    return s.valid && inRange(s.chamberC, -20.0f, 80.0f) &&
           inRange(s.ambientC, -20.0f, 80.0f) &&
           inRange(s.chamberRhPct, 0.0f, 100.0f) &&
           inRange(s.ambientRhPct, 0.0f, 100.0f);
}

float absoluteHumidityGm3(float temperatureC, float relativeHumidityPct) {
    // Magnus approximation, used only as a ventilation heuristic, not moisture metrology.
    const float vapourPressureHpa = 6.112f *
        std::exp((17.67f * temperatureC) / (temperatureC + 243.5f));
    return 216.7f * (relativeHumidityPct / 100.0f) * vapourPressureHpa /
           (temperatureC + 273.15f);
}

Controller::Controller(const ControlConfig& config) : config_(config) {
    if (!validConfiguration(config_)) {
        latchFault(Fault::Configuration);
    }
}

bool Controller::sensorReady(std::uint32_t nowMs) const {
    return hasSample_ && validSample(sample_) &&
           static_cast<std::uint32_t>(nowMs - sample_.sampledAtMs) <= config_.sensorTimeoutMs;
}

void Controller::latchFault(Fault fault) {
    if (state_ != State::Fault) {
        state_ = State::Fault;
        fault_ = fault; // Preserve the first cause until an explicit, safe reset.
    }
    outputs_.heater = false;
    outputs_.fan = true; // Cooling request only; the hardware layer may be disarmed.
}

void Controller::observe(const SensorSample& sample, std::uint32_t nowMs) {
    sample_ = sample;
    hasSample_ = true;
    tick(nowMs);
}

void Controller::tick(std::uint32_t nowMs) {
    if (state_ == State::Fault || !hasSample_) {
        return;
    }
    if (!validSample(sample_)) {
        latchFault(Fault::InvalidSensor);
        return;
    }
    if (!sensorReady(nowMs)) {
        latchFault(Fault::StaleSensor);
        return;
    }
    if (sample_.chamberC >= config_.maximumC) {
        latchFault(Fault::OverTemperature);
        return;
    }
    if (state_ != State::Running) {
        return;
    }
    if (static_cast<std::uint32_t>(nowMs - startedAtMs_) >= config_.maximumRunMs) {
        latchFault(Fault::RunTimeout);
        return;
    }
    regulate();
}

bool Controller::start(std::uint32_t nowMs) {
    tick(nowMs);
    if (state_ != State::Idle || !sensorReady(nowMs)) {
        return false;
    }
    state_ = State::Running;
    startedAtMs_ = nowMs;
    thermalVentilation_ = false;
    humidityVentilation_ = false;
    regulate();
    return true;
}

void Controller::stop() {
    if (state_ == State::Fault) {
        return; // A stop command must never bypass a latched safety fault.
    }
    state_ = State::Idle;
    outputs_ = Outputs();
    thermalVentilation_ = false;
    humidityVentilation_ = false;
}

bool Controller::reset(std::uint32_t nowMs) {
    if (state_ != State::Fault || fault_ == Fault::Configuration ||
        !sensorReady(nowMs) ||
        sample_.chamberC > config_.maximumC - config_.temperatureHysteresisC) {
        return false;
    }
    state_ = State::Idle;
    fault_ = Fault::None;
    outputs_ = Outputs();
    thermalVentilation_ = false;
    humidityVentilation_ = false;
    return true; // Reset never restarts a drying session.
}

void Controller::regulate() {
    if (sample_.chamberC >= config_.targetC + config_.temperatureHysteresisC) {
        thermalVentilation_ = true;
    } else if (sample_.chamberC <= config_.targetC - config_.temperatureHysteresisC) {
        thermalVentilation_ = false;
    }

    const float dryingAdvantage =
        absoluteHumidityGm3(sample_.chamberC, sample_.chamberRhPct) -
        absoluteHumidityGm3(sample_.ambientC, sample_.ambientRhPct);
    if (sample_.chamberRhPct >= config_.ventilationRhPct &&
        dryingAdvantage >= config_.dryingAdvantageGm3) {
        humidityVentilation_ = true;
    } else if (sample_.chamberRhPct <= config_.ventilationRhPct - config_.humidityHysteresisPct ||
               dryingAdvantage <= 0.0f) {
        humidityVentilation_ = false;
    }

    outputs_.fan = thermalVentilation_ || humidityVentilation_;
    if (!config_.allowHeater || outputs_.fan || sample_.chamberC >= config_.targetC) {
        outputs_.heater = false;
    } else if (sample_.chamberC <= config_.targetC - config_.temperatureHysteresisC) {
        outputs_.heater = true;
    }
}

const char* stateName(State state) {
    switch (state) {
    case State::Idle: return "idle";
    case State::Running: return "running";
    case State::Fault: return "fault";
    }
    return "unknown";
}

const char* faultName(Fault fault) {
    switch (fault) {
    case Fault::None: return "none";
    case Fault::Configuration: return "configuration";
    case Fault::InvalidSensor: return "invalid_sensor";
    case Fault::StaleSensor: return "stale_sensor";
    case Fault::OverTemperature: return "over_temperature";
    case Fault::RunTimeout: return "run_timeout";
    }
    return "unknown";
}

} // namespace agridry
