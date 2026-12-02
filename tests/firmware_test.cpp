#include <Arduino.h>
#include "config.h"
#include "firmware.h"

#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

FakeSerial Serial;
float fakeTemperatures[64];
float fakeHumidities[64];
std::uint32_t fakeNow = 0;
struct GpioEvent { int pin; int value; bool mode; };
std::vector<GpioEvent> events;
int levels[64];

std::uint32_t millis() { return fakeNow; }
void delay(unsigned long durationMs) { fakeNow += static_cast<std::uint32_t>(durationMs); }
void digitalWrite(int pin, int value) {
    if (pin < 0 || pin >= 64) std::abort();
    events.push_back({pin, value, false});
    levels[pin] = value;
}
void pinMode(int pin, int mode) { events.push_back({pin, mode, true}); }

#define CHECK(expression) do { if (!(expression)) { \
    std::fprintf(stderr, "firmware_test:%d: %s\n", __LINE__, #expression); return 1; \
} } while (false)

namespace {
void issue(const std::string& command) {
    for (char ch : command) Serial.incoming.push_back(ch);
    while (Serial.available() > 0) agridry::firmware::tick();
}

std::string status() {
    issue("status\n");
    return Serial.lines.back();
}

bool contains(const std::string& line, const char* text) {
    return line.find(text) != std::string::npos;
}

bool saw(const char* text) {
    for (const std::string& line : Serial.lines) if (contains(line, text)) return true;
    return false;
}
} // namespace

int main() {
    using namespace agridry;
    for (int i = 0; i < 64; ++i) {
        levels[i] = -1;
        fakeTemperatures[i] = 28.0f;
        fakeHumidities[i] = 40.0f;
    }
    if (!config::simulated) {
        fakeTemperatures[config::chamberSensorPin] = 34.0f;
        fakeHumidities[config::chamberSensorPin] = 60.0f;
    }
    firmware::begin();
    CHECK(saw("\"type\":\"boot\""));
    CHECK(contains(status(), "\"state\":\"idle\""));
    if (config::outputsEnabled) {
        CHECK(events.size() >= 4);
        CHECK(!events[0].mode); // Inactive level is written before pinMode(OUTPUT).
        CHECK(events[1].mode);
        CHECK(levels[config::fanPin] == (config::fanActiveHigh ? LOW : HIGH));
        CHECK(levels[config::heaterPin] == (config::heaterActiveHigh ? LOW : HIGH));
    } else {
        CHECK(events.empty());
    }
    issue("start\n");
    CHECK(saw("\"accepted\":false"));
    CHECK(contains(status(), "\"state\":\"idle\""));
    fakeNow = 2500;
    firmware::tick();
    issue("start\r\n");
    CHECK(contains(status(), "\"state\":\"running\""));
    if (config::heaterEnabled) {
        CHECK(contains(status(), "\"heater_requested\":true"));
        CHECK(levels[config::heaterPin] == (config::heaterActiveHigh ? HIGH : LOW));
    }
    issue("stop" + std::string(50, 'x') + "\n");
    CHECK(saw("command_too_long"));
    CHECK(contains(status(), "\"state\":\"running\""));
    std::string withNul("stop");
    withNul.push_back('\0');
    withNul += "\n";
    issue(withNul);
    CHECK(contains(status(), "\"state\":\"running\""));
    issue("stopp\n");
    CHECK(saw("unknown_command"));

    if (config::heaterEnabled) {
        fakeHumidities[config::chamberSensorPin] = 80.0f;
        fakeNow = 5001;
        firmware::tick();
        CHECK(contains(status(), "\"fan_requested\":true"));
        CHECK(contains(status(), "\"heater_requested\":false"));
        fakeHumidities[config::chamberSensorPin] = 60.0f;
        fakeNow = 7502;
        firmware::tick();
        CHECK(contains(status(), "\"fan_requested\":false"));
        CHECK(contains(status(), "\"heater_requested\":true"));
    }

    // The loop must latch stale data BEFORE reading a fresh replacement sample.
    fakeNow = 20001;
    firmware::tick();
    CHECK(contains(status(), "\"fault\":\"stale_sensor\""));
    CHECK(contains(status(), "\"heater_requested\":false"));
    if (config::outputsEnabled) {
        CHECK(levels[config::heaterPin] == (config::heaterActiveHigh ? LOW : HIGH));
        CHECK(levels[config::fanPin] == (config::fanActiveHigh ? HIGH : LOW));
    }
    issue("stop\n");
    CHECK(contains(status(), "\"state\":\"fault\""));
    issue("reset\n");
    CHECK(contains(status(), "\"state\":\"idle\""));
    issue("start\n");
    CHECK(contains(status(), "\"state\":\"running\""));

    // Serial work is bounded: a long unterminated stream cannot starve stale-data checks.
    Serial.lines.clear();
    for (unsigned int i = 0; i < 100000; ++i) Serial.incoming.push_back('x');
    fakeNow = 40002;
    firmware::tick();
    CHECK(Serial.incoming.size() >= 99968);
    CHECK(saw("\"fault\":\"stale_sensor\""));
    if (!config::outputsEnabled) CHECK(events.empty());
    bool fanActive = false;
    bool heaterActive = false;
    for (const GpioEvent& event : events) {
        if (event.mode) continue;
        if (event.pin == config::fanPin) {
            fanActive = event.value == (config::fanActiveHigh ? HIGH : LOW);
        }
        if (event.pin == config::heaterPin) {
            heaterActive = event.value == (config::heaterActiveHigh ? HIGH : LOW);
        }
        CHECK(!(fanActive && heaterActive)); // Including intermediate writes during transitions.
    }
    std::puts("Firmware adapter tests passed.");
    return 0;
}
