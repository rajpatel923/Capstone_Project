/*
  FRZR BURN — Wokwi hardware simulation
  4x4 keypad entry → validates 10-digit code against backend → servo lock/unlock.
  Code format: 4-digit member ID + 6-digit TOTP (e.g. "12346789012").
  CODE :- 1234113281
  '#' submits code, '*' clears entry.
  Lock auto-relocks after UNLOCK_DURATION ms.
*/

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <I2CKeyPad.h>

// ============================================================
// DEPLOYMENT CONFIG — update these before flashing
// ============================================================
#define WIFI_SSID       "abcdefg"   // For Wokwi sim; replace for real hardware
#define WIFI_PASSWORD   "Atul2933"               // Wokwi-GUEST needs no password
#define BACKEND_HOST    "https://old-ways-fix.loca.lt"  // Replace with your prod URL (no trailing slash)
#define DEVICE_ID       1
#define DEVICE_API_KEY  "ce1a968467d7eca23afa6c36bc44052a87242805b582f3f2b3ba969a1ecae113"
// ============================================================

// ---- OLED ----
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// ---- Individual LEDs ----
#define GREEN_LED   5
#define BLUE_LED    4
#define YELLOW_LED  18
#define RED_LED     23

// ---- 4x4 Keypad via PCF8574 I2C adapter (0x20) ----
I2CKeyPad keyPad(0x20);
// Row-major order: 1 2 3 A / 4 5 6 B / 7 8 9 C / * 0 # D
// 'N' = no key pressed, 'F' = I2C fault
char keymap[19] = "D#0*C987B654A321NF";  // reversed: header plugged in backwards

// Returns one character per physical press; 0 while held or idle.
char readKey() {
  static char last = 0;
  char c = keyPad.getChar();
  if (c == 'N' || c == 'F') { last = 0; return 0; }
  if (c == last) return 0;
  last = c;
  delay(20);   // debounce
  return c;
}

// ---- Pins ----
#define BUZZER_PIN  19

// ---- Config ----
const unsigned long UNLOCK_DURATION = 3000;  // ms before auto-relock

String enteredCode  = "";
bool   isUnlocked   = false;
unsigned long unlockTime = 0;
unsigned long lastHeartbeat = 0;
const unsigned long HEARTBEAT_INTERVAL = 300000;  // 5 minutes in ms

// Forward declaration
void sendDeviceEvent(const char* eventType);

// -------------------------------------------------------

// All existing setStrip(r,g,b) call sites are kept unchanged.
// Pure red → RED, pure green → GREEN, pure blue → BLUE, r+g mix → YELLOW.
void setStrip(uint8_t r, uint8_t g, uint8_t b) {
  digitalWrite(RED_LED,    LOW);
  digitalWrite(GREEN_LED,  LOW);
  digitalWrite(BLUE_LED,   LOW);
  digitalWrite(YELLOW_LED, LOW);
  if      (r > 0 && g == 0 && b == 0) digitalWrite(RED_LED,    HIGH);
  else if (g > 0 && r == 0 && b == 0) digitalWrite(GREEN_LED,  HIGH);
  else if (b > 0 && r == 0 && g == 0) digitalWrite(BLUE_LED,   HIGH);
  else if (r > 0 && g > 0)            digitalWrite(YELLOW_LED, HIGH);
}

void showOLED(const char* line1, const char* line2 = "") {
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println(line1);
  display.println(line2);
  display.display();
}

void doLock() {
  isUnlocked  = false;
  enteredCode = "";
  setStrip(0, 0, 255);          // blue = armed
  showOLED("** FRZR BURN **", "Enter code + #");
  Serial.println("[LOCK] Status: LOCKED");
}

void doUnlock() {
  isUnlocked = true;
  unlockTime = millis();
  setStrip(0, 255, 0);          // green = unlocked
  showOLED("ACCESS GRANTED", "Door unlocked");
  tone(BUZZER_PIN, 1000, 150);
  Serial.println("[LOCK] Status: UNLOCKED — auto-relocks in 3s");
}

void denyAccess(const char* reason = "Wrong code!") {
  setStrip(255, 0, 0);          // red flash
  showOLED("ACCESS DENIED", reason);
  tone(BUZZER_PIN, 300, 500);
  Serial.printf("[LOCK] Access DENIED — reason: %s\n", reason);
  delay(1000);
  setStrip(0, 0, 255);
  showOLED("** FRZR BURN **", "Enter code + #");
}

void triggerAlarm() {
  setStrip(255, 0, 0);
  showOLED("!! ALARM !!", "Forced open!");
  tone(BUZZER_PIN, 2000, 500);
  Serial.println("[LOCK] !! ALARM !! Door forced open while locked");
  sendDeviceEvent("forced_open");
}

// -------------------------------------------------------

void connectWiFi() {
  showOLED("Connecting...", WIFI_SSID);
  setStrip(255, 165, 0);        // orange = connecting

  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    attempts++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("WiFi connected: ");
    Serial.println(WiFi.localIP());
    showOLED("WiFi connected", WiFi.localIP().toString().c_str());
    setStrip(0, 0, 255);
    delay(1000);
    lastHeartbeat = millis();
    sendDeviceEvent("heartbeat");
  } else {
    Serial.println("WiFi failed — check WIFI_SSID/WIFI_PASSWORD");
    showOLED("WiFi FAILED", "Check config");
    setStrip(255, 0, 0);
    delay(2000);
  }
}

// Posts the 10-digit code to POST /devices/{id}/validate-code.
// Returns true if backend says valid=true, false otherwise.
// `reason` is populated with the backend's reason string on both outcomes.
bool validateCodeWithBackend(const String& code, String& reason) {
  if (WiFi.status() != WL_CONNECTED) {
    reason = "No WiFi";
    return false;
  }

  showOLED("Checking...", "Please wait");
  setStrip(255, 165, 0);

  WiFiClientSecure client;
  client.setInsecure();  // skip cert verification for ngrok HTTPS

  HTTPClient http;
  String url = String(BACKEND_HOST) + "/devices/" + String(DEVICE_ID) + "/validate-code";
  http.begin(client, url);
  http.addHeader("Content-Type", "application/json");
  http.addHeader("x-device-key", DEVICE_API_KEY);
  http.addHeader("ngrok-skip-browser-warning", "true");  // skip ngrok interstitial page
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setTimeout(8000);

  String payload = "{\"code\":\"" + code + "\"}";
  int httpCode = http.POST(payload);
  Serial.printf("POST %s → HTTP %d\n", url.c_str(), httpCode);

  bool granted = false;
  if (httpCode == 200) {
    StaticJsonDocument<128> doc;
    DeserializationError err = deserializeJson(doc, http.getString());
    if (!err) {
      granted = doc["valid"].as<bool>();
      reason  = doc["reason"].as<const char*>();
    } else {
      reason = "Parse error";
    }
  } else {
    reason = "HTTP " + String(httpCode);
  }

  http.end();
  setStrip(0, 0, 255);
  return granted;
}

// Posts a device event (heartbeat, forced_open, armed) to the backend.
void sendDeviceEvent(const char* eventType) {
  if (WiFi.status() != WL_CONNECTED) return;

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;
  String url = String(BACKEND_HOST) + "/devices/" + String(DEVICE_ID) + "/events";
  http.begin(client, url);
  http.addHeader("Content-Type", "application/json");
  http.addHeader("x-device-key", DEVICE_API_KEY);
  http.addHeader("ngrok-skip-browser-warning", "true");
  http.setTimeout(5000);

  String payload = String("{\"event_type\":\"") + eventType + "\"}";
  int httpCode = http.POST(payload);
  Serial.printf("[EVENT] %s -> HTTP %d\n", eventType, httpCode);
  http.end();
}

// -------------------------------------------------------

void setup() {
  Serial.begin(115200);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(RED_LED,    OUTPUT);
  pinMode(GREEN_LED,  OUTPUT);
  pinMode(BLUE_LED,   OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);

  Wire.begin(21, 22);
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  if (!keyPad.begin()) Serial.println("[KEYPAD] Adapter not found at 0x20");
  keyPad.loadKeyMap(keymap);

  connectWiFi();
  doLock();
  Serial.println("System ready");
}

void loop() {
  // ---- Auto-relock ----
  if (isUnlocked && millis() - unlockTime >= UNLOCK_DURATION) {
    Serial.println("[LOCK] Auto-relock triggered after 3s");
    doLock();
  }

  // Reconnect WiFi if dropped
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[WIFI] Connection lost -- reconnecting...");
    showOLED("WiFi lost", "Reconnecting...");
    connectWiFi();
  }

  // Periodic heartbeat
  if (millis() - lastHeartbeat >= HEARTBEAT_INTERVAL) {
    lastHeartbeat = millis();
    sendDeviceEvent("heartbeat");
  }

  // ---- Keypad ----
  char key = readKey();
  if (!key) return;

  Serial.print("Key: "); Serial.println(key);

  if (key == '#') {
    Serial.printf("[KEYPAD] Code submitted: %s (%d digits)\n", enteredCode.c_str(), enteredCode.length());

    // Pre-validate before hitting backend
    if (enteredCode.length() != 10) {
      String msg = "Need 10 digits";
      denyAccess(msg.c_str());
      enteredCode = "";
      return;
    }

    String reason;
    if (validateCodeWithBackend(enteredCode, reason)) {
      doUnlock();
    } else {
      // Map backend reason codes to friendly messages
      String friendlyReason;
      if (reason == "invalid_format")       friendlyReason = "Invalid format";
      else if (reason == "unknown_member")  friendlyReason = "ID not found";
      else if (reason == "invalid_totp")    friendlyReason = "Wrong TOTP code";
      else if (reason == "no_eligibility")  friendlyReason = "No unlock earned";
      else if (reason == "member_inactive") friendlyReason = "Account inactive";
      else if (reason == "No WiFi")         friendlyReason = "No WiFi";
      else                                  friendlyReason = reason;
      denyAccess(friendlyReason.c_str());
    }
    enteredCode = "";

  } else if (key == '*') {
    enteredCode = "";
    showOLED("** FRZR BURN **", "Enter code + #");

  } else {
    enteredCode += key;
    String masked = "";
    for (unsigned int i = 0; i < enteredCode.length(); i++) masked += '*';
    showOLED("Enter code:", masked.c_str());
  }
}
