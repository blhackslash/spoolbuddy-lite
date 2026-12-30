// SpoolBuddy lite: ESP32 + PN532 (I2C) + HX711 load cell for Bambuddy.
//
// Registers as a SpoolBuddy device, so Bambuddy's own /spoolbuddy page shows
// the spool and its weight. Acts once per placement: identify the spool (add
// it if new), save its weight, optionally assign it to a printer slot.
//
// Settings: config.h and secrets.h. Wiring and calibration: docs/.

#include <ArduinoJson.h>
#include <HTTPClient.h>
#include <HX711.h>
#include <PN532.h>
#include <PN532_I2C.h>
#include <WiFi.h>
#include <Wire.h>

#include "bambu_tag.h"
#include "config.h"
#include "scale.h"
#include "watchdog.h"

#if __has_include("secrets.h")
#include "secrets.h"
#else
#error "Copy secrets.example.h to secrets.h and fill in your Wi-Fi and Bambuddy settings"
#endif

constexpr const char* FIRMWARE_VERSION = "lite-1.0";

PN532_I2C nfcBus(Wire);
PN532 nfc(nfcBus);
bool nfcOk = false;

HX711 hx711;
Scale scale;
uint32_t lastSampleAt = 0;
bool tareRequested = false;
uint32_t tareRequestedAt = 0;
bool tareUnsent = false;  // Bambuddy doesn't have our tare yet

String deviceId;
bool registered = false;
uint32_t offlineUntil = 0;  // pause after Bambuddy didn't answer, so the loop isn't stuck waiting
uint32_t lastAnswerAt = 0;  // when Bambuddy last answered, with whatever status
bool autoCreate = AUTO_CREATE_SPOOLS;

// The spool on the reader, from the moment its tag is seen until it is gone.
struct Placement {
  bool present = false;
  String uid;
  uint8_t uidLength = 0;
  uint8_t misses = 0;

  BambuTag bambu;
  bool bambuRead = false;
  uint8_t readTries = 0;

  bool identified = false;  // Bambuddy has answered the scan
  bool created = false;
  long spoolId = 0;  // 0 = not in the inventory
  bool weightDone = false;
  bool assignDone = false;
  uint32_t samplesBefore = 0;
  uint32_t retryAt = 0;

  // Only a 4-byte UID can be a Bambu tag; give its data a few tries.
  bool readFinished() const { return bambuRead || uidLength != 4 || readTries >= BAMBU_READ_TRIES; }
};
Placement spool;
String removedUid;  // removal Bambuddy hasn't been told about

// True once `at` has been reached, also across the millis() overflow.
bool due(uint32_t at) { return (int32_t)(millis() - at) >= 0; }

// ---------------------------------------------------------------- Wi-Fi

volatile uint8_t wifiFailure = 0;  // why the last attempt ended, 0 = no answer yet

// WiFi.status() stays "connected" when the router ends the connection with the reason AUTH_EXPIRE,
// so ask whether there is an IP address instead.
bool wifiConnected() { return WiFi.STA.hasIP(); }

const char* wifiFailureName() {
  uint8_t reason = wifiFailure;
  return reason ? WiFi.disconnectReasonName((wifi_err_reason_t)reason) : "no answer";
}

void joinWifi() {
  Serial.printf("[>] Joining Wi-Fi \"%s\"\n", WIFI_SSID);
  wifiFailure = 0;
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
}

void startWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  // The core gives up for good after some failures, so retryWifi() does it.
  WiFi.setAutoReconnect(false);
  WiFi.onEvent(
      [](arduino_event_id_t, arduino_event_info_t info) {
        uint8_t reason = info.wifi_sta_disconnected.reason;
        if (reason != WIFI_REASON_ASSOC_LEAVE) wifiFailure = reason;  // that one is our own disconnect
      },
      ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  joinWifi();
}

// Says whether the network is in range, then joins it from scratch.
void rejoinWifi() {
  WiFi.disconnect();
  int found = WiFi.scanNetworks();
  int signal = 0;  // dBm, always negative for a network in range
  for (int i = 0; i < found; i++) {
    if (WiFi.SSID(i) == WIFI_SSID && (!signal || WiFi.RSSI(i) > signal)) signal = WiFi.RSSI(i);
  }
  WiFi.scanDelete();
  if (signal) {
    Serial.printf("    \"%s\" is in range (%d dBm)\n", WIFI_SSID, signal);
  } else {
    Serial.printf("    \"%s\" is not among the %d networks in range (2.4 GHz only)\n", WIFI_SSID, max(found, 0));
  }
  joinWifi();
}

// Keeps the station online without anyone having to restart it. Returns whether Wi-Fi is connected.
bool keepOnline() {
  static bool wasConnected = false;
  static uint32_t retryAt = millis() + WIFI_RETRY_MS;
  static uint32_t lastJoinAt = 0;

  // Nothing else helped.
  if (millis() - lastAnswerAt >= RESTART_AFTER_MS) {
    Serial.println("[-] Offline for too long, restarting");
    ESP.restart();
  }

  bool connected = wifiConnected();
  if (connected != wasConnected) {
    wasConnected = connected;
    if (connected) {
      Serial.println("[+] Wi-Fi connected, IP " + WiFi.localIP().toString());
      lastJoinAt = millis();
    } else {
      Serial.printf("[-] Wi-Fi lost: %s\n", wifiFailureName());
      retryAt = millis() + 1000;
    }
  }

  if (!connected && due(retryAt)) {
    Serial.printf("[-] Wi-Fi not connected: %s\n", wifiFailureName());
    rejoinWifi();
    retryAt = millis() + WIFI_RETRY_MS;
  } else if (connected && millis() - lastAnswerAt >= REJOIN_AFTER_MS && millis() - lastJoinAt >= REJOIN_AFTER_MS) {
    // The router may have dropped us without a word, which looks the same as Bambuddy being off.
    Serial.println("[-] No answer from Bambuddy for a while, joining Wi-Fi again");
    rejoinWifi();
    lastJoinAt = millis();
    retryAt = millis() + WIFI_RETRY_MS;
  }
  return wifiConnected();
}

// ---------------------------------------------------------------- Bambuddy

// POSTs JSON to /api/v1<path>. Returns the HTTP status, or < 0 without an answer.
int post(const String& path, const JsonDocument& body, JsonDocument* reply = nullptr) {
  HTTPClient http;
  http.setConnectTimeout(2000);
  http.setTimeout(5000);
  if (!http.begin(String(BAMBUDDY_URL) + "/api/v1" + path)) {
    Serial.printf("[-] BAMBUDDY_URL is not a valid address: %s\n", BAMBUDDY_URL);
    offlineUntil = millis() + RETRY_MS;
    return -1;
  }
  http.addHeader("Content-Type", "application/json");
  http.addHeader("X-API-Key", BAMBUDDY_API_KEY);

  String payload;
  serializeJson(body, payload);
  int status = http.POST(payload);
  String answer = status > 0 ? http.getString() : String();
  http.end();

  if (status > 0) lastAnswerAt = millis();
  if (status < 0) {
    offlineUntil = millis() + RETRY_MS;
    Serial.printf("[-] No answer from Bambuddy at %s (%s)\n", BAMBUDDY_URL, http.errorToString(status).c_str());
  } else if (status < 200 || status > 299) {
    Serial.printf("[-] POST %s: %d %s\n", path.c_str(), status, answer.c_str());
  } else if (reply && deserializeJson(*reply, answer)) {
    Serial.printf("[-] POST %s: unreadable answer\n", path.c_str());
    return -1;
  }
  return status;
}

bool ok(int status) { return status >= 200 && status <= 299; }

// The request itself was refused, so sending it again changes nothing.
bool refused(int status) { return status >= 400 && status <= 499; }

String devicePath(const char* action) { return "/spoolbuddy/devices/" + deviceId + "/" + action; }

void applyCalibration(const JsonDocument& reply) {
  if (tareUnsent || tareRequested) return;  // this answer predates our tare
  int32_t offset = reply["tare_offset"] | scale.tareOffset();
  float factor = reply["calibration_factor"] | scale.factor();
  if (offset == scale.tareOffset() && factor == scale.factor()) return;
  scale.setCalibration(offset, factor);
  Serial.printf("[+] Calibration: offset %ld, factor %.6f\n", (long)offset, factor);
}

void registerDevice() {
  JsonDocument body, reply;
  body["device_id"] = deviceId;
  body["hostname"] = "spoolbuddy-lite";
  body["ip_address"] = WiFi.localIP().toString();
  body["firmware_version"] = FIRMWARE_VERSION;
  body["has_nfc"] = true;
  body["has_scale"] = true;
  body["tare_offset"] = scale.tareOffset();
  body["calibration_factor"] = scale.factor();
  body["nfc_reader_type"] = "PN532";
  body["nfc_connection"] = "I2C";
  body["backend_url"] = BAMBUDDY_URL;
  if (!ok(post("/spoolbuddy/devices/register", body, &reply))) return;

  registered = true;
  Serial.printf("[+] Registered with Bambuddy as %s\n", deviceId.c_str());
  applyCalibration(reply);
}

void reportDiagnostic(const char* name, bool success, const String& output) {
  JsonDocument body;
  body["diagnostic"] = name;
  body["success"] = success;
  body["output"] = output + "\n" + watchdog::report();
  body["exit_code"] = success ? 0 : 1;
  post("/spoolbuddy/diagnostics/" + deviceId + "/result", body);
}

void requestTare() {
  tareRequested = true;
  tareRequestedAt = millis();
}

void runCommand(const String& command, const JsonDocument& heartbeat) {
  Serial.printf("[>] Command from Bambuddy: %s\n", command.c_str());
  if (command == "tare") {
    requestTare();
  } else if (command == "write_tag") {
    JsonDocument body;
    body["device_id"] = deviceId;
    body["spool_id"] = heartbeat["pending_write_payload"]["spool_id"];
    body["tag_uid"] = "00000000";
    body["success"] = false;
    body["message"] = "SpoolBuddy lite can't write tags";
    post("/spoolbuddy/nfc/write-result", body);
  } else if (command == "run_scale_diag") {
    reportDiagnostic("scale", scaleOk(),
                     String("HX711 ") + (scaleOk() ? "answers" : "does not answer") + ", raw " + scale.averageRaw() +
                         ", " + String(scale.grams(), 1) + " g");
  } else if (command == "run_nfc_diag") {
    reportDiagnostic("nfc", nfcOk, String("PN532 ") + (nfcOk ? "answers" : "does not answer"));
  } else if (command == "run_read_tag_diag") {
    reportDiagnostic("read_tag", spool.present,
                     spool.present ? "Tag " + spool.uid + (spool.bambuRead ? ", Bambu data read" : ", no Bambu data")
                                   : String("No tag on the reader"));
  } else if (command == "apply_system_config") {
    JsonDocument body;
    body["command"] = command;
    body["success"] = false;
    body["message"] = "Set the address and API key in secrets.h";
    post(devicePath("system/command-result"), body);
  } else if (command == "reboot" || command == "restart_daemon") {
    ESP.restart();
  }
}

void sendHeartbeat() {
  JsonDocument body, reply;
  body["nfc_ok"] = nfcOk;
  body["scale_ok"] = scaleOk();
  body["uptime_s"] = millis() / 1000;
  body["ip_address"] = WiFi.localIP().toString();
  body["firmware_version"] = FIRMWARE_VERSION;
  int status = post(devicePath("heartbeat"), body, &reply);
  if (status == 404) registered = false;  // removed in Bambuddy: register again
  if (!ok(status)) return;

  applyCalibration(reply);
  String command = reply["pending_command"] | "";
  if (command.length()) runCommand(command, reply);
}

// ---------------------------------------------------------------- Scale

bool scaleOk() { return scale.hasReading() && millis() - lastSampleAt < 2000; }

void sampleScale() {
  // Boards wired for 80 samples/s are thinned out to the usual 10.
  if (millis() - lastSampleAt < 90 || !hx711.is_ready()) return;
  long raw = hx711.read();
  lastSampleAt = millis();
  if (raw == 0x7FFFFF || raw == -0x800000) return;  // saturated: cell overloaded or not connected
  scale.add(raw);
}

void updateTare() {
  static bool wasPressed = false;
  bool pressed = digitalRead(PIN_TARE_BUTTON) == LOW;
  if (pressed && !wasPressed) requestTare();
  wasPressed = pressed;

  if (!tareRequested || !scaleOk()) return;
  if (!scale.stable() && millis() - tareRequestedAt < 4000) return;
  scale.tare();
  tareRequested = false;
  tareUnsent = true;
  Serial.printf("[+] Tared at %ld\n", (long)scale.tareOffset());
}

void sendTare() {
  JsonDocument body;
  body["tare_offset"] = scale.tareOffset();
  int status = post(devicePath("calibration/set-tare"), body);
  if (ok(status) || refused(status)) tareUnsent = false;
}

void reportWeight() {
  static float lastGrams = NAN;
  static bool lastStable = false;
  if (!scaleOk()) return;
  float grams = scale.grams();
  bool stable = scale.stable();
  if (fabsf(grams - lastGrams) < 2.0f && stable == lastStable) return;

  JsonDocument body;
  body["device_id"] = deviceId;
  body["weight_grams"] = roundf(grams * 10) / 10;
  body["stable"] = stable;
  body["raw_adc"] = scale.averageRaw();
  if (!ok(post("/spoolbuddy/scale/reading", body))) return;
  lastGrams = grams;
  lastStable = stable;
}

// ---------------------------------------------------------------- NFC

void startNfc() {
  nfc.begin();
  nfcOk = nfc.getFirmwareVersion() != 0;
  if (nfcOk) {
    nfc.SAMConfig();
    // Answer "no tag" after a few tries instead of searching forever.
    nfc.setPassiveActivationRetries(3);
  }
  Serial.println(nfcOk ? "[+] PN532 ready" : "[-] PN532 not found, check its wiring and I2C switches");
}

void endPlacement() {
  Serial.printf("[+] Tag removed: %s\n", spool.uid.c_str());
  removedUid = spool.identified ? spool.uid : String();
  spool = Placement();
}

void pollNfc() {
  uint8_t uid[10];
  uint8_t uidLength = 0;
  if (!nfc.readPassiveTargetID(PN532_MIFARE_ISO14443A, uid, &uidLength, 200)) {
    if (spool.present && ++spool.misses >= NFC_MISSES_FOR_REMOVAL) endPlacement();
    return;
  }

  String uidHex = toHex(uid, uidLength);
  if (spool.present && spool.uid != uidHex) endPlacement();
  if (!spool.present) {
    spool.present = true;
    spool.uid = uidHex;
    spool.uidLength = uidLength;
    spool.samplesBefore = scale.samples();
    spool.retryAt = millis();
    Serial.printf("\n[+] Tag detected: %s\n", uidHex.c_str());
  }
  spool.misses = 0;

  if (!spool.readFinished()) {
    spool.readTries++;
    spool.bambuRead = spool.bambu.read(nfc, uid, uidLength);
    if (spool.bambuRead) Serial.printf("[+] Bambu spool %s\n", spool.bambu.trayUuid().c_str());
  }
}

// ---------------------------------------------------------------- Placement

// Tells Bambuddy which tag is on the reader; it looks the spool up by the ID
// both tags share, then by UID. For an unknown
// tag, the reply's tag_data holds the spool it describes.
int scanSpool(JsonDocument& reply) {
  JsonDocument body;
  body["device_id"] = deviceId;
  body["tag_uid"] = spool.uid;
  if (spool.bambuRead) {
    String trayUuid = spool.bambu.trayUuid();
    if (trayUuid.length()) body["tray_uuid"] = trayUuid;
    body["sak"] = 0x08;
    body["tag_type"] = "mifare_classic";
    for (uint8_t i = 0; i < BambuTag::BLOCK_COUNT; i++) {
      body["raw_blocks"][String(BambuTag::BLOCKS[i])] = toHex(spool.bambu.data[i], 16);
    }
  }
  int status = post("/spoolbuddy/nfc/tag-scanned", body, &reply);
  if (ok(status)) spool.spoolId = reply["spool_id"] | 0L;
  return status;
}

// Adds the spool as Bambuddy decoded it from the tag, with both of its IDs.
int createSpool(const JsonDocument& scan) {
  static const char* const FIELDS[] = {
      "material",     "subtype",     "color_name",             "rgba",            "extra_colors",
      "effect_type",  "brand",       "label_weight",           "core_weight",     "core_weight_catalog_id",
      "slicer_filament", "slicer_filament_name", "nozzle_temp_min", "nozzle_temp_max"};
  JsonDocument body;
  for (const char* field : FIELDS) {
    if (!scan["tag_data"][field].isNull()) body[field] = scan["tag_data"][field];
  }
  body["tag_uid"] = spool.uid;
  body["tray_uuid"] = spool.bambu.trayUuid();
  body["tag_type"] = "bambulab";
  body["data_origin"] = "spoolbuddy";
  return post("/inventory/spools", body);
}

void identifySpool() {
  JsonDocument scan;
  int status = scanSpool(scan);
  if (!ok(status)) {
    spool.identified = refused(status);
    return;
  }

  // Without the shared ID a new entry could be a duplicate, so don't add one.
  bool canCreate = autoCreate && spool.bambuRead && spool.bambu.trayUuid().length() && !scan["tag_data"].isNull();
  if (!spool.spoolId && canCreate) {
    if (spool.created) {
      Serial.println("[-] Bambuddy doesn't find the spool just added (Spoolman mode?), no more will be added");
      autoCreate = false;
    } else {
      status = createSpool(scan);
      if (ok(status)) {
        Serial.println("[+] New spool added");
        spool.created = true;
      }
      // Scan again: it finds the new spool, also when only the answer got lost.
      spool.identified = refused(status);
      if (ok(status)) spool.retryAt = millis();
      return;
    }
  }

  spool.identified = true;
  if (spool.spoolId) {
    Serial.printf("[+] Spool %ld\n", spool.spoolId);
  } else {
    Serial.println("[-] Not in the inventory, add or link it on Bambuddy's SpoolBuddy page");
  }
}

void saveWeight() {
  JsonDocument body;
  body["spool_id"] = spool.spoolId;
  body["weight_grams"] = roundf(scale.grams());
  int status = post("/spoolbuddy/scale/update-spool-weight", body);
  spool.weightDone = ok(status) || refused(status);
  if (ok(status)) Serial.printf("[+] Weight saved: %.0f g with spool\n", scale.grams());
}

void assignSpool() {
  JsonDocument body;
  body["spool_id"] = spool.spoolId;
  body["printer_id"] = ASSIGN_PRINTER_ID;
  body["ams_id"] = ASSIGN_AMS_ID;
  body["tray_id"] = ASSIGN_TRAY_ID;
  int status = post("/inventory/assignments", body);
  spool.assignDone = ok(status) || refused(status);
  if (ok(status)) Serial.println("[+] Assigned to the printer");
}

bool weightReady() {
  return scaleOk() && scale.calibrated() && scale.stable() && scale.grams() >= MIN_SPOOL_GRAMS &&
         scale.samples() - spool.samplesBefore >= Scale::SETTLE_SAMPLES;
}

// Does the next open step for the spool on the reader, each once per placement.
void processPlacement() {
  if (removedUid.length()) {
    JsonDocument body;
    body["device_id"] = deviceId;
    body["tag_uid"] = removedUid;
    if (post("/spoolbuddy/nfc/tag-removed", body) > 0) removedUid = "";
    return;
  }
  if (!spool.present || !spool.readFinished() || !due(spool.retryAt)) return;

  spool.retryAt = millis() + RETRY_MS;  // for a step that gets no answer
  if (!spool.identified) {
    identifySpool();
    if (spool.identified) spool.retryAt = millis();
  } else if (spool.spoolId && AUTO_ASSIGN && !spool.assignDone) {
    assignSpool();
    if (spool.assignDone) spool.retryAt = millis();
  } else if (spool.spoolId && AUTO_SAVE_WEIGHT && !spool.weightDone && weightReady()) {
    saveWeight();
  } else {
    spool.retryAt = millis();
  }
}

// ---------------------------------------------------------------- Main

// Blinking: no Bambuddy. On: spool recognised and everything saved. Off: idle.
void updateLed() {
  bool done = spool.spoolId && (spool.weightDone || !AUTO_SAVE_WEIGHT) && (spool.assignDone || !AUTO_ASSIGN);
  bool online = wifiConnected() && registered && due(offlineUntil);
  digitalWrite(PIN_LED, online ? done : (millis() / 250) % 2);
}

void setup() {
  Serial.begin(115200);
  watchdog::begin(WATCHDOG_MS);
  Serial.println("[+] " + watchdog::report());
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_TARE_BUTTON, INPUT_PULLUP);

  startWifi();
  String mac = WiFi.macAddress();
  mac.replace(":", "");
  mac.toLowerCase();
  deviceId = "sb-" + mac;

  hx711.begin(PIN_SCALE_DOUT, PIN_SCALE_SCK);
  // Without a module the pin then reads "not ready" instead of noise.
  pinMode(PIN_SCALE_DOUT, INPUT_PULLUP);

  Wire.begin(PIN_NFC_SDA, PIN_NFC_SCL);
  Wire.setClock(NFC_I2C_HZ);
  startNfc();
}

void loop() {
  static uint32_t nfcPollAt = 0, nfcCheckAt = 0, registerAt = 0, heartbeatAt = 0, weightAt = 0, tareAt = 0;

  watchdog::enter(watchdog::SCALE);
  sampleScale();
  updateTare();
  updateLed();

  watchdog::enter(watchdog::WIFI);
  bool connected = keepOnline();

  watchdog::enter(watchdog::NFC);
  // The reader's field needs a lot of current, so keep it off while Wi-Fi joins.
  if (connected && nfcOk && due(nfcPollAt)) {
    nfcPollAt = millis() + NFC_POLL_MS;
    pollNfc();
  }
  if (!spool.present && due(nfcCheckAt)) {
    nfcCheckAt = millis() + NFC_CHECK_MS;
    if (!nfcOk || !nfc.getFirmwareVersion()) startNfc();
  }

  watchdog::enter(watchdog::BAMBUDDY);
  if (!connected || !due(offlineUntil)) return;

  if (!registered) {
    if (due(registerAt)) {
      registerAt = millis() + RETRY_MS;
      registerDevice();
    }
    return;
  }
  if (due(heartbeatAt)) {
    heartbeatAt = millis() + HEARTBEAT_MS;
    sendHeartbeat();
  }
  if (tareUnsent && due(tareAt)) {
    tareAt = millis() + 1000;
    sendTare();
  }
  if (due(weightAt)) {
    weightAt = millis() + SCALE_REPORT_MS;
    reportWeight();
  }
  processPlacement();
}
