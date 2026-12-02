#include "build_profile.h"
#if !defined(AGRIDRY_FULL_FEATURES) || !AGRIDRY_FULL_FEATURES
#include <Arduino.h>

#include "firmware.h"
#include "config.h"
#include "telemetry.h"

#include <cstring>

#if !AGRIDRY_SIMULATED_SENSORS
#  include <DHT.h>
#endif

namespace agridry {
namespace firmware {
namespace {
Controller controller(config::control());
std::uint32_t lastSampleMs = 0;
std::uint32_t lastTelemetryMs = 0;
char command[32];
std::size_t commandLength = 0;
bool commandOverflow = false;

#if !AGRIDRY_SIMULATED_SENSORS
DHT chamberSensor(config::chamberSensorPin, DHT22);
DHT ambientSensor(config::ambientSensorPin, DHT22);
#endif

void initialiseOutput(int pin, bool activeHigh) {
    if (pin >= 0) {
        // Set the inactive latch before switching the pin to output mode.
        digitalWrite(pin, activeHigh ? LOW : HIGH);
        pinMode(pin, OUTPUT);
    }
}

void applyOutputs() {
    if (!config::outputsEnabled) {
        return; // In the default build, no actuator GPIO is configured or written.
    }
    const Outputs requested = controller.outputs();
    const bool heat = config::heaterEnabled && requested.heater && !requested.fan;
    // Break-before-make in BOTH directions, without pulsing a running heater off each loop.
    if (config::heaterPin >= 0 && !heat) {
        digitalWrite(config::heaterPin, config::heaterActiveHigh ? LOW : HIGH);
    }
    digitalWrite(config::fanPin, requested.fan == config::fanActiveHigh ? HIGH : LOW);
    if (config::heaterPin >= 0 && heat) {
        digitalWrite(config::heaterPin, config::heaterActiveHigh ? HIGH : LOW);
    }
}

SensorSample readSensors(std::uint32_t nowMs) {
    SensorSample s;
    s.sampledAtMs = nowMs;
#if AGRIDRY_SIMULATED_SENSORS
    // Repeating demonstration values, NOT a physical drying model or a moisture estimate.
    const float phase = static_cast<float>((nowMs / config::sampleIntervalMs) % 48) / 47.0f;
    s.chamberC = 32.0f + 12.0f * phase;
    s.chamberRhPct = 78.0f - 20.0f * phase;
    s.ambientC = 29.0f;
    s.ambientRhPct = 55.0f;
    s.valid = true;
#else
    s.chamberC = chamberSensor.readTemperature();
    s.chamberRhPct = chamberSensor.readHumidity();
    s.ambientC = ambientSensor.readTemperature();
    s.ambientRhPct = ambientSensor.readHumidity();
    s.valid = true; // The controller also checks finiteness and plausible ranges.
#endif
    return s;
}

void emitTelemetry(std::uint32_t nowMs) {
    char line[640];
    if (formatTelemetry(line, sizeof(line), controller, nowMs,
                        config::simulated, config::outputsEnabled)) {
        Serial.println(line);
    } else {
        Serial.println(F("{\"type\":\"error\",\"message\":\"telemetry_buffer\"}"));
    }
}

void acknowledge(bool accepted) {
    Serial.println(accepted ? F("{\"type\":\"ack\",\"accepted\":true}")
                            : F("{\"type\":\"ack\",\"accepted\":false}"));
}

void executeCommand(std::uint32_t nowMs) {
    command[commandLength] = '\0';
    if (std::strcmp(command, "start") == 0) {
        acknowledge(controller.start(nowMs));
    } else if (std::strcmp(command, "stop") == 0) {
        controller.stop();
        acknowledge(true);
    } else if (std::strcmp(command, "reset") == 0) {
        acknowledge(controller.reset(nowMs));
    } else if (std::strcmp(command, "status") == 0) {
        // Status below is also emitted after every other recognized command.
    } else if (std::strcmp(command, "help") == 0) {
        Serial.println(F("{\"type\":\"help\",\"commands\":[\"start\",\"stop\",\"reset\",\"status\",\"help\"]}"));
    } else {
        Serial.println(F("{\"type\":\"error\",\"message\":\"unknown_command\"}"));
        return;
    }
    applyOutputs();
    emitTelemetry(nowMs);
}

void serviceSerial() {
    // Bound work per loop; a busy or malicious serial sender cannot starve safety checks.
    for (unsigned int read = 0; read < 32 && Serial.available() > 0; ++read) {
        const char ch = static_cast<char>(Serial.read());
        if (ch == '\r') {
            continue;
        }
        if (ch == '\n') {
            if (commandOverflow) {
                Serial.println(F("{\"type\":\"error\",\"message\":\"command_too_long\"}"));
            } else if (commandLength > 0) {
                executeCommand(millis());
            }
            commandLength = 0;
            commandOverflow = false;
        } else if (commandLength + 1 < sizeof(command) && !commandOverflow) {
            // Reject embedded NUL/control bytes instead of executing a truncated command.
            if (ch < 32 || ch > 126) {
                commandOverflow = true;
            } else {
                command[commandLength++] = ch;
            }
        } else {
            commandOverflow = true;
        }
    }
}
} // namespace

void begin() {
    if (config::outputsEnabled) {
        initialiseOutput(config::heaterPin, config::heaterActiveHigh);
        initialiseOutput(config::fanPin, config::fanActiveHigh);
    }
    Serial.begin(115200);
#if !AGRIDRY_SIMULATED_SENSORS
    chamberSensor.begin();
    ambientSensor.begin();
#endif
    lastSampleMs = millis(); // Let physical DHT22s settle before the first acquisition.
    lastTelemetryMs = lastSampleMs;
    Serial.println(F("{\"type\":\"boot\",\"project\":\"AGRI-DRYER\",\"version\":\"0.1.0\"}"));
    emitTelemetry(lastSampleMs);
}

void tick() {
    // Check freshness BEFORE acquiring another sample, so a delayed loop cannot hide stale data.
    std::uint32_t nowMs = millis();
    controller.tick(nowMs);
    applyOutputs();
    if (static_cast<std::uint32_t>(nowMs - lastSampleMs) >= config::sampleIntervalMs) {
        lastSampleMs = nowMs;
        const SensorSample sample = readSensors(nowMs);
        nowMs = millis();
        controller.observe(sample, nowMs);
        applyOutputs();
    }
    serviceSerial();
    nowMs = millis();
    controller.tick(nowMs);
    applyOutputs();
    if (static_cast<std::uint32_t>(nowMs - lastTelemetryMs) >= config::telemetryIntervalMs) {
        lastTelemetryMs = nowMs;
        emitTelemetry(nowMs);
    }
    delay(1); // Yield to the board watchdog/USB stack; no multi-second blocking delays.
}
} // namespace firmware
} // namespace agridry

#endif
