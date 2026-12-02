#include "controller.h"
#include "telemetry.h"

#include <cstdio>
#include <cstdlib>

namespace {
agridry::SensorSample sample(std::uint32_t now, float temperature, float humidity) {
    agridry::SensorSample s;
    s.sampledAtMs = now;
    s.chamberC = temperature;
    s.chamberRhPct = humidity;
    s.ambientC = 29.0f;
    s.ambientRhPct = 55.0f;
    s.valid = true;
    return s;
}

void emit(const agridry::Controller& c, std::uint32_t now) {
    char line[640];
    if (!agridry::formatTelemetry(line, sizeof(line), c, now, true, false)) {
        std::fputs("Telemetry serialization failed\n", stderr);
        std::exit(1);
    }
    std::puts(line);
}
} // namespace

int main() {
    agridry::Controller c;
    emit(c, 0);
    c.observe(sample(2500, 34.0f, 75.0f), 2500);
    if (!c.start(2500)) {
        return 1;
    }
    emit(c, 2500);
    c.observe(sample(5000, 38.0f, 64.0f), 5000);
    emit(c, 5000);
    c.observe(sample(7500, 43.0f, 60.0f), 7500);
    emit(c, 7500);
    c.observe(sample(10000, 40.0f, 60.0f), 10000);
    emit(c, 10000);
    c.observe(sample(12500, 37.0f, 60.0f), 12500);
    emit(c, 12500);
    c.observe(sample(15000, 55.0f, 55.0f), 15000);
    emit(c, 15000);
    c.observe(sample(17500, 40.0f, 55.0f), 17500);
    emit(c, 17500); // A good sample alone does not clear a latched fault.
    if (!c.reset(17500)) {
        return 1;
    }
    emit(c, 17500);
    if (!c.start(17500)) {
        return 1;
    }
    emit(c, 17500);
    c.tick(30001);
    emit(c, 30001);
    return 0;
}
