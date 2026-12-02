#pragma once

// Copy to src/agridry/local_config.h (ignored by Git).
// This enables REAL SENSORS, but intentionally leaves ALL ACTUATORS DISABLED.
// Example GPIO numbers only: verify the exact board schematic before wiring.
#define AGRIDRY_SIMULATED_SENSORS 0
#define AGRIDRY_ENABLE_OUTPUTS 0
#define AGRIDRY_ENABLE_HEATER 0

#if defined(ARDUINO_ARCH_ESP8266)
#  define AGRIDRY_CHAMBER_SENSOR_PIN 4  // NodeMCU D2
#  define AGRIDRY_AMBIENT_SENSOR_PIN 12 // NodeMCU D6
#  define AGRIDRY_FAN_PIN 5             // NodeMCU D1, external driver input ONLY
#  define AGRIDRY_HEATER_PIN 14         // NodeMCU D5, optional driver input ONLY
#elif defined(ARDUINO_ARCH_ESP32) && defined(CONFIG_IDF_TARGET_ESP32S3)
#  define AGRIDRY_CHAMBER_SENSOR_PIN 4
#  define AGRIDRY_AMBIENT_SENSOR_PIN 5
#  define AGRIDRY_FAN_PIN 6
#  define AGRIDRY_HEATER_PIN 7
#else
#  error "Select the ESP8266 NodeMCU or ESP32-S3 target."
#endif

// Match the actual driver input polarity; determine this WITHOUT actuator power.
#define AGRIDRY_FAN_ACTIVE_HIGH 1
#define AGRIDRY_HEATER_ACTIVE_HIGH 1

// Demonstration defaults, NOT a validated coffee/food processing recipe.
#define AGRIDRY_TARGET_C 40.0f
#define AGRIDRY_MAXIMUM_C 55.0f
#define AGRIDRY_TEMPERATURE_HYSTERESIS_C 2.0f
#define AGRIDRY_VENTILATION_RH_PCT 70.0f
#define AGRIDRY_HUMIDITY_HYSTERESIS_PCT 5.0f
#define AGRIDRY_DRYING_ADVANTAGE_GM3 0.5f
#define AGRIDRY_SENSOR_TIMEOUT_MS 10000UL
#define AGRIDRY_MAXIMUM_RUN_MS (6UL * 60UL * 60UL * 1000UL)
