#include "../build_profile.h"
#if defined(AGRIDRY_FULL_FEATURES) && AGRIDRY_FULL_FEATURES
#include <Arduino.h>
#include "hardware.h"
#include "config.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <limits>

#if AGRIDRY_FULL_HARDWARE
#include <Wire.h>
#include <EEPROM.h>
#include <Adafruit_SHT31.h>
#include <DHT.h>
#include <HX711.h>
#include <RTClib.h>
#include <Adafruit_ILI9341.h>
#endif

namespace agridry {
namespace full {
namespace {
float appliedHeat = 0;
bool appliedFan = false, primaryOk = false, backupOk = false;
std::uint32_t utc = 0, lastClockMs = 0, lastEnvironmentMs = 0, lastDhtMs = 0, lastIoMs = 0;
std::uint32_t primaryAt = 0, backupAt = 0, outsideAt = 0;
float primaryT = NAN, primaryH = NAN, backupT = NAN, backupH = NAN, outsideT = NAN, outsideH = NAN;
bool ioHealthy = false, closedDoor = false, airflow = false;
std::uint32_t ioAt = 0;
bool temperatureOk(float t) {
    return std::isfinite(t) && t >= -20 && t <= 80;
}
bool humidityOk(float h) {
    return std::isfinite(h) && h >= 0 && h <= 100;
}

#if AGRIDRY_FULL_HARDWARE
Adafruit_SHT31 sht;
DHT insideDht(settings::dhtInside, DHT11), outsideDht(settings::dhtOutside, DHT11);
HX711 hx;
RTC_DS3231 rtc;
// WRITE-ONLY SOFTWARE SPI: D6/GPIO12 is NEVER claimed as TFT MISO on NodeMCU.
Adafruit_ILI9341 tft(settings::tftCs, settings::tftDc, settings::tftMosi, settings::tftClock,
                     settings::tftReset, -1);
bool shtPresent = false, rtcPresent = false, rtcTrusted = false;
std::uint8_t lastIoValue = 0xff;
std::uint32_t lastIoWrite = 0, doorCloseSince = 0;
bool closeTiming = false;

bool writePcf(std::uint8_t address, std::uint8_t value) {
    Wire.beginTransmission(address);
    Wire.write(value);
    return Wire.endTransmission() == 0;
}
bool readPcf(std::uint8_t address, std::uint8_t &value) {
    if (Wire.requestFrom(address, static_cast<std::uint8_t>(1)) != 1)
        return false;
    value = static_cast<std::uint8_t>(Wire.read());
    return true;
}
void pwm(unsigned duty) {
#if defined(ARDUINO_ARCH_ESP8266)
    analogWrite(settings::heaterPwm, duty);
#else
    ledcWrite(0, duty);
#endif
}
bool eeRead(void *, std::uint16_t address, std::uint8_t *out, std::size_t length) {
    if (address > Journal::storageSize || length > Journal::storageSize - address)
        return false;
    while (length) {
        const std::uint8_t n = static_cast<std::uint8_t>(length > 16 ? 16 : length);
        Wire.beginTransmission(settings::eepromAddress);
        Wire.write(static_cast<std::uint8_t>(address >> 8));
        Wire.write(static_cast<std::uint8_t>(address));
        if (Wire.endTransmission() != 0 || Wire.requestFrom(settings::eepromAddress, n) != n)
            return false;
        for (unsigned i = 0; i < n; ++i)
            out[i] = static_cast<std::uint8_t>(Wire.read());
        address += n;
        out += n;
        length -= n;
        yield();
    }
    return true;
}
bool eeWrite(void *, std::uint16_t address, const std::uint8_t *bytes, std::size_t length) {
    if (address > Journal::storageSize || length > Journal::storageSize - address)
        return false;
    while (length) {
        std::size_t n = length > 16 ? 16 : length;
        const std::size_t pageRemaining = 32 - (address % 32);
        if (n > pageRemaining)
            n = pageRemaining;
        Wire.beginTransmission(settings::eepromAddress);
        Wire.write(static_cast<std::uint8_t>(address >> 8));
        Wire.write(static_cast<std::uint8_t>(address));
        Wire.write(bytes, n);
        if (Wire.endTransmission() != 0)
            return false;
        const std::uint32_t started = millis();
        for (;;) {
            Wire.beginTransmission(settings::eepromAddress);
            if (Wire.endTransmission() == 0)
                break;
            if (static_cast<std::uint32_t>(millis() - started) >= 25)
                return false;
            delay(1);
        }
        address += static_cast<std::uint16_t>(n);
        bytes += n;
        length -= n;
    }
    return true;
}
#endif
} // namespace

void hardwareBegin(ScaleFilter &scale, Journal &journal) {
#if AGRIDRY_FULL_HARDWARE
    // Independent physical pull-downs and thermal isolation are required before this executes.
    digitalWrite(settings::heaterPwm, LOW);
    pinMode(settings::heaterPwm, OUTPUT);
#if defined(ARDUINO_ARCH_ESP8266)
    analogWriteRange(settings::pwmMaximum);
    analogWriteFreq(2000);
#endif
#if defined(ARDUINO_ARCH_ESP32)
    ledcSetup(0, 2000, 10);
    ledcAttachPin(settings::heaterPwm, 0);
#endif
    pwm(0);
    Wire.begin(settings::sda, settings::scl);
    Wire.setClock(100000);
#if defined(ARDUINO_ARCH_ESP8266)
    Wire.setClockStretchLimit(1500);
#else
    Wire.setTimeOut(25);
#endif
    ioHealthy = writePcf(settings::ioAddress, 0xfc);
    lastIoValue = 0xfc;
    EEPROM.begin(32);
    std::uint8_t bytes[24];
    for (unsigned i = 0; i < sizeof(bytes); ++i)
        bytes[i] = EEPROM.read(i);
    Calibration c;
    if (decodeCalibration(bytes, sizeof(bytes), c.countsPerGram, c.offset, c.calibrated, c.tared))
        scale.restore(c);
    shtPresent = sht.begin(settings::shtAddress);
    insideDht.begin();
    outsideDht.begin();
    hx.begin(settings::hxData, settings::hxClock);
    rtcPresent = rtc.begin();
    rtcTrusted = rtcPresent && !rtc.lostPower();
    StorageIO storage;
    Wire.beginTransmission(settings::eepromAddress);
    if (Wire.endTransmission() == 0) {
        storage.read = eeRead;
        storage.write = eeWrite;
    }
    journal.begin(storage);
    tft.begin();
    tft.setRotation(1);
    tft.fillScreen(ILI9341_BLACK);
    tft.setTextColor(ILI9341_GREEN);
    tft.setTextSize(2);
    tft.setCursor(8, 8);
    tft.print(F("AgriDry / coffee"));
#else
    Calibration c;
    c.countsPerGram = 100;
    c.calibrated = c.tared = true;
    scale.restore(c);
    journal.begin(StorageIO());
#endif
    lastEnvironmentMs = lastDhtMs = lastIoMs = millis();
}

void hardwarePoll(Reading &r, ScaleFilter &scale, const Session &session, std::uint32_t now) {
#if AGRIDRY_FULL_HARDWARE
    if (hx.is_ready())
        scale.push(static_cast<std::int32_t>(hx.read()), now);
    scale.tick(now);
    if (static_cast<std::uint32_t>(now - lastIoMs) >= 100) {
        lastIoMs = now;
        std::uint8_t value;
        ioHealthy = readPcf(settings::ioAddress, value);
        if (ioHealthy) {
            ioAt = now;
            const bool closed = (value & (1U << settings::doorBit)) == 0;
            airflow = (value & (1U << settings::airflowBit)) == 0;
            if (!closed) {
                closedDoor = false;
                closeTiming = false;
                pwm(0);
                appliedHeat = 0;
            } else if (!closeTiming) {
                doorCloseSince = now;
                closeTiming = true;
            } else if (static_cast<std::uint32_t>(now - doorCloseSince) >= 300)
                closedDoor = true;
        } else {
            closedDoor = false;
            airflow = false;
            pwm(0);
            appliedHeat = 0;
        }
    }
    if (static_cast<std::uint32_t>(now - lastEnvironmentMs) >= settings::environmentIntervalMs) {
        lastEnvironmentMs = now;
        // Retry an absent primary device without promoting old values to fresh samples.
        if (!shtPresent)
            shtPresent = sht.begin(settings::shtAddress);
        float t = NAN, h = NAN;
        const bool ok = shtPresent && sht.readBoth(&t, &h);
        primaryT = t;
        primaryH = h;
        primaryAt = now;
        primaryOk = ok && temperatureOk(t) && humidityOk(h);
    }
    if (static_cast<std::uint32_t>(now - lastDhtMs) >= settings::dhtIntervalMs) {
        lastDhtMs = now;
        backupT = insideDht.readTemperature();
        backupH = insideDht.readHumidity();
        backupAt = now;
        backupOk = temperatureOk(backupT) && humidityOk(backupH);
        outsideT = outsideDht.readTemperature();
        outsideH = outsideDht.readHumidity();
        outsideAt = now;
    }
    (void)session;
#else
    static std::uint32_t lastWeightMs = 0, lastMassMs = 0;
    static float mass = 1000;
    const auto delta = static_cast<std::uint32_t>(now - lastMassMs);
    lastMassMs = now;
    if (session.phase() == Phase::Setup && !session.hasBatch())
        mass = 1000;
    if (session.phase() == Phase::Drying && delta < 5000)
        mass = std::fmax(session.targetWeightG() - 2, mass - static_cast<float>(delta) * 0.002f);
    if (static_cast<std::uint32_t>(now - lastWeightMs) >= 100) {
        lastWeightMs = now;
        scale.push(static_cast<std::int32_t>(mass * 100), now);
    }
    scale.tick(now);
    ioHealthy = closedDoor = airflow = true;
    ioAt = now;
    if (static_cast<std::uint32_t>(now - lastEnvironmentMs) >= settings::environmentIntervalMs) {
        lastEnvironmentMs = now;
        primaryT = session.phase() == Phase::Drying ? session.recipe().setpointC - 0.5f : 30;
        primaryH = 70;
        outsideT = 28;
        outsideH = 50;
        backupT = primaryT;
        backupH = primaryH;
        primaryAt = backupAt = outsideAt = now;
        primaryOk = backupOk = true;
    }
#endif
    const bool primaryFresh = primaryOk && static_cast<std::uint32_t>(now - primaryAt) <= 10000;
    const bool backupFresh = backupOk && static_cast<std::uint32_t>(now - backupAt) <= 10000;
    const bool outsideFresh = temperatureOk(outsideT) && humidityOk(outsideH) &&
                              static_cast<std::uint32_t>(now - outsideAt) <= 10000;
    r.insideC = primaryFresh ? primaryT : backupT;
    r.insideRh = primaryFresh ? primaryH : backupH;
    r.outsideC = outsideT;
    r.outsideRh = outsideH;
    r.environmentValid = (primaryFresh || backupFresh) && outsideFresh;
    const std::uint32_t insideAge = now - (primaryFresh ? primaryAt : backupAt),
                        outsideAge = now - outsideAt;
    r.environmentAtMs = now - (insideAge > outsideAge ? insideAge : outsideAge);
    r.maximumObservedC = NAN;
    if (std::isfinite(primaryT) && static_cast<std::uint32_t>(now - primaryAt) <= 10000)
        r.maximumObservedC = primaryT;
    if (std::isfinite(backupT) && static_cast<std::uint32_t>(now - backupAt) <= 10000 &&
        (!std::isfinite(r.maximumObservedC) || backupT > r.maximumObservedC))
        r.maximumObservedC = backupT;
    r.scaleConnected = scale.connected(now);
    r.calibrated = scale.calibration().calibrated;
    r.weightG = scale.grams();
    r.weightAtMs = scale.sampledAtMs();
    r.stable = scale.stable(now);
    r.overload = scale.overload();
    r.ioHealthy = ioHealthy;
    r.ioAtMs = ioAt;
    r.doorClosed = closedDoor;
    r.airflowProven = airflow;
}

void hardwareApply(const Demand &d, bool alarm, std::uint32_t now) {
    appliedHeat = 0;
    appliedFan = false;
#if AGRIDRY_FULL_HARDWARE
    const bool busFresh = ioHealthy && static_cast<std::uint32_t>(now - ioAt) <= 500;
    const bool permitted = settings::outputs && busFresh && closedDoor;
    const bool heat =
        permitted && settings::heater && airflow && std::isfinite(d.heaterPct) && d.heaterPct > 0;
    // Direct PWM OFF first, before any potentially failing I2C operation.
    if (!heat)
        pwm(0);
    std::uint8_t value = 0xfc;
    if (permitted && d.fan)
        value |= 1U << settings::fanBit;
    if (heat)
        value |= 1U << settings::heaterEnableBit;
    if (alarm && (now % 3500) < 1800 && (now % 600) < 300)
        value &= ~(1U << settings::buzzerBit);
    if (value != lastIoValue || static_cast<std::uint32_t>(now - lastIoWrite) >= 1000) {
        lastIoWrite = now;
        if (!writePcf(settings::ioAddress, value)) {
            pwm(0);
            ioHealthy = false;
            return;
        }
        lastIoValue = value;
    }
    if (heat) {
        const float pct = std::fmin(d.heaterPct, 100);
        const auto duty = static_cast<unsigned>(pct * settings::pwmMaximum / 100);
        pwm(duty);
        appliedHeat = static_cast<float>(duty) * 100 / settings::pwmMaximum;
    }
    appliedFan = permitted && d.fan;
#else
    (void)d;
    (void)alarm;
    (void)now;
#endif
}

void hardwareContext(StatusContext &c) {
    c.profile =
        settings::hardware ? StatusContext::Profile::Hardware : StatusContext::Profile::Simulated;
    c.outputsEnabled = settings::outputs;
    c.heaterPermitted = settings::heater && settings::outputs && settings::hardware;
    c.primarySensorOk = primaryOk && static_cast<std::uint32_t>(c.uptimeMs - primaryAt) <= 10000;
    c.backupSensorOk = backupOk && static_cast<std::uint32_t>(c.uptimeMs - backupAt) <= 10000;
    c.heaterAppliedPct = appliedHeat;
    c.fanApplied = appliedFan;
}
bool saveCalibration(const ScaleFilter &scale) {
#if AGRIDRY_FULL_HARDWARE
    std::uint8_t bytes[24];
    const Calibration &c = scale.calibration();
    encodeCalibration(bytes, sizeof(bytes), c.countsPerGram, c.offset, c.calibrated, c.tared);
    for (unsigned i = 0; i < sizeof(bytes); ++i)
        EEPROM.write(i, bytes[i]);
    return EEPROM.commit();
#else
    (void)scale;
    return true;
#endif
}

std::uint32_t clockUtc() {
    return utc;
}
bool setClockUtc(std::uint32_t value) {
    if (value < 1704067200UL || value > 4102444799UL)
        return false;
    utc = value;
    lastClockMs = millis();
#if AGRIDRY_FULL_HARDWARE
    if (rtcPresent) {
        rtc.adjust(DateTime(value));
        rtcTrusted = true;
    }
#endif
    return true;
}
void clockPoll(std::uint32_t now, bool connected) {
    if (static_cast<std::uint32_t>(now - lastClockMs) < 1000)
        return;
    const auto seconds = static_cast<std::uint32_t>(now - lastClockMs) / 1000;
    lastClockMs += seconds * 1000;
    if (utc)
        utc += seconds;
    const std::time_t ntp = std::time(nullptr);
    const bool trustedNtp =
        connected && ntp >= 1704067200 && static_cast<std::uint64_t>(ntp) <= 4102444799ULL;
    if (trustedNtp)
        utc = static_cast<std::uint32_t>(ntp);
#if AGRIDRY_FULL_HARDWARE
    static std::uint32_t lastSync = 0;
    if (rtcPresent) {
        const auto clock = rtc.now().unixtime();
        if (trustedNtp &&
            (lastSync == 0 || static_cast<std::uint32_t>(now - lastSync) >= 3600000)) {
            if (!rtcTrusted || std::fabs(static_cast<double>(clock) - utc) > 2)
                rtc.adjust(DateTime(utc));
            rtcTrusted = true;
            lastSync = now;
        } else if (rtcTrusted && clock >= 1704067200UL && clock <= 4102444799UL)
            utc = clock;
    }
#endif
}

char keypadPoll(std::uint32_t now) {
#if AGRIDRY_FULL_HARDWARE
    static std::uint32_t lastScan = 0, candidateSince = 0;
    static char candidate = 0, reported = 0;
    if (static_cast<std::uint32_t>(now - lastScan) < 40)
        return 0;
    lastScan = now;
    const char keys[4][4] = {
        {'1', '2', '3', 'A'}, {'4', '5', '6', 'B'}, {'7', '8', '9', 'C'}, {'*', '0', '#', 'D'}};
    char found = 0;
    unsigned count = 0;
    for (unsigned row = 0; row < 4; ++row) {
        std::uint8_t value;
        if (!writePcf(settings::keypadAddress, static_cast<std::uint8_t>(0xff & ~(1U << row))) ||
            !readPcf(settings::keypadAddress, value)) {
            writePcf(settings::keypadAddress, 0xff);
            return 0;
        }
        for (unsigned column = 0; column < 4; ++column)
            if (!(value & (1U << (column + 4)))) {
                found = keys[row][column];
                ++count;
            }
    }
    writePcf(settings::keypadAddress, 0xff);
    if (count != 1)
        found = 0;
    if (found != candidate) {
        candidate = found;
        candidateSince = now;
    }
    if (!found) {
        reported = 0;
        return 0;
    }
    if (static_cast<std::uint32_t>(now - candidateSince) >= 40 && found != reported) {
        reported = found;
        return found;
    }
#else
    (void)now;
#endif
    return 0;
}

void displayUpdate(const Session &s, const StatusContext &c, const char *prompt,
                   std::uint32_t now) {
#if AGRIDRY_FULL_HARDWARE
    static std::uint32_t last = 0;
    static unsigned row = 0;
    static char cached[10][45] = {};
    if (static_cast<std::uint32_t>(now - last) < 75)
        return;
    last = now;
    row = (row + 1) % 10;
    char text[45] = {};
    const Reading &r = s.reading();
    switch (row) {
    case 0:
        std::snprintf(text, sizeof(text), "%s / %s", phaseName(s.phase()), s.pauseReason());
        break;
    case 1:
        std::snprintf(text, sizeof(text), "Inside %.1fC  RH %.0f%%", static_cast<double>(r.insideC),
                      static_cast<double>(r.insideRh));
        break;
    case 2:
        std::snprintf(text, sizeof(text), "Outside %.1fC  RH %.0f%%",
                      static_cast<double>(r.outsideC), static_cast<double>(r.outsideRh));
        break;
    case 3:
        std::snprintf(text, sizeof(text), "Weight %.1fg %s", static_cast<double>(r.weightG),
                      r.stable ? "STABLE" : "wait");
        break;
    case 4:
        std::snprintf(text, sizeof(text), "Target %.1fg SP %.1fC",
                      static_cast<double>(s.targetWeightG()),
                      static_cast<double>(s.recipe().setpointC));
        break;
    case 5:
        std::snprintf(text, sizeof(text), "Est.WB %.1f%% (ASSUMED IM)",
                      static_cast<double>(s.estimatedMoisturePct()));
        break;
    case 6:
        std::snprintf(text, sizeof(text), "Heat %.0f%% %s / Door %s",
                      static_cast<double>(c.heaterAppliedPct), c.outputsEnabled ? "ARMED" : "OFF",
                      r.doorClosed ? "closed" : "OPEN");
        break;
    case 7:
        std::snprintf(text, sizeof(text), "Fault: %s", problemName(s.problem()));
        break;
    case 8:
        std::snprintf(text, sizeof(text), "%s",
                      prompt && *prompt ? prompt : "A/B/C=edit D=start *=tare");
        break;
    case 9: {
        char ip[24];
        networkAddress(ip, sizeof(ip));
        std::snprintf(text, sizeof(text), "%s log:%u %s", ip, c.records,
                      c.storagePersistent ? "EE" : "RAM");
        break;
    }
    }
    if (std::strcmp(cached[row], text) == 0)
        return;
    std::snprintf(cached[row], sizeof(cached[row]), "%s", text);
    // At most ONE small row per call: never repaint the whole TFT while controlling heat.
    tft.fillRect(0, 35 + row * 20, 320, 18, ILI9341_BLACK);
    tft.setTextSize(1);
    tft.setTextColor(s.phase() == Phase::Fault ? ILI9341_RED : ILI9341_WHITE);
    tft.setCursor(5, 40 + row * 20);
    tft.print(text);
#else
    (void)s;
    (void)c;
    (void)prompt;
    (void)now;
#endif
}
} // namespace full
} // namespace agridry
#endif
