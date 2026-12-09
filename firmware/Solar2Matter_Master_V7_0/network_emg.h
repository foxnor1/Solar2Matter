#pragma once
/*
 * network_emg.h — Wi-Fi, Static IP, Emergency AP (192.168.50.1), Watchdog & MQTT 3.1.1
 * إدارة الشبكة وتثبيت IP وشبكة الطوارئ ومراقب الاتصال وبث MQTT المدمج
 */

void setupWebServer(); // تصريح مسبق من web_ui.h

void startEmergencyAp() {
  if (emgApActive || !cfgEmgEn) return;
  WiFi.mode(WIFI_AP_STA);
  WiFi.setSleep(false);
  WiFi.softAPConfig(EMG_AP_IP, EMG_AP_GW, EMG_AP_SN);
  bool ok = (cfgEmgPass.length() >= 8)
              ? WiFi.softAP(cfgEmgSsid.c_str(), cfgEmgPass.c_str())
              : WiFi.softAP(cfgEmgSsid.c_str());
  if (ok) {
    emgApActive    = true;
    lastStaRetryMs = millis();
    Serial.printf("[EMG-AP] Active -> SSID: %s | IP: %s\n",
                  cfgEmgSsid.c_str(), WiFi.softAPIP().toString().c_str());
  }
}

void stopEmergencyAp() {
  if (!emgApActive) return;
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  emgApActive = false;
  Serial.println("[EMG-AP] Main WiFi stable -> Emergency AP closed");
}

void checkConnectivityWatchdog() {
  uint32_t now = millis();
  bool wifiNow = (WiFi.status() == WL_CONNECTED);

  if (wifiNow) {
    if (!prevWifiConnected) {
      Serial.printf("[WiFi] Reconnected! IP: %s\n", WiFi.localIP().toString().c_str());
      queueAllSlotsReachableRefresh();
    }
    prevWifiConnected = true;
    lastWifiOkMs      = now;
    wifiLostAtMs      = 0;

    if (emgApActive) {
      if (wifiRecoveredAtMs == 0) wifiRecoveredAtMs = now;
      if ((now - wifiRecoveredAtMs) >= 60000UL) {
        stopEmergencyAp();
        wifiRecoveredAtMs = 0;
      }
    }
  } else {
    prevWifiConnected = false;
    wifiRecoveredAtMs = 0;
    if (wifiLostAtMs == 0) wifiLostAtMs = now;

    if (cfgEmgEn && !emgApActive && (now - wifiLostAtMs) >= ((uint32_t)cfgEmgDelaySec * 1000UL)) {
      startEmergencyAp();
    }

    if (emgApActive) {
      if ((now - lastStaRetryMs) >= 45000UL) {
        lastStaRetryMs = now;
        if (!cfgSsid.isEmpty()) WiFi.begin(cfgSsid.c_str(), cfgPass.c_str());
      }
      if (WiFi.softAPgetStationNum() == 0 && (now - lastWifiOkMs) >= 900000UL) {
        ESP.restart();
      }
    } else if ((now - lastWifiOkMs) >= WIFI_REBOOT_MS) {
      ESP.restart();
    }
  }

  if (cfgSource == "ws" && wifiNow) {
    uint32_t silentMs = now - lastWsActivityMs;
    if (silentMs >= WS_REBOOT_MS) {
      ESP.restart();
    } else if (silentMs >= WS_RECONNECT_MS && (now - lastWsKickMs) >= 30000UL) {
      lastWsKickMs = now;
      webSocket.disconnect();
      webSocket.begin(cfgSolarHost.c_str(), cfgSolarPort, cfgSolarPath.c_str());
    }
  }
}

bool tryConnectWifi(const String& ssid, const String& pass, uint32_t timeoutMs) {
  if (ssid.isEmpty()) return false;
  WiFi.disconnect(true);
  delay(100);
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(false);
  WiFi.setAutoReconnect(true);

  if (cfgStaticEn) {
    IPAddress ip, gw, sn, dns;
    if (ip.fromString(cfgStaticIp) && gw.fromString(cfgGateway) && sn.fromString(cfgSubnet)) {
      if (!dns.fromString(cfgDns)) dns = gw;
      WiFi.config(ip, gw, sn, dns);
    }
  }

  WiFi.begin(ssid.c_str(), pass.c_str());
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - t0) < timeoutMs) {
    updateStatusLeds();
    delay(200);
  }
  return (WiFi.status() == WL_CONNECTED);
}

void startAccessPoint() {
  apMode    = true;
  apStartMs = millis();
  WiFi.disconnect(true);
  delay(100);
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP("Solar2Matter-Setup");
  delay(200);
  dnsServer.start(53, "*", WiFi.softAPIP());
  setupWebServer();
  Serial.println("[AP] Setup Mode Active -> Solar2Matter-Setup (192.168.4.1)");
}

void checkBootButton() {
  static uint32_t pressStart = 0;
  if (digitalRead(BTN_BOOT_PIN) == LOW) {
    if (pressStart == 0) pressStart = millis();
    if (millis() - pressStart >= 5000UL) {
      clearWifiSettings();
      delay(300);
      ESP.restart();
    }
  } else {
    pressStart = 0;
  }
}

// ===== محرك MQTT 3.1.1 المدمج بدون مكتبات خارجية =====
void mqttWriteStr(uint8_t* buf, size_t& pos, const String& s) {
  uint16_t len = (uint16_t)s.length();
  buf[pos++] = (uint8_t)(len >> 8);
  buf[pos++] = (uint8_t)(len & 0xFF);
  memcpy(buf + pos, s.c_str(), len);
  pos += len;
}

bool mqttEnsureConnected() {
  if (!cfgMqttEn || cfgMqttHost.isEmpty() || WiFi.status() != WL_CONNECTED) {
    mqttConnected = false; return false;
  }
  if (mqttNetClient.connected() && mqttConnected) return true;
  uint32_t now = millis();
  if ((now - lastMqttTryMs) < 10000UL) return false;
  lastMqttTryMs = now;

  mqttNetClient.stop();
  mqttNetClient.setTimeout(1500);
  if (!mqttNetClient.connect(cfgMqttHost.c_str(), cfgMqttPort)) {
    mqttConnected = false; return false;
  }

  uint64_t mac = ESP.getEfuseMac();
  char cid[24];
  snprintf(cid, sizeof(cid), "s2m-%06X", (uint32_t)(mac & 0xFFFFFFULL));
  String clientId(cid);

  bool hasUser = !cfgMqttUser.isEmpty();
  bool hasPass = !cfgMqttPass.isEmpty();
  uint8_t flags = 0x02 | (hasUser ? 0x80 : 0) | (hasPass ? 0x40 : 0);

  size_t remLen = 10 + (2 + clientId.length()) +
                  (hasUser ? (2 + cfgMqttUser.length()) : 0) +
                  (hasPass ? (2 + cfgMqttPass.length()) : 0);
  uint8_t pkt[256];
  if (remLen + 4 > sizeof(pkt)) { mqttNetClient.stop(); return false; }

  size_t pos = 0;
  pkt[pos++] = 0x10;
  size_t x = remLen;
  do { uint8_t enc = x % 128; x /= 128; if (x > 0) enc |= 128; pkt[pos++] = enc; } while (x > 0);
  pkt[pos++] = 0x00; pkt[pos++] = 0x04;
  pkt[pos++] = 'M';  pkt[pos++] = 'Q'; pkt[pos++] = 'T'; pkt[pos++] = 'T';
  pkt[pos++] = 0x04; pkt[pos++] = flags; pkt[pos++] = 0x00; pkt[pos++] = 0x3C;

  mqttWriteStr(pkt, pos, clientId);
  if (hasUser) mqttWriteStr(pkt, pos, cfgMqttUser);
  if (hasPass) mqttWriteStr(pkt, pos, cfgMqttPass);

  mqttNetClient.write(pkt, pos);
  mqttNetClient.flush();

  uint8_t ack[4] = {0};
  uint32_t t0 = millis();
  while (mqttNetClient.available() < 4 && (millis() - t0) < 1200UL) delay(5);
  if (mqttNetClient.readBytes(ack, 4) == 4 && ack[0] == 0x20 && ack[3] == 0x00) {
    mqttConnected = true; lastMqttPingMs = millis();
    return true;
  }
  mqttNetClient.stop(); mqttConnected = false;
  return false;
}

void mqttPublishPayload(const String& topic, const String& payload, bool retain = true) {
  if (!mqttEnsureConnected()) return;
  size_t tLen = topic.length(), pLen = payload.length(), remLen = 2 + tLen + pLen;
  uint8_t hdr[8]; size_t hPos = 0;
  hdr[hPos++] = retain ? 0x31 : 0x30;
  size_t x = remLen;
  do { uint8_t enc = x % 128; x /= 128; if (x > 0) enc |= 128; hdr[hPos++] = enc; } while (x > 0);
  hdr[hPos++] = (uint8_t)(tLen >> 8);
  hdr[hPos++] = (uint8_t)(tLen & 0xFF);
  mqttNetClient.write(hdr, hPos);
  mqttNetClient.write((const uint8_t*)topic.c_str(), tLen);
  mqttNetClient.write((const uint8_t*)payload.c_str(), pLen);
  mqttNetClient.flush();
}

void loopMqttPublisher() {
  if (!cfgMqttEn) {
    if (mqttConnected) { mqttNetClient.stop(); mqttConnected = false; }
    return;
  }
  while (mqttNetClient.available()) mqttNetClient.read();

  uint32_t now = millis();
  if (mqttConnected && (now - lastMqttPingMs) >= 25000UL) {
    lastMqttPingMs = now;
    uint8_t ping[2] = {0xC0, 0x00};
    mqttNetClient.write(ping, 2);
  }
  if ((now - lastMqttPubMs) < ((uint32_t)cfgMqttSec * 1000UL)) return;
  lastMqttPubMs = now;

  JsonDocument doc;
  doc["ver"]        = "7.0";
  doc["board"]      = BOARD_TAG;
  doc["connected"]  = inv.invConnected;
  doc["mode"]       = inv.mode;
  doc["batt_v"]     = round(inv.battVolt * 100.0) / 100.0;
  doc["batt_pct"]   = inv.battPct;
  doc["batt_net_w"] = round(inv.battNetW);
  doc["pv_w"]       = round(inv.pvTotalW);
  doc["load_w"]     = inv.outWatt;
  doc["solar_cov"]  = round(inv.solarCovPct * 10.0) / 10.0;
  doc["grid_v"]     = inv.gridVolt;
  doc["inv_temp"]   = inv.invTemp;
  doc["pv_kwh"]     = round(inv.pvKwhToday * 1000.0) / 1000.0;
  doc["load_kwh"]   = round(inv.loadKwhToday * 1000.0) / 1000.0;
  doc["wx_temp"]    = wx.valid ? wx.tempC : -99.0f;
  doc["wx_cloud"]   = wx.valid ? wx.cloudPct : -1;
  doc["wx_rad"]     = wx.valid ? round(wx.solarRadWm2) : -1;
  doc["sat_online"] = getOnlineNodesCount();
  doc["sat_load_w"] = round(getTotalSatNodesWatt());

  String out;
  serializeJson(doc, out);
  mqttPublishPayload(cfgMqttTopic, out, true);
}
