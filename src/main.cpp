#include "agridry/firmware.h"

void setup() { agridry::firmware::begin(); }
void loop() { agridry::firmware::tick(); }
