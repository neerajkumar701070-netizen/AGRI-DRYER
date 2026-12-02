#include <Arduino.h> // ESP8266 declares setup()/loop() with C linkage here.

#if defined(AGRIDRY_FULL_FEATURES) && AGRIDRY_FULL_FEATURES
#include "agridry/full/device.h"
void setup() { agridry::full::application.begin(); }
void loop() { agridry::full::application.tick(); }
#else
#include "agridry/firmware.h"
void setup() { agridry::firmware::begin(); }
void loop() { agridry::firmware::tick(); }
#endif
