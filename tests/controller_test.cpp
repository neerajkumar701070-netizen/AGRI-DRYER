#include "controller.h"
#include "telemetry.h"

#include <cmath>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <string>

#define CHECK(expression) do { if (!(expression)) { \
    throw std::runtime_error(std::string(__FILE__) + ":" + std::to_string(__LINE__) + ": " #expression); \
} } while (false)

using namespace agridry;

namespace {
SensorSample good(std::uint32_t now, float c = 35.0f, float rh = 60.0f,
                  float ambient = 28.0f, float ambientRh = 50.0f) {
    SensorSample s;
    s.sampledAtMs = now;
    s.chamberC = c;
    s.chamberRhPct = rh;
    s.ambientC = ambient;
    s.ambientRhPct = ambientRh;
    s.valid = true;
    return s;
}

void initial_state_is_safe() {
    Controller c;
    CHECK(c.state() == State::Idle);
    CHECK(c.fault() == Fault::None);
    CHECK(!c.outputs().heater && !c.outputs().fan);
    CHECK(!c.start(0));
    CHECK(!c.reset(0));
}

void start_stop_and_no_automatic_restart() {
    Controller c;
    c.observe(good(0), 0);
    CHECK(c.start(0));
    CHECK(!c.start(1));
    CHECK(c.state() == State::Running);
    c.stop();
    CHECK(c.state() == State::Idle);
    CHECK(!c.outputs().fan && !c.outputs().heater);
    c.observe(good(100), 100);
    CHECK(c.state() == State::Idle);
    CHECK(c.start(100));
}

void temperature_fan_has_hysteresis() {
    Controller c;
    c.observe(good(0, 42.0f), 0);
    CHECK(c.start(0));
    CHECK(c.outputs().fan);
    c.observe(good(1, 40.0f), 1);
    CHECK(c.outputs().fan);
    c.observe(good(2, 38.0f), 2);
    CHECK(!c.outputs().fan);
    c.observe(good(3, 40.0f), 3);
    CHECK(!c.outputs().fan);
}

void humidity_fan_requires_drier_air() {
    Controller c;
    c.observe(good(0, 35.0f, 75.0f, 40.0f, 90.0f), 0);
    CHECK(c.start(0));
    CHECK(!c.outputs().fan);
    c.observe(good(1, 35.0f, 75.0f, 28.0f, 50.0f), 1);
    CHECK(c.outputs().fan);
    c.observe(good(2, 35.0f, 68.0f), 2);
    CHECK(c.outputs().fan);
    c.observe(good(3, 35.0f, 65.0f), 3);
    CHECK(!c.outputs().fan);
}

void humidity_latch_releases_when_outside_gets_wetter() {
    Controller c;
    c.observe(good(0, 35.0f, 75.0f), 0);
    CHECK(c.start(0));
    CHECK(c.outputs().fan);
    c.observe(good(1, 35.0f, 75.0f, 40.0f, 90.0f), 1);
    CHECK(!c.outputs().fan);
}

void heat_ventilation_ignores_humidity_advantage() {
    Controller c;
    c.observe(good(0, 45.0f, 60.0f, 50.0f, 90.0f), 0);
    CHECK(c.start(0));
    CHECK(c.outputs().fan);
    CHECK(!c.outputs().heater);
}

void heater_disabled_by_default() {
    Controller c;
    c.observe(good(0, 20.0f, 40.0f), 0);
    CHECK(c.start(0));
    CHECK(!c.outputs().heater);
}

void optional_heater_hysteresis_and_fan_interlock() {
    ControlConfig config;
    config.allowHeater = true;
    Controller c(config);
    c.observe(good(0, 35.0f), 0);
    CHECK(c.start(0));
    CHECK(c.outputs().heater);
    c.observe(good(1, 39.0f), 1);
    CHECK(c.outputs().heater);
    c.observe(good(2, 40.0f), 2);
    CHECK(!c.outputs().heater);
    c.observe(good(3, 39.0f), 3);
    CHECK(!c.outputs().heater);
    c.observe(good(4, 38.0f), 4);
    CHECK(c.outputs().heater);
    c.observe(good(5, 35.0f, 80.0f), 5);
    CHECK(c.outputs().fan && !c.outputs().heater);
    c.stop();
    CHECK(!c.outputs().heater && !c.outputs().fan);
}

void overtemperature_is_latched_at_boundary() {
    Controller c;
    c.observe(good(0, 55.0f), 0);
    CHECK(c.state() == State::Fault);
    CHECK(c.fault() == Fault::OverTemperature);
    CHECK(c.outputs().fan && !c.outputs().heater);
    CHECK(!c.start(0));
    c.stop();
    CHECK(c.state() == State::Fault);
    c.observe(good(1, 54.0f), 1);
    CHECK(!c.reset(1));
    c.observe(good(2, 53.0f), 2);
    CHECK(c.reset(2));
    CHECK(c.state() == State::Idle && c.fault() == Fault::None);
    CHECK(!c.outputs().heater && !c.outputs().fan);
}

void bad_sample_latches_even_when_idle() {
    Controller c;
    SensorSample s = good(0);
    s.valid = false;
    c.observe(s, 0);
    CHECK(c.fault() == Fault::InvalidSensor);
    CHECK(!c.reset(0));
    c.observe(good(1), 1);
    CHECK(c.state() == State::Fault);
    CHECK(c.reset(1));
    CHECK(c.state() == State::Idle);
}

void all_sensor_fields_are_validated() {
    const float bad[] = {std::numeric_limits<float>::quiet_NaN(),
                         std::numeric_limits<float>::infinity(),
                         -std::numeric_limits<float>::infinity()};
    for (float value : bad) {
        for (int field = 0; field < 4; ++field) {
            Controller c;
            SensorSample s = good(0);
            if (field == 0) s.chamberC = value;
            if (field == 1) s.chamberRhPct = value;
            if (field == 2) s.ambientC = value;
            if (field == 3) s.ambientRhPct = value;
            c.observe(s, 0);
            CHECK(c.fault() == Fault::InvalidSensor);
            CHECK(!c.outputs().heater);
        }
    }
    SensorSample s = good(0);
    s.ambientRhPct = 100.1f;
    CHECK(!validSample(s));
    s = good(0); s.chamberRhPct = -0.1f; CHECK(!validSample(s));
    s = good(0); s.ambientC = -20.1f; CHECK(!validSample(s));
    s = good(0); s.chamberC = 80.1f; CHECK(!validSample(s));
    s = good(0, -20.0f, 0.0f, 80.0f, 100.0f); CHECK(validSample(s));
}

void stale_data_faults_without_new_sample() {
    Controller c;
    c.observe(good(100), 100);
    CHECK(c.start(100));
    c.tick(10100);
    CHECK(c.state() == State::Running);
    c.tick(10101);
    CHECK(c.fault() == Fault::StaleSensor);
    CHECK(c.outputs().fan && !c.outputs().heater);
    CHECK(!c.reset(10101));
    c.observe(good(10102), 10102);
    CHECK(c.reset(10102));
}

void stale_idle_sample_cannot_start() {
    Controller c;
    c.observe(good(0), 0);
    CHECK(!c.start(10001));
    CHECK(c.fault() == Fault::StaleSensor);
}

void future_timestamp_is_not_fresh() {
    Controller c;
    c.observe(good(1000), 999);
    CHECK(c.fault() == Fault::StaleSensor);
}

void freshness_handles_millis_rollover() {
    const std::uint32_t nearWrap = 0xfffffff0UL;
    Controller c;
    c.observe(good(nearWrap), nearWrap);
    CHECK(c.start(nearWrap));
    c.tick(nearWrap + 10000U);
    CHECK(c.state() == State::Running);
    c.tick(nearWrap + 10001U);
    CHECK(c.fault() == Fault::StaleSensor);
}

void maximum_runtime_is_a_fault_not_completion() {
    ControlConfig config;
    config.maximumRunMs = 5000;
    Controller c(config);
    c.observe(good(0), 0);
    CHECK(c.start(0));
    c.tick(4999);
    CHECK(c.state() == State::Running);
    c.observe(good(5000), 5000);
    CHECK(c.fault() == Fault::RunTimeout);
    CHECK(c.outputs().fan && !c.outputs().heater);
    CHECK(c.reset(5000));
    CHECK(c.start(5000));
    c.tick(9999);
    CHECK(c.state() == State::Running);
}

void maximum_runtime_handles_rollover() {
    ControlConfig config;
    config.maximumRunMs = 1000;
    Controller c(config);
    const std::uint32_t nearWrap = 0xfffffff0UL;
    c.observe(good(nearWrap), nearWrap);
    CHECK(c.start(nearWrap));
    c.observe(good(nearWrap + 999U), nearWrap + 999U);
    CHECK(c.state() == State::Running);
    c.tick(nearWrap + 1000U);
    CHECK(c.fault() == Fault::RunTimeout);
}

void first_fault_is_preserved() {
    Controller c;
    c.observe(good(0, 55.0f), 0);
    SensorSample s = good(1); s.valid = false;
    c.observe(s, 1);
    CHECK(c.fault() == Fault::OverTemperature);
    CHECK(!c.reset(1));
}

void invalid_configuration_cannot_be_reset() {
    ControlConfig config;
    config.targetC = config.maximumC;
    Controller c(config);
    CHECK(c.fault() == Fault::Configuration);
    c.observe(good(0), 0);
    CHECK(!c.reset(0));
    CHECK(!c.start(0));
    CHECK(!c.outputs().heater);
}

void configuration_validation_rejects_bad_values() {
    ControlConfig c;
    CHECK(validConfiguration(c));
    c.maximumRunMs = 0; CHECK(!validConfiguration(c));
    c = ControlConfig(); c.sensorTimeoutMs = 0; CHECK(!validConfiguration(c));
    c = ControlConfig(); c.maximumRunMs = 0x80000000UL; CHECK(!validConfiguration(c));
    c = ControlConfig(); c.sensorTimeoutMs = 0xffffffffUL; CHECK(!validConfiguration(c));
    c = ControlConfig(); c.temperatureHysteresisC = 0; CHECK(!validConfiguration(c));
    c = ControlConfig(); c.humidityHysteresisPct = c.ventilationRhPct; CHECK(!validConfiguration(c));
    c = ControlConfig(); c.dryingAdvantageGm3 = 0; CHECK(!validConfiguration(c));
    c = ControlConfig(); c.targetC = std::numeric_limits<float>::quiet_NaN(); CHECK(!validConfiguration(c));
    c = ControlConfig(); c.maximumC = std::numeric_limits<float>::infinity(); CHECK(!validConfiguration(c));
    c = ControlConfig(); c.ventilationRhPct = 101; CHECK(!validConfiguration(c));
}

void absolute_humidity_sanity() {
    CHECK(std::fabs(absoluteHumidityGm3(20.0f, 50.0f) - 8.64f) < 0.1f);
    CHECK(absoluteHumidityGm3(20.0f, 0.0f) == 0.0f);
    CHECK(absoluteHumidityGm3(40.0f, 50.0f) > absoluteHumidityGm3(20.0f, 50.0f));
}

void telemetry_is_bounded_and_null_safe() {
    Controller c;
    char line[640];
    CHECK(formatTelemetry(line, sizeof(line), c, 0, true, false));
    CHECK(std::string(line).find("\"chamber_c\":null") != std::string::npos);
    CHECK(std::string(line).find("\"sensor_age_ms\":null") != std::string::npos);
    char tiny[4] = {'x', 'x', 'x', '\0'};
    CHECK(!formatTelemetry(tiny, sizeof(tiny), c, 0, true, false));
    CHECK(tiny[0] == '\0');
    CHECK(!formatTelemetry(nullptr, 0, c, 0, true, false));
    CHECK(!formatTelemetry(line, 0, c, 0, true, false));
    SensorSample s = good(0); s.chamberC = std::numeric_limits<float>::quiet_NaN();
    c.observe(s, 0);
    CHECK(formatTelemetry(line, sizeof(line), c, 1, true, false));
    CHECK(std::string(line).find("\"chamber_c\":null") != std::string::npos);
    CHECK(std::string(line).find("\"fan_output\":false") != std::string::npos);
    CHECK(std::string(line).find("\"sensor_age_ms\":1") != std::string::npos);
    s.chamberC = std::numeric_limits<float>::max();
    c.observe(s, 2);
    CHECK(formatTelemetry(line, sizeof(line), c, 2, true, false));
    CHECK(std::string(line).find("\"chamber_c\":null") != std::string::npos);
}

void telemetry_distinguishes_requested_and_physical_outputs() {
    Controller c;
    c.observe(good(0, 45.0f), 0);
    CHECK(c.start(0));
    char line[640];
    CHECK(formatTelemetry(line, sizeof(line), c, 0, true, false));
    CHECK(std::string(line).find("\"fan_requested\":true") != std::string::npos);
    CHECK(std::string(line).find("\"fan_output\":false") != std::string::npos);
    CHECK(formatTelemetry(line, sizeof(line), c, 0, false, true));
    CHECK(std::string(line).find("\"fan_output\":true") != std::string::npos);
    CHECK(std::string(line).find("\"heater_output\":false") != std::string::npos);
}
} // namespace

int main() {
    struct Test { const char* name; void (*run)(); };
#define TEST(name) {#name, name}
    const Test tests[] = {
        TEST(initial_state_is_safe), TEST(start_stop_and_no_automatic_restart),
        TEST(temperature_fan_has_hysteresis), TEST(humidity_fan_requires_drier_air),
        TEST(humidity_latch_releases_when_outside_gets_wetter),
        TEST(heat_ventilation_ignores_humidity_advantage), TEST(heater_disabled_by_default),
        TEST(optional_heater_hysteresis_and_fan_interlock), TEST(overtemperature_is_latched_at_boundary),
        TEST(bad_sample_latches_even_when_idle), TEST(all_sensor_fields_are_validated),
        TEST(stale_data_faults_without_new_sample), TEST(stale_idle_sample_cannot_start),
        TEST(future_timestamp_is_not_fresh), TEST(freshness_handles_millis_rollover),
        TEST(maximum_runtime_is_a_fault_not_completion), TEST(maximum_runtime_handles_rollover),
        TEST(first_fault_is_preserved), TEST(invalid_configuration_cannot_be_reset),
        TEST(configuration_validation_rejects_bad_values), TEST(absolute_humidity_sanity),
        TEST(telemetry_is_bounded_and_null_safe), TEST(telemetry_distinguishes_requested_and_physical_outputs),
    };
#undef TEST
    unsigned int passed = 0;
    for (const Test& test : tests) {
        try {
            test.run();
            std::printf("PASS %s\n", test.name);
            ++passed;
        } catch (const std::exception& error) {
            std::fprintf(stderr, "FAIL %s: %s\n", test.name, error.what());
            return 1;
        }
    }
    std::printf("%u controller tests passed.\n", passed);
    return 0;
}
