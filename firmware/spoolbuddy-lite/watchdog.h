// Restarts the ESP32 when the program hangs, and remembers across restarts what it was doing.
#pragma once

#include <Arduino.h>
#include <esp_system.h>
#include <esp_task_wdt.h>

namespace watchdog {

enum Step : uint32_t { SETUP, SCALE, WIFI, NFC, BAMBUDDY, STEP_COUNT };

inline const char* stepName(uint32_t step) {
  static const char* const NAMES[STEP_COUNT] = {"starting", "reading the scale", "handling Wi-Fi", "using the NFC reader",
                                                "talking to Bambuddy"};
  return step < STEP_COUNT ? NAMES[step] : "?";
}

// This memory survives every restart except a loss of power.
struct Memory {
  uint32_t step;
  uint32_t restarts;     // since power-on
  uint32_t lastReason;   // esp_reset_reason_t of the last of them
  uint32_t lastStep;
};
inline RTC_NOINIT_ATTR Memory memory;

inline void enter(Step step) { memory.step = step; }

// Call first in setup(). From then on, loop() has to come around within the timeout.
inline void begin(uint32_t timeoutMs) {
  esp_reset_reason_t reason = esp_reset_reason();
  if (reason == ESP_RST_POWERON) {
    memory = Memory();
  } else {
    memory.restarts++;
    memory.lastReason = reason;
    memory.lastStep = memory.step;
  }
  enter(SETUP);

  esp_task_wdt_config_t config = {};
  config.timeout_ms = timeoutMs;
  config.idle_core_mask = 1 << 0;  // as the ESP32 core sets it
  config.trigger_panic = true;
  esp_task_wdt_reconfigure(&config);
  enableLoopWDT();
}

// For the log and Bambuddy's diagnostics, such as "Restarts since power-on: 3, last: hung while using the NFC reader".
inline String report() {
  if (!memory.restarts) return "Restarts since power-on: 0";
  String last;
  switch (memory.lastReason) {
    case ESP_RST_TASK_WDT: last = String("hung while ") + stepName(memory.lastStep); break;
    case ESP_RST_INT_WDT:
    case ESP_RST_WDT:
    case ESP_RST_PANIC: last = String("crashed while ") + stepName(memory.lastStep); break;
    case ESP_RST_BROWNOUT: last = "supply voltage too low"; break;
    case ESP_RST_SW: last = "offline for too long, or asked to"; break;
    default: last = "reset button or upload";
  }
  return String("Restarts since power-on: ") + memory.restarts + ", last: " + last;
}

}  // namespace watchdog
