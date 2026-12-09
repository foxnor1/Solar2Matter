/*
 * Solar2Matter V7.0 Modular (Master)
 * Voltronic PI30 / Solar2MQTT -> Matter Bridge (8 Configurable Slots, Anti-Offline)
 * + Open-Meteo Weather (HTTP, Aleppo default) + Multi-Node Satellite Manager (up to 6 Nodes)
 * + 0.96" I2C OLED + Dual WS2812B Strips + Emergency AP (192.168.50.1) + MQTT + Web OTA
 * Supported Boards: Seeed Studio XIAO ESP32-S3 & XIAO ESP32-C6
 * Author: Nour Almoslem (foxnor1)
 * License: MIT
 */

#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <HTTPClient.h>
#include <Preferences.h>
#include <Update.h>
#include <Matter.h>
#include <esp_matter.h>
#include <app/server/Server.h>
#include <app/server/CommissioningWindowManager.h>
#include <WebSocketsClient.h>
#include <ArduinoJson.h>
#include <math.h>

// ===== Hardware & Feature Flags | خيارات العتاد والميزات =====
#define USE_ARDUINO_MDNS         0  // 0 recommended to avoid IPv6 mDNS conflict with Matter | 0 موصى به لمنع تعارض mDNS مع Matter
#define USE_LUX_SENSORS          1  // 1 = Illuminance (Lux) for Watts | 0 = Temp (kW) — حساسات إضاءة للواط أو حرارة للكيلوواط
#define USE_EXTERNAL_MATTER_LED  0  // 0 = Smart built-in LED | 1 = External Matter LED on D0 — الليد المدمج أو ليد خارجي
#define USE_OLED_DISPLAY         1  // 1 = Enable 0.96" I2C OLED (SSD1306 128x64) on D4/D5 | تفعيل شاشة OLED
#define USE_WS2812_STRIPS        1  // 1 = Dual WS2812B strips on D1 (Battery) & D2 (Load) | تفعيل حبلي الليد

#if USE_OLED_DISPLAY
  #include <Wire.h>
  #include <Adafruit_GFX.h>
  #include <Adafruit_SSD1306.h>
#endif

#if USE_WS2812_STRIPS
  #include <Adafruit_NeoPixel.h>
#endif

// ===== Modular Tabs (Auto-loaded by Arduino IDE) | التبويبات المعيارية =====
#include "config.h"
#include "nodes_mgr.h"
#include "weather.h"
#include "matter_bridge.h"
#include "inverter.h"
#include "oled_display.h"
#include "leds_ws2812.h"
#include "network_emg.h"
#include "web_ui.h"

void setup() {
  Serial.begin(115200);
  pinMode(BTN_BOOT_PIN, INPUT_PULLUP);
  initStatusLeds();
  delay(800);

  loadSettings();
  initNodesManager();

#if USE_OLED_DISPLAY
  initOledDisplay();
#endif
#if USE_WS2812_STRIPS
  initAddressableStrips();
#endif

  if (cfgSsid.isEmpty() && cfgSsid2.isEmpty()) {
    startAccessPoint();
    return;
  }

  bool connected = tryConnectWifi(cfgSsid, cfgPass, 15000UL);
  if (!connected && !cfgSsid2.isEmpty()) {
    Serial.println("[WiFi] Primary failed -> Trying Backup WiFi...");
    connected = tryConnectWifi(cfgSsid2, cfgPass2, 15000UL);
  }

  if (!connected) {
    if (cfgEmgEn && !cfgSsid.isEmpty()) {
      Serial.println("[WiFi] Router offline at boot -> Starting Emergency AP (192.168.50.1)");
      startEmergencyAp();
      wifiLostAtMs = millis();
      prevWifiConnected = false;
    } else {
      Serial.println("[WiFi] All networks failed -> Fallback to Setup AP");
      startAccessPoint();
      return;
    }
  } else {
    prevWifiConnected = true;
    Serial.printf("[WiFi] Connected on %s! IP: http://%s\n",
                  BOARD_TAG, WiFi.localIP().toString().c_str());

#if USE_ARDUINO_MDNS
    if (MDNS.begin(cfgHostName.c_str())) {
      MDNS.addService("http", "tcp", 80);
      Serial.printf("[mDNS] http://%s.local\n", cfgHostName.c_str());
    }
#endif
  }

  matterStarted = setupMatterBridge();
  setupWebServer();

  lastWifiOkMs     = millis();
  lastWsActivityMs = millis();
  inv.lastKwhSaveMs= millis();

  if (cfgSource == "serial") {
    inv.protocol = "PI30_DIRECT";
    InvSerial.begin(2400, SERIAL_8N1, INV_RX_PIN, INV_TX_PIN);
    serNextPollMs = millis() + 1000UL;
    Serial.println("[SRC] Direct Serial (Voltronic PI30 @ 2400bps) Active");
  } else {
    webSocket.begin(cfgSolarHost.c_str(), cfgSolarPort, cfgSolarPath.c_str());
    webSocket.onEvent(webSocketEvent);
    webSocket.setReconnectInterval(5000);
    webSocket.enableHeartbeat(15000, 3000, 2);
    Serial.println("[SRC] Solar2MQTT WebSocket Mode Active");
  }
}

void loop() {
  checkBootButton();
  updateStatusLeds();

  if (pendingReboot && millis() >= rebootAtMs) {
    ESP.restart();
  }

  if (apMode) {
#if USE_OLED_DISPLAY
    updateOledDisplay();
#endif
#if USE_WS2812_STRIPS
    updateAddressableStrips();
#endif
    dnsServer.processNextRequest();
    server.handleClient();
    if ((!cfgSsid.isEmpty() || !cfgSsid2.isEmpty()) &&
        WiFi.softAPgetStationNum() == 0 &&
        (millis() - apStartMs) >= AP_RETRY_REBOOT_MS) {
      ESP.restart();
    }
    return;
  }

  checkConnectivityWatchdog();
  updateInverterConnectionState();
  updateActiveAlerts();
  updateNodesHealth();
  loopWeatherFetch();
  sampleHistory();
  syncMatter(false);
  loopMqttPublisher();
#if USE_OLED_DISPLAY
  updateOledDisplay();
#endif
#if USE_WS2812_STRIPS
  updateAddressableStrips();
#endif

  if (cfgSource == "serial") {
    pollSerialInverter();
  } else {
    webSocket.loop();
  }

  server.handleClient();
}
