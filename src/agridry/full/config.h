#pragma once
#include "session.h"

#if !defined(AGRIDRY_IGNORE_LOCAL_CONFIG) && defined(__has_include)
#if __has_include("local_full_config.h")
#include "local_full_config.h"
#endif
#if __has_include("network_secrets.h")
#include "network_secrets.h"
#endif
#endif
#ifndef AGRIDRY_FULL_HARDWARE
#define AGRIDRY_FULL_HARDWARE 0
#endif
#ifndef AGRIDRY_FULL_OUTPUTS
#define AGRIDRY_FULL_OUTPUTS 0
#endif
#ifndef AGRIDRY_FULL_HEATER
#define AGRIDRY_FULL_HEATER 0
#endif
#ifndef AGRIDRY_FULL_NETWORK
#define AGRIDRY_FULL_NETWORK 1
#endif
#ifndef AGRIDRY_ACK_BOOTSTRAP_PINS
#define AGRIDRY_ACK_BOOTSTRAP_PINS 0
#endif
#ifndef AGRIDRY_WIFI_SSID
#define AGRIDRY_WIFI_SSID ""
#endif
#ifndef AGRIDRY_WIFI_PASSWORD
#define AGRIDRY_WIFI_PASSWORD ""
#endif
#ifndef AGRIDRY_PCF_KEYPAD_ADDRESS
#define AGRIDRY_PCF_KEYPAD_ADDRESS 0x20
#endif
#ifndef AGRIDRY_PCF_IO_ADDRESS
#define AGRIDRY_PCF_IO_ADDRESS 0x21
#endif
#ifndef AGRIDRY_EEPROM_ADDRESS
#define AGRIDRY_EEPROM_ADDRESS 0x57
#endif

#if (AGRIDRY_FULL_HARDWARE != 0 && AGRIDRY_FULL_HARDWARE != 1) ||                                  \
    (AGRIDRY_FULL_OUTPUTS != 0 && AGRIDRY_FULL_OUTPUTS != 1) ||                                    \
    (AGRIDRY_FULL_HEATER != 0 && AGRIDRY_FULL_HEATER != 1) ||                                      \
    (AGRIDRY_FULL_NETWORK != 0 && AGRIDRY_FULL_NETWORK != 1) ||                                    \
    (AGRIDRY_ACK_BOOTSTRAP_PINS != 0 && AGRIDRY_ACK_BOOTSTRAP_PINS != 1)
#error "Full-profile switches must be 0 or 1."
#endif
#if AGRIDRY_FULL_OUTPUTS && !AGRIDRY_FULL_HARDWARE
#error "Simulated sensors must never enable physical outputs."
#endif
#if AGRIDRY_FULL_HEATER && !AGRIDRY_FULL_OUTPUTS
#error "Auxiliary heating requires separate physical-output permission."
#endif
#if AGRIDRY_FULL_HARDWARE && defined(ARDUINO_ARCH_ESP8266) && !AGRIDRY_ACK_BOOTSTRAP_PINS
#error                                                                                             \
    "Review GPIO0/2/15 boot straps and RX wiring, then explicitly acknowledge the NodeMCU full pin map."
#endif

namespace agridry {
namespace full {
namespace settings {
constexpr bool hardware = AGRIDRY_FULL_HARDWARE != 0;
constexpr bool outputs = AGRIDRY_FULL_OUTPUTS != 0;
constexpr bool heater = AGRIDRY_FULL_HEATER != 0;
constexpr std::uint8_t keypadAddress = AGRIDRY_PCF_KEYPAD_ADDRESS;
constexpr std::uint8_t ioAddress = AGRIDRY_PCF_IO_ADDRESS;
constexpr std::uint8_t eepromAddress = AGRIDRY_EEPROM_ADDRESS;
constexpr std::uint8_t shtAddress = 0x44, rtcAddress = 0x68;
constexpr unsigned heaterEnableBit = 0, fanBit = 1, buzzerBit = 2, doorBit = 3, airflowBit = 4;
constexpr std::uint32_t environmentIntervalMs = 2500, dhtIntervalMs = 5000;
constexpr unsigned pwmMaximum = 1023;
#if defined(ARDUINO_ARCH_ESP8266)
constexpr int sda = 4, scl = 5, heaterPwm = 12, hxData = 16, hxClock = 15;
constexpr int dhtInside = 0, dhtOutside = 3;
constexpr int tftClock = 14, tftMosi = 13, tftDc = 2, tftCs = -1, tftReset = -1;
#elif defined(ARDUINO_ARCH_ESP32) && defined(CONFIG_IDF_TARGET_ESP32S3)
constexpr int sda = 8, scl = 9, heaterPwm = 5, hxData = 16, hxClock = 15;
constexpr int dhtInside = 4, dhtOutside = 6;
constexpr int tftClock = 12, tftMosi = 11, tftDc = 10, tftCs = 13, tftReset = 14;
#else
#error "The full profile supports ESP8266 NodeMCU and ESP32-S3."
#endif
static_assert(keypadAddress >= 0x20 && keypadAddress <= 0x3f,
              "Configure a valid PCF8574/8574A address.");
static_assert(ioAddress >= 0x20 && ioAddress <= 0x3f && ioAddress != keypadAddress,
              "PCF addresses must be distinct.");
static_assert(eepromAddress >= 0x50 && eepromAddress <= 0x57,
              "AT24C32 address must be 0x50..0x57.");
inline Limits limits() {
    Limits l;
    l.monitorPhysicalHeating = hardware && outputs && heater;
    return l;
}
} // namespace settings
} // namespace full
} // namespace agridry
