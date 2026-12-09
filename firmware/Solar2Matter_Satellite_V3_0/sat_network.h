#pragma once
/*
 * sat_network.h — Wi-Fi, Static IP, Emergency Failover & Two-Way Sync with Master V7.0
 * إدارة الشبكة والتحول لشبكة الطوارئ والمزامنة الثنائية السلسة مع الماستر
 */

void setupWebServer(); // تصريح مسبق من sat_web.h

void resetStaticIpToDhcp() {
#if defined(ESP8266)
  WiFi.config(IPAddress(0, 0, 0, 0), IPAddress(0, 0, 0, 0), IPAddress(0, 0, 0, 0));
#else
  WiFi.config(INADDR_NONE, INADDR_NONE, INADDR_NONE);
#endif
}

bool connectWifiNetwork(bool useEmergency, uint32_t timeoutMs) {
  const String& targetSsid = useEmergency ? cfgEmgSsid : cfgSsid;
  const String& targetPass = useEmergency ? cfgEmgPass : cfgPass;
  if (targetSsid.isEmpty()) return false;

  WiFi.disconnect(false);
  delay(80);
  WiFi.mode(WIFI_STA);
#if defined(ESP8266)
  WiFi.setSleepMode(WIFI_NONE_SLEEP);
#else
  WiFi.setSleep(false);
#endif

  if (!useEmergency && cfgStaticEn) {
    IPAddress ip, gw, sn, dns;
    if (ip.fromString(cfgStaticIp) && gw.fromString(cfgGateway) && sn.fromString(cfgSubnet)) {
      if (!dns.fromString(cfgDns)) dns = gw;
      WiFi.config(ip, gw, sn, dns);
    }
  } else {
    resetStaticIpToDhcp();
  }

  WiFi.begin(targetSsid.c_str(), targetPass.c_str());
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - t0) < timeoutMs) {
    digitalWrite(PIN_LED_STAT, ((millis() / 250UL) % 2) ? LED_STAT_OFF : LED_STAT_ON);
    delay(120);
  }

  if (WiFi.status() == WL_CONNECTED) {
    onEmergencyLink    = useEmergency;
    primaryFailSinceMs = 0;
    lastEmgProbeMs     = millis();
    lastSyncMs         = 0;
    Serial.printf("[SAT-WiFi] Connected (%s) -> %s | IP: %s\n",
                  useEmergency ? "EMG" : "LAN", targetSsid.c_str(), WiFi.localIP().toString().c_str());
    return true;
  }
  return false;
}

void manageNetworkFailover() {
  if (apMode) return;
  uint32_t now = millis();
  bool wifiOk  = (WiFi.status() == WL_CONNECTED);

  if (!onEmergencyLink) {
    bool masterStale = (!mData.online || (now - mData.lastOkMs) > EMG_TRIGGER_MS);
    if (!wifiOk || masterStale) {
      if (primaryFailSinceMs == 0) primaryFailSinceMs = now;
      if (cfgEmgEn && !cfgEmgSsid.isEmpty() && (now - primaryFailSinceMs) >= EMG_TRIGGER_MS) {
        Serial.println("[SAT-EMG] Switching to Emergency AP...");
        if (connectWifiNetwork(true, 10000UL)) return;
        primaryFailSinceMs = now;
        connectWifiNetwork(false, 8000UL);
      } else if (!wifiOk && (now - primaryFailSinceMs) >= 10000UL) {
        WiFi.reconnect();
      }
    } else {
      primaryFailSinceMs = 0;
    }
  } else {
    if (!wifiOk || (now - lastEmgProbeMs) >= EMG_RETURN_PROBE_MS) {
      lastEmgProbeMs = now;
      if (!connectWifiNetwork(false, 9000UL)) {
        connectWifiNetwork(true, 8000UL);
      }
    }
  }
}

void syncWithMasterNode() {
  if (apMode || WiFi.status() != WL_CONNECTED) {
    mData.online = false;
    return;
  }
  uint32_t now = millis();
  if (!urgentReportNeeded && (now - lastSyncMs) < cfgPollMs) return;
  lastSyncMs         = now;
  urgentReportNeeded = false;

  JsonDocument outDoc;
  outDoc["id"]   = cfgNodeName;
  outDoc["ip"]   = WiFi.localIP().toString();
  outDoc["role"] = (cfgNodeRole == 1) ? "LEDs" : ((cfgNodeRole == 2) ? "Meter+Relays" : "All");
  outDoc["link"] = onEmergencyLink ? "EMG" : "LAN";
  outDoc["rssi"] = WiFi.RSSI();
  outDoc["mtr"]  = meter.ready;
  outDoc["v"]    = round(meter.volt * 10.0f) / 10.0f;
  outDoc["hz"]   = round(meter.freq * 10.0f) / 10.0f;
  outDoc["r1"]   = relay1State;
  outDoc["i1"]   = round(meter.i1 * 100.0f) / 100.0f;
  outDoc["w1"]   = round(meter.w1 * 10.0f) / 10.0f;
  outDoc["ov1"]  = ovl1Tripped;
  outDoc["r2"]   = relay2State;
  outDoc["i2"]   = round(meter.i2 * 100.0f) / 100.0f;
  outDoc["w2"]   = round(meter.w2 * 10.0f) / 10.0f;
  outDoc["ov2"]  = ovl2Tripped;

  String body;
  serializeJson(outDoc, body);
  lastReportedW1 = meter.w1;
  lastReportedW2 = meter.w2;

  WiFiClient client;
  HTTPClient http;
  String url = "http://" + activeMasterHost() + ":" + String(cfgMasterPort) + "/api/satellite/report";
  http.setTimeout(1500);
  if (http.begin(client, url)) {
    http.addHeader("Content-Type", "application/json");
    int code = http.POST(body);
    if (code == 200) {
      String payload = http.getString();
      JsonDocument doc;
      if (!deserializeJson(doc, payload) && (doc["ok"] | false)) {
        mData.online       = true;
        mData.lastOkMs     = now;
        mData.invConnected = doc["inv_conn"]   | false;
        mData.mode         = doc["mode"]       | "-";
        mData.battPct      = doc["batt_pct"]   | 0;
        mData.battVolt     = doc["batt_v"]     | 0.0f;
        mData.battNetW     = doc["batt_net_w"] | 0.0f;
        mData.pvW          = doc["pv_w"]       | 0.0f;
        mData.loadW        = doc["load_w"]     | 0;
        mData.maxLoadW     = doc["max_load_w"] | 3500;
        mData.minBattPct   = doc["min_batt_p"] | 25;
        mData.gridOn       = doc["grid_on"]    | false;
        mData.masterRelCmd = doc["relay_cmd"]  | false;
        mData.autoShed     = doc["auto_shed"]  | false;

        // استقبال أوامر التشغيل/الفصل المباشرة من واجهة الماستر لهذه العقدة
        uint32_t seq = doc["cmd_seq"] | 0;
        if (seq > lastMasterCmdSeq) {
          lastMasterCmdSeq = seq;
          int c1 = doc["cmd_r1"] | -1;
          int c2 = doc["cmd_r2"] | -1;
          if (c1 >= 0) setChannelState(1, c1 == 1);
          if (c2 >= 0) setChannelState(2, c2 == 1);
        }
      }
    }
    http.end();
  }
  if (mData.online && (now - mData.lastOkMs) > FAILSAFE_TIMEOUT_MS) {
    mData.online = false;
  }
}

void startAccessPoint() {
  apMode    = true;
  apStartMs = millis();
  WiFi.disconnect(true);
  delay(100);
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP("Solar2Matter-Sat-Setup");
  delay(200);
  dnsServer.start(53, "*", WiFi.softAPIP());
  setupWebServer();
  Serial.println("[SAT-AP] Active -> Solar2Matter-Sat-Setup (192.168.4.1)");
}

void checkResetButton() {
  static uint32_t t0 = 0;
  if (digitalRead(PIN_BTN_RST) == LOW) {
    if (t0 == 0) t0 = millis();
    if ((millis() - t0) >= 5000UL) {
      clearWifiSettings();
      delay(200);
      ESP.restart();
    }
  } else {
    t0 = 0;
  }
}
