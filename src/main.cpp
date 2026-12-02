#include <Arduino.h> // ESP8266 declares setup()/loop() with C linkage here.
#include "agridry/firmware.h"

void setup() { agridry::firmware::begin(); }
void loop() { agridry::firmware::tick(); }
