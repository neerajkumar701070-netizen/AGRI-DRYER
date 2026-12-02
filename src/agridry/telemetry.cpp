#include "telemetry.h"

#include <cmath>
#include <cstdio>

namespace agridry {
namespace {
const char* boolean(bool value) { return value ? "true" : "false"; }

void number(char* buffer, std::size_t capacity, float value, bool available) {
    if (available && std::isfinite(value)) {
        const int length = std::snprintf(buffer, capacity, "%.2f", static_cast<double>(value));
        if (length >= 0 && static_cast<std::size_t>(length) < capacity) {
            return;
        }
    }
    std::snprintf(buffer, capacity, "null"); // Never publish a truncated diagnostic number.
}
} // namespace

bool formatTelemetry(char* buffer, std::size_t capacity, const Controller& c,
                     std::uint32_t nowMs, bool simulated, bool outputsEnabled) {
    if (buffer == nullptr || capacity == 0) {
        return false;
    }
    const SensorSample& s = c.sample();
    const Outputs requested = c.outputs();
    char chamberC[24], chamberRh[24], ambientC[24], ambientRh[24], age[24];
    number(chamberC, sizeof(chamberC), s.chamberC, c.hasSample());
    number(chamberRh, sizeof(chamberRh), s.chamberRhPct, c.hasSample());
    number(ambientC, sizeof(ambientC), s.ambientC, c.hasSample());
    number(ambientRh, sizeof(ambientRh), s.ambientRhPct, c.hasSample());
    if (c.hasSample()) {
        std::snprintf(age, sizeof(age), "%lu",
                      static_cast<unsigned long>(static_cast<std::uint32_t>(nowMs - s.sampledAtMs)));
    } else {
        std::snprintf(age, sizeof(age), "null");
    }
    const int length = std::snprintf(buffer, capacity,
        "{\"type\":\"telemetry\",\"uptime_ms\":%lu,\"sensor_mode\":\"%s\","
        "\"state\":\"%s\",\"fault\":\"%s\",\"sensor_ok\":%s,\"sensor_age_ms\":%s,"
        "\"chamber_c\":%s,\"chamber_rh_pct\":%s,\"ambient_c\":%s,\"ambient_rh_pct\":%s,"
        "\"fan_requested\":%s,\"heater_requested\":%s,\"outputs_enabled\":%s,"
        "\"fan_output\":%s,\"heater_output\":%s}",
        static_cast<unsigned long>(nowMs), simulated ? "simulated" : "hardware",
        stateName(c.state()), faultName(c.fault()), boolean(c.sensorReady(nowMs)), age,
        chamberC, chamberRh, ambientC, ambientRh,
        boolean(requested.fan), boolean(requested.heater), boolean(outputsEnabled),
        boolean(outputsEnabled && requested.fan),
        boolean(outputsEnabled && c.heaterPermitted() && requested.heater));
    if (length < 0 || static_cast<std::size_t>(length) >= capacity) {
        buffer[0] = '\0';
        return false;
    }
    return true;
}

} // namespace agridry
