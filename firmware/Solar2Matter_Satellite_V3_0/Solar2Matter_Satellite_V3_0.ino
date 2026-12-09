/*
 * Solar2Matter Satellite Node V3.0 Modular (for Master V7.0)
 * Features:
 *   - Native Sonoff DUALR3-POW V1.6 profile + Zero-Dependency CSE7761 Dual-Channel Power Meter
 *   - Wall Switches (SW1/SW2) + Local Overload Protection + Two-Way Live Sync with Master V7.0
 *   - Wireless Firmware Update (Web OTA) for both ESP32 and ESP8266
 *   - Bilingual AR/EN Web UI with clean RTL/LTR alignment, Static IP & Emergency AP Failover
 *   - Optional 0.96" I2C OLED & Dual WS2812B LED Strips (for non-DUALR3 nodes)
 * Supported Boards: Sonoff DUALR3 V1.6 (ESP32), XIAO ESP32-C6/S3, ESP32, ESP8266 (NodeMCU/D1 Mini)
 * Author: Nour Almoslem (foxnor1)
 * License: MIT
 */

// ===== Board Selection | اختيار نوع اللوحة =====
// 0 = Generic boards: XIAO ESP32-C6 / XIAO ESP32-S3 / ESP8266 / ESP32 (SAFE DEFAULT | الافتراضي الآمن)
// 1 = Sonoff DUALR3-POW V1.6 ONLY (classic ESP32 Dev Module + CSE7761 | للوحة Sonoff DUALR3 فقط)
#define SAT_BOARD_SONOFF_DUALR3  0

// ===== Peripheral Options (Auto-disabled on DUALR3 for 220V safety) | خيارات الملحقات =====
#if SAT_BOARD_SONOFF_DUALR3
  #define USE_CSE7761   1
  #define USE_SAT_OLED  0
  #define USE_SAT_LEDS  0
#else
  #define USE_CSE7761   0
  #define USE_SAT_OLED  1
  #define USE_SAT_LEDS  1
#endif

#if defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <ESP8266WebServer.h>
  #include <ESP8266HTTPClient.h>
  #include <Updater.h>
  #include <EEPROM.h>
  using WebServerType = ESP8266WebServer;
#else
  #include <WiFi.h>
  #include <WebServer.h>
  #include <HTTPClient.h>
  #include <Update.h>
  #include <Preferences.h>
  using WebServerType = WebServer;
#endif

#include <DNSServer.h>
#include <ArduinoJson.h>
#include <math.h>

#if USE_SAT_OLED
  #include <Wire.h>
  #include <Adafruit_GFX.h>
  #include <Adafruit_SSD1306.h>
#endif

#if USE_SAT_LEDS
  #include <Adafruit_NeoPixel.h>
#endif

// ===== Modular Tabs (Auto-loaded by Arduino IDE) | التبويبات المعيارية =====
#include "board_config.h"
#include "sat_storage.h"
#include "cse7761.h"
#include "sat_hardware.h"
#include "sat_network.h"
#include "sat_ota.h"
#include "sat_web.h"

void setup() {
  Serial.begin(115200);
  pinMode(PIN_BTN_RST, INPUT_PULLUP);
  digitalWrite(PIN_LED_STAT, LED_STAT_OFF);
  pinMode(PIN_LED_STAT, OUTPUT);

  loadSettings();
  initRelaysAndSwitches();

#if USE_CSE7761
  initCse7761();
#endif
#if USE_SAT_OLED
  initOled();
#endif
#if USE_SAT_LEDS
  initStrips();
#endif

  if (cfgSsid.isEmpty()) {
    startAccessPoint();
    return;
  }

  bool ok = connectWifiNetwork(false, 12000UL);
  if (!ok && cfgEmgEn && !cfgEmgSsid.isEmpty()) {
    Serial.println("[SAT] Primary failed at boot -> Trying Emergency AP...");
    ok = connectWifiNetwork(true, 10000UL);
  }

  if (!ok) {
    startAccessPoint();
    return;
  }

  setupWebServer();
}

void loop() {
  checkResetButton();

  if (pendingReboot && millis() >= rebootAtMs) {
    ESP.restart();
  }

#if USE_CSE7761
  pollCse7761();
#endif
  pollWallSwitches();

  if (apMode) {
    digitalWrite(PIN_LED_STAT, ((millis() / 150UL) % 2) ? LED_STAT_OFF : LED_STAT_ON);
    dnsServer.processNextRequest();
    server.handleClient();
#if USE_SAT_LEDS
    updateStrips();
#endif
#if USE_SAT_OLED
    updateOled();
#endif
    if (!cfgSsid.isEmpty() && WiFi.softAPgetStationNum() == 0 && (millis() - apStartMs) >= AP_RETRY_REBOOT_MS) {
      ESP.restart();
    }
    return;
  }

  digitalWrite(PIN_LED_STAT, mData.online ? LED_STAT_ON : (((millis() / 600UL) % 2) ? LED_STAT_OFF : LED_STAT_ON));

  manageNetworkFailover();
  syncWithMasterNode();
  updateRelaysAndProtection();
#if USE_SAT_LEDS
  updateStrips();
#endif
#if USE_SAT_OLED
  updateOled();
#endif
  server.handleClient();
}
