// Wiring and behaviour. Wi-Fi and Bambuddy credentials live in secrets.h.
#pragma once

#include <stdint.h>

// ---------------------------------------------------------------- Wiring
constexpr uint8_t PIN_NFC_SDA = 18;
constexpr uint8_t PIN_NFC_SCL = 19;
constexpr uint32_t NFC_I2C_HZ = 50000;

constexpr uint8_t PIN_SCALE_DOUT = 16;  // "RX2" on most 30-pin boards
constexpr uint8_t PIN_SCALE_SCK = 17;   // "TX2"

constexpr uint8_t PIN_TARE_BUTTON = 0;  // the board's BOOT button
constexpr uint8_t PIN_LED = 2;          // the board's blue LED

// ---------------------------------------------------------------- Behaviour
// Add an unknown Bambu spool to the inventory, with the details from its tag.
// Set to false if Bambuddy uses Spoolman: spools are only added to Bambuddy's
// own inventory.
constexpr bool AUTO_CREATE_SPOOLS = true;

// Save the weight once per placement, as soon as it has settled. Bambuddy then
// treats it as measured, and the AMS estimate no longer overwrites it.
constexpr bool AUTO_SAVE_WEIGHT = true;
// Lighter readings are never saved: no spool, or one not resting on the scale.
constexpr float MIN_SPOOL_GRAMS = 150.0f;

// Assign the spool to one fixed printer slot, once per placement.
constexpr bool AUTO_ASSIGN = false;
constexpr int ASSIGN_PRINTER_ID = 1;
constexpr int ASSIGN_AMS_ID = 255;  // 255 = external spool
constexpr int ASSIGN_TRAY_ID = 0;

// ---------------------------------------------------------------- Timing
constexpr uint32_t WIFI_RETRY_MS = 15000;
constexpr uint32_t REJOIN_AFTER_MS = 60000;    // no answer from Bambuddy: join Wi-Fi again
constexpr uint32_t RESTART_AFTER_MS = 600000;  // still no answer: restart the ESP32
constexpr uint32_t WATCHDOG_MS = 120000;       // the program hangs: restart the ESP32
constexpr uint32_t NFC_POLL_MS = 300;
constexpr uint32_t NFC_CHECK_MS = 15000;  // is the reader still answering?
constexpr uint8_t NFC_MISSES_FOR_REMOVAL = 3;
constexpr uint8_t BAMBU_READ_TRIES = 6;
constexpr uint32_t SCALE_REPORT_MS = 1000;
constexpr uint32_t HEARTBEAT_MS = 5000;  // Bambuddy shows "offline" after 30 s
constexpr uint32_t RETRY_MS = 5000;
