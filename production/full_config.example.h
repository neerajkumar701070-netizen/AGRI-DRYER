#pragma once
// Copy to src/agridry/full/local_full_config.h. NEVER copy live Wi-Fi secrets into Git.
// REVIEW docs/PIN-MAP.md and the complete commissioning checklist BEFORE wiring.
#define AGRIDRY_FULL_HARDWARE 1
#define AGRIDRY_FULL_OUTPUTS 0 // Fan/heater commands remain OFF. Buzzer/display can operate.
#define AGRIDRY_FULL_HEATER 0  // Separate opt-in, requires external airflow switch on PCF2 P4.
#define AGRIDRY_FULL_NETWORK 1

// NodeMCU uses GPIO0/2/15 boot straps and RX/GPIO3. This is NOT the lightweight pin map.
// REQUIRED: isolate/tri-state the carrier USB-UART TX electrically during DHT use.
// TX-only firmware does not isolate the external bridge; stock carriers may need modification.
// Disconnect the outdoor DHT data line from RX while uploading; verify boot resistor levels.
// Review those risks BEFORE copying this explicit acknowledgement to the live local header.
#define AGRIDRY_ACK_BOOTSTRAP_PINS 1

#define AGRIDRY_PCF_KEYPAD_ADDRESS 0x20
#define AGRIDRY_PCF_IO_ADDRESS 0x21
#define AGRIDRY_EEPROM_ADDRESS 0x57 // Verify the actual AT24C32 module straps.
