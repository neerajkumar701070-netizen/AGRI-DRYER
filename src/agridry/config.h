#pragma once

#include "controller.h"

// Copy production/local_config.example.h here as local_config.h to opt into hardware.
#if !defined(AGRIDRY_IGNORE_LOCAL_CONFIG) && defined(__has_include)
#  if __has_include("local_config.h")
#    include "local_config.h"
#  endif
#endif

#ifndef AGRIDRY_SIMULATED_SENSORS
#  define AGRIDRY_SIMULATED_SENSORS 1
#endif
#ifndef AGRIDRY_ENABLE_OUTPUTS
#  define AGRIDRY_ENABLE_OUTPUTS 0
#endif
#ifndef AGRIDRY_ENABLE_HEATER
#  define AGRIDRY_ENABLE_HEATER 0
#endif
#ifndef AGRIDRY_CHAMBER_SENSOR_PIN
#  define AGRIDRY_CHAMBER_SENSOR_PIN -1
#endif
#ifndef AGRIDRY_AMBIENT_SENSOR_PIN
#  define AGRIDRY_AMBIENT_SENSOR_PIN -1
#endif
#ifndef AGRIDRY_FAN_PIN
#  define AGRIDRY_FAN_PIN -1
#endif
#ifndef AGRIDRY_HEATER_PIN
#  define AGRIDRY_HEATER_PIN -1
#endif
#ifndef AGRIDRY_FAN_ACTIVE_HIGH
#  define AGRIDRY_FAN_ACTIVE_HIGH 1
#endif
#ifndef AGRIDRY_HEATER_ACTIVE_HIGH
#  define AGRIDRY_HEATER_ACTIVE_HIGH 1
#endif
#ifndef AGRIDRY_TARGET_C
#  define AGRIDRY_TARGET_C 40.0f
#endif
#ifndef AGRIDRY_MAXIMUM_C
#  define AGRIDRY_MAXIMUM_C 55.0f
#endif
#ifndef AGRIDRY_TEMPERATURE_HYSTERESIS_C
#  define AGRIDRY_TEMPERATURE_HYSTERESIS_C 2.0f
#endif
#ifndef AGRIDRY_VENTILATION_RH_PCT
#  define AGRIDRY_VENTILATION_RH_PCT 70.0f
#endif
#ifndef AGRIDRY_HUMIDITY_HYSTERESIS_PCT
#  define AGRIDRY_HUMIDITY_HYSTERESIS_PCT 5.0f
#endif
#ifndef AGRIDRY_DRYING_ADVANTAGE_GM3
#  define AGRIDRY_DRYING_ADVANTAGE_GM3 0.5f
#endif
#ifndef AGRIDRY_SENSOR_TIMEOUT_MS
#  define AGRIDRY_SENSOR_TIMEOUT_MS 10000UL
#endif
#ifndef AGRIDRY_MAXIMUM_RUN_MS
#  define AGRIDRY_MAXIMUM_RUN_MS (6UL * 60UL * 60UL * 1000UL)
#endif

#if (AGRIDRY_SIMULATED_SENSORS != 0 && AGRIDRY_SIMULATED_SENSORS != 1) || \
    (AGRIDRY_ENABLE_OUTPUTS != 0 && AGRIDRY_ENABLE_OUTPUTS != 1) || \
    (AGRIDRY_ENABLE_HEATER != 0 && AGRIDRY_ENABLE_HEATER != 1) || \
    (AGRIDRY_FAN_ACTIVE_HIGH != 0 && AGRIDRY_FAN_ACTIVE_HIGH != 1) || \
    (AGRIDRY_HEATER_ACTIVE_HIGH != 0 && AGRIDRY_HEATER_ACTIVE_HIGH != 1)
#  error "AgriDry mode and polarity switches must be 0 or 1."
#endif
#if AGRIDRY_ENABLE_OUTPUTS && AGRIDRY_SIMULATED_SENSORS
#  error "Physical outputs cannot be enabled with simulated sensors."
#endif
#if AGRIDRY_ENABLE_HEATER && !AGRIDRY_ENABLE_OUTPUTS
#  error "Heater permission requires physical outputs to be explicitly enabled."
#endif

namespace agridry {
namespace config {
constexpr bool simulated = AGRIDRY_SIMULATED_SENSORS != 0;
constexpr bool outputsEnabled = AGRIDRY_ENABLE_OUTPUTS != 0;
constexpr bool heaterEnabled = AGRIDRY_ENABLE_HEATER != 0;
constexpr int chamberSensorPin = AGRIDRY_CHAMBER_SENSOR_PIN;
constexpr int ambientSensorPin = AGRIDRY_AMBIENT_SENSOR_PIN;
constexpr int fanPin = AGRIDRY_FAN_PIN;
constexpr int heaterPin = AGRIDRY_HEATER_PIN;
constexpr bool fanActiveHigh = AGRIDRY_FAN_ACTIVE_HIGH != 0;
constexpr bool heaterActiveHigh = AGRIDRY_HEATER_ACTIVE_HIGH != 0;
constexpr std::uint32_t sampleIntervalMs = 2500; // DHT22 requires at least two seconds.
constexpr std::uint32_t telemetryIntervalMs = 5000;

// Conservative starter allowlists, NOT a substitute for the exact board schematic.
// Avoid boot-strapping, native USB, and common flash/PSRAM pins.
#if defined(ARDUINO_ARCH_ESP8266)
constexpr bool usablePin(int pin) {
    return pin == 4 || pin == 5 || pin == 12 || pin == 13 || pin == 14;
}
#elif defined(ARDUINO_ARCH_ESP32) && defined(CONFIG_IDF_TARGET_ESP32S3)
constexpr bool usablePin(int pin) { return pin >= 4 && pin <= 18; }
#else
#  error "Supported targets are ESP8266 NodeMCU and ESP32-S3."
#endif

static_assert(simulated || (usablePin(chamberSensorPin) && usablePin(ambientSensorPin)),
              "Real sensors need two configured, supported GPIOs.");
static_assert(simulated || chamberSensorPin != ambientSensorPin,
              "Each DHT22 needs a different data GPIO.");
static_assert(!outputsEnabled || usablePin(fanPin), "Configure a supported fan GPIO.");
static_assert(!heaterEnabled || usablePin(heaterPin), "Configure a supported heater GPIO.");
static_assert(!outputsEnabled || heaterPin == -1 || usablePin(heaterPin),
              "A configured heater pin must be supported, even when heating is disabled.");
static_assert(!outputsEnabled ||
              (fanPin != chamberSensorPin && fanPin != ambientSensorPin),
              "Fan and sensor GPIOs must not overlap.");
static_assert(!outputsEnabled || heaterPin == -1 ||
              (heaterPin != chamberSensorPin && heaterPin != ambientSensorPin && heaterPin != fanPin),
              "Heater GPIO must not overlap any other GPIO.");
static_assert(AGRIDRY_SENSOR_TIMEOUT_MS >= sampleIntervalMs * 2 &&
              AGRIDRY_SENSOR_TIMEOUT_MS <= 0x7fffffffUL,
              "Sensor timeout must allow two sample intervals and be less than 2^31 ms.");
static_assert(AGRIDRY_MAXIMUM_RUN_MS > 0 && AGRIDRY_MAXIMUM_RUN_MS <= 0x7fffffffUL,
              "Maximum run time must be positive and less than 2^31 ms.");

inline ControlConfig control() {
    ControlConfig c;
    c.targetC = AGRIDRY_TARGET_C;
    c.maximumC = AGRIDRY_MAXIMUM_C;
    c.temperatureHysteresisC = AGRIDRY_TEMPERATURE_HYSTERESIS_C;
    c.ventilationRhPct = AGRIDRY_VENTILATION_RH_PCT;
    c.humidityHysteresisPct = AGRIDRY_HUMIDITY_HYSTERESIS_PCT;
    c.dryingAdvantageGm3 = AGRIDRY_DRYING_ADVANTAGE_GM3;
    c.sensorTimeoutMs = AGRIDRY_SENSOR_TIMEOUT_MS;
    c.maximumRunMs = AGRIDRY_MAXIMUM_RUN_MS;
    c.allowHeater = heaterEnabled;
    return c;
}
} // namespace config
} // namespace agridry
