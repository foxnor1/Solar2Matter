#pragma once
/*
 * oled_display.h — 0.96" I2C OLED Display (SSD1306 128x64, 3 Rotating Pages)
 * محرك شاشة OLED بثلاث صفحات دوّارة وحماية ضد الاحتراق
 */

#if USE_OLED_DISPLAY
  Adafruit_SSD1306 oled(128, 64, &Wire, -1);
  bool     oledReady    = false;
  uint32_t lastOledMs   = 0;
  uint8_t  oledPage     = 0;
  uint32_t lastOledPgMs = 0;

  void initOledDisplay() {
    if (!cfgOledEn) return;
    Wire.begin(OLED_SDA_PIN, OLED_SCL_PIN);
    Wire.setClock(400000UL);
    if (oled.begin(SSD1306_SWITCHCAPVCC, 0x3C) || oled.begin(SSD1306_SWITCHCAPVCC, 0x3D)) {
      oledReady = true;
      oled.clearDisplay();
      oled.setTextColor(SSD1306_WHITE);
      oled.setTextSize(1);
      oled.setCursor(14, 14); oled.println("Solar2Matter V7.0");
      oled.setCursor(22, 30); oled.println(BOARD_TAG);
      oled.setCursor(18, 46); oled.println("Nour Almoslem");
      oled.display();
      Serial.println("[OLED] SSD1306 128x64 Initialized");
    }
  }

  void updateOledDisplay() {
    if (!oledReady || !cfgOledEn) return;
    uint32_t now = millis();
    if ((now - lastOledMs) < 500UL) return;
    lastOledMs = now;

    if ((now - lastOledPgMs) >= 5500UL) {
      lastOledPgMs = now;
      oledPage = (oledPage + 1) % 3;
    }

    int ox = ((now / 30000UL) % 2 == 0) ? 0 : 1;
    oled.clearDisplay();
    oled.setTextColor(SSD1306_WHITE);
    oled.setTextSize(1);

    oled.setCursor(ox, 0);
    if (apMode) {
      oled.print("SETUP AP MODE");
    } else {
      oled.print(WiFi.status() == WL_CONNECTED ? "WiFi:OK " : (emgApActive ? "EMG:ON  " : "WiFi:-- "));
      oled.print((matterStarted && Matter.isDeviceCommissioned()) ? "MTR:OK" : "MTR:--");
    }
    oled.setCursor(92 + ox, 0);
    String shortMd = inv.mode;
    if (shortMd.length() > 5) shortMd = shortMd.substring(0, 5);
    oled.print(shortMd);
    oled.drawFastHLine(0, 10, 128, SSD1306_WHITE);

    if (apMode) {
      oled.setCursor(ox, 18); oled.println("SSID: Solar2Matter-Setup");
      oled.setCursor(ox, 34); oled.print("IP:   "); oled.println(WiFi.softAPIP());
      oled.setCursor(ox, 50); oled.println("Open browser to setup");
      oled.display();
      return;
    }

    if (oledPage == 0) {
      oled.setTextSize(2);
      oled.setCursor(ox, 14);
      oled.printf("%d%%", inv.battPct);
      oled.setTextSize(1);
      oled.setCursor(56 + ox, 14);
      oled.printf("%.1fV %+.0fW", inv.battVolt, inv.battNetW);
      oled.drawRect(56 + ox, 24, 70, 6, SSD1306_WHITE);
      int fillW = constrain((inv.battPct * 68) / 100, 0, 68);
      if (fillW > 0) oled.fillRect(57 + ox, 25, fillW, 4, SSD1306_WHITE);
      oled.setCursor(ox, 36); oled.printf("SOLAR: %4.0f W (%2.0f%%)", inv.pvTotalW, inv.solarCovPct);
      oled.setCursor(ox, 50); oled.printf("LOAD : %4d W (%2d%%)", inv.outWatt, inv.outPct);
    } else if (oledPage == 1) {
      oled.setCursor(ox, 15); oled.printf("GRID : %.0fV  %.1fHz", inv.gridVolt, inv.gridFreq);
      oled.setCursor(ox, 28); oled.printf("PV Day: %.2f kWh", inv.pvKwhToday);
      oled.setCursor(ox, 40); oled.printf("Ld Day: %.2f kWh", inv.loadKwhToday);
      oled.setCursor(ox, 53);
      if (emgApActive && WiFi.status() != WL_CONNECTED) {
        oled.print("EMG: "); oled.print(WiFi.softAPIP());
      } else {
        oled.print("IP: "); oled.print(WiFi.localIP());
      }
    } else {
      oled.setCursor(ox, 15);
      if (wx.valid) oled.printf("WX: %.1fC  RH:%d%%", wx.tempC, wx.humidity);
      else          oled.print("WX: Waiting Open-Meteo");
      oled.setCursor(ox, 28);
      if (wx.valid) oled.printf("Cloud:%d%% Rad:%.0fW", wx.cloudPct, wx.solarRadWm2);
      else          oled.print("Cloud:--  Rad:--");
      oled.setCursor(ox, 41);
      oled.printf("Nodes Online: %u/%u", getOnlineNodesCount(), MAX_SAT_NODES);
      oled.setCursor(ox, 53);
      oled.printf("Nodes Load : %.0f W", getTotalSatNodesWatt());
    }
    oled.display();
  }
#endif
