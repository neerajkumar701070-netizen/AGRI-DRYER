#pragma once

// Host-only doubles. These do not replace an actual ESP toolchain or bench test.
#include <cstdint>
#include <deque>
#include <string>
#include <vector>

#define HIGH 1
#define LOW 0
#define OUTPUT 1
#define F(text) text

struct FakeSerial {
    std::deque<char> incoming;
    std::vector<std::string> lines;
    void begin(unsigned long) {}
    int available() const { return static_cast<int>(incoming.size()); }
    int read() { const char ch = incoming.front(); incoming.pop_front(); return ch; }
    void println(const char* line) { lines.push_back(line); }
};

extern FakeSerial Serial;
std::uint32_t millis();
void delay(unsigned long durationMs);
void digitalWrite(int pin, int value);
void pinMode(int pin, int mode);

// Match the real cores' entry-point linkage; omitting Arduino.h in main.cpp must fail on ESP8266.
#if defined(ARDUINO_ARCH_ESP8266)
extern "C" {
#endif
void setup();
void loop();
#if defined(ARDUINO_ARCH_ESP8266)
}
#endif
