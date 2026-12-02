#pragma once

#define DHT22 22
extern float fakeTemperatures[64];
extern float fakeHumidities[64];

class DHT {
public:
    DHT(int pin, int) : pin_(pin) {}
    void begin() {}
    float readTemperature() { return fakeTemperatures[pin_]; }
    float readHumidity() { return fakeHumidities[pin_]; }
private:
    int pin_;
};
