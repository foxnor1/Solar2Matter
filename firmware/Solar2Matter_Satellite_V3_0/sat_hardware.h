#pragma once
/*
 * sat_hardware.h — Relays, Local Overload Cut, Wall Switches (SW1/SW2), OLED & WS2812B
 * قيادة الريليهات وحماية الحمل الزائد ومفاتيح الحائط وشاشة OLED وحبلي الليد
 */

uint32_t ovl1SinceMs = 0;
uint32_t ovl2SinceMs = 0;
int      lastSw1Lvl  = HIGH;
int      lastSw2Lvl  = HIGH;
uint32_t lastSw1Ms   = 0;
uint32_t lastSw2Ms   = 0;

void applyRelayHardware(bool r1, bool r2) {
  bool changed = (r1 != relay1State) || (r2 != relay2State);
  relay1State = r1;
  relay2State = r2;
  if (!cfgRelayEn || cfgNodeRole == 1) return;
  uint8_t onLevel  = cfgRelayActLow ? LOW : HIGH;
  uint8_t offLevel = cfgRelayActLow ? HIGH : LOW;
  digitalWrite(PIN_RELAY_1, r1 ? onLevel : offLevel);
  digitalWrite(PIN_RELAY_2, r2 ? onLevel : offLevel);
  if (changed) urgentReportNeeded = true;
}

void setChannelState(uint8_t ch, bool on) {
  if (ch == 1) {
    if (on) ovl1Tripped = false;
    applyRelayHardware(on, relay2State);
  } else if (ch == 2) {
    if (on) ovl2Tripped = false;
    applyRelayHardware(relay1State, on);
  }
}

void initRelaysAndSwitches() {
  if (cfgRelayEn && cfgNodeRole != 1) {
    uint8_t initLvl = cfgFailSafeOn ? (cfgRelayActLow ? LOW : HIGH) : (cfgRelayActLow ? HIGH : LOW);
    digitalWrite(PIN_RELAY_1, initLvl);
    digitalWrite(PIN_RELAY_2, initLvl);
    pinMode(PIN_RELAY_1, OUTPUT);
    pinMode(PIN_RELAY_2, OUTPUT);
    applyRelayHardware(cfgFailSafeOn, cfgFailSafeOn);
  }
  if (PIN_SW_1 >= 0) {
    pinMode(PIN_SW_1, INPUT_PULLUP);
    lastSw1Lvl = digitalRead(PIN_SW_1);
  }
  if (PIN_SW_2 >= 0) {
    pinMode(PIN_SW_2, INPUT_PULLUP);
    lastSw2Lvl = digitalRead(PIN_SW_2);
  }
}

void pollWallSwitches() {
  uint32_t now = millis();
  if (PIN_SW_1 >= 0) {
    int v = digitalRead(PIN_SW_1);
    if (v != lastSw1Lvl && (now - lastSw1Ms) > 120UL) {
      lastSw1Lvl = v; lastSw1Ms = now;
      setChannelState(1, !relay1State);
    }
  }
  if (PIN_SW_2 >= 0) {
    int v = digitalRead(PIN_SW_2);
    if (v != lastSw2Lvl && (now - lastSw2Ms) > 120UL) {
      lastSw2Lvl = v; lastSw2Ms = now;
      setChannelState(2, !relay2State);
    }
  }
}

void updateRelaysAndProtection() {
  if (!cfgRelayEn || cfgNodeRole == 1) return;
  uint32_t now = millis();

  // 1) حماية الحمل الزائد المحلية (Overload) لكل مخرج مستقل عبر CSE7761
  if (meter.ready) {
    if (cfgCh1MaxW > 0 && relay1State && meter.w1 >= (float)cfgCh1MaxW) {
      if (ovl1SinceMs == 0) ovl1SinceMs = now;
      if ((now - ovl1SinceMs) >= 3000UL) {
        ovl1Tripped = true;
        applyRelayHardware(false, relay2State);
        Serial.printf("[PROT] CH1 Overload! %.0fW >= %uW -> CUT\n", meter.w1, cfgCh1MaxW);
      }
    } else {
      ovl1SinceMs = 0;
    }

    if (cfgCh2MaxW > 0 && relay2State && meter.w2 >= (float)cfgCh2MaxW) {
      if (ovl2SinceMs == 0) ovl2SinceMs = now;
      if ((now - ovl2SinceMs) >= 3000UL) {
        ovl2Tripped = true;
        applyRelayHardware(relay1State, false);
        Serial.printf("[PROT] CH2 Overload! %.0fW >= %uW -> CUT\n", meter.w2, cfgCh2MaxW);
      }
    } else {
      ovl2SinceMs = 0;
    }
  }

  // 2) وضع التبعية التلقائية للماستر (اختياري: عند تفعيل Follow Master)
  if (!cfgFollowMaster) return;

  bool linkOk = (mData.online && (now - mData.lastOkMs) <= FAILSAFE_TIMEOUT_MS);
  if (!linkOk || !mData.invConnected) {
    applyRelayHardware(cfgFailSafeOn, cfgFailSafeOn);
    return;
  }

  bool r1 = ovl1Tripped ? false : mData.masterRelCmd;
  bool r2 = relay2State;
  if (ovl2Tripped) {
    r2 = false;
  } else if (!mData.gridOn && mData.battPct > 0 && mData.battPct <= (int)cfgRel2MinBatt) {
    r2 = false;
  } else if (mData.gridOn || mData.battPct >= (int)cfgRel2RestBatt) {
    r2 = true;
  }
  applyRelayHardware(r1, r2);
}

#if USE_SAT_OLED
  Adafruit_SSD1306 oled(128, 64, &Wire, -1);
  bool     oledReady  = false;
  uint32_t lastOledMs = 0;

  void initOled() {
    if (!cfgOledEn || PIN_OLED_SDA < 0 || PIN_OLED_SCL < 0) return;
    Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);
    if (oled.begin(SSD1306_SWITCHCAPVCC, 0x3C) || oled.begin(SSD1306_SWITCHCAPVCC, 0x3D)) {
      oledReady = true;
      oled.clearDisplay(); oled.setTextColor(SSD1306_WHITE); oled.setTextSize(1);
      oled.setCursor(10, 22); oled.println("Solar2Matter SAT");
      oled.setCursor(32, 38); oled.println("V3.0 Modular");
      oled.display();
    }
  }

  void updateOled() {
    if (!oledReady || !cfgOledEn) return;
    uint32_t now = millis();
    if ((now - lastOledMs) < 500UL) return;
    lastOledMs = now;

    int ox = ((now / 30000UL) % 2 == 0) ? 0 : 1;
    oled.clearDisplay();
    oled.fillRect(0, 0, 128, 12, SSD1306_WHITE);
    oled.setTextColor(SSD1306_BLACK); oled.setTextSize(1);
    oled.setCursor(2 + ox, 2);
    String nm = cfgNodeName; if (nm.length() > 13) nm = nm.substring(0, 13);
    oled.print(nm);
    oled.setCursor(106, 2);
    oled.print(apMode ? "AP " : (mData.online ? (onEmergencyLink ? "EMG" : "OK ") : "OFF"));

    oled.setTextColor(SSD1306_WHITE);
    if (apMode) {
      oled.setCursor(2, 20); oled.println("Setup AP Active:");
      oled.setCursor(2, 34); oled.println("Solar2Matter-Sat");
      oled.setCursor(2, 48); oled.print("IP: 192.168.4.1");
      oled.display(); return;
    }
    oled.setTextSize(2); oled.setCursor(2 + ox, 16); oled.printf("%3d%%", mData.battPct);
    oled.setTextSize(1); oled.setCursor(62 + ox, 21); oled.printf("(%.1fV)", mData.battVolt);
    oled.setCursor(2 + ox, 37); oled.printf("PV:%4.0fW  LD:%4dW", mData.pvW, mData.loadW);
    oled.fillRect(0, 52, 128, 12, SSD1306_WHITE);
    oled.setTextColor(SSD1306_BLACK); oled.setCursor(3 + ox, 54);
    if ((now / 3000UL) % 4 == 3) oled.printf("%s %ddB", WiFi.localIP().toString().c_str(), WiFi.RSSI());
    else                         oled.printf("R1:%-3s   R2:%-3s", relay1State ? "ON" : "OFF", relay2State ? "ON" : "OFF");
    oled.display();
  }
#endif

#if USE_SAT_LEDS
  Adafruit_NeoPixel* strip1 = nullptr;
  Adafruit_NeoPixel* strip2 = nullptr;

  void initStrips() {
    if (!cfgLedEn || cfgNodeRole == 2 || PIN_STRIP_1 < 0 || PIN_STRIP_2 < 0) return;
    strip1 = new Adafruit_NeoPixel(cfgStrip1Leds, PIN_STRIP_1, NEO_GRB + NEO_KHZ800);
    strip2 = new Adafruit_NeoPixel(cfgStrip2Leds, PIN_STRIP_2, NEO_GRB + NEO_KHZ800);
    if (strip1) { strip1->begin(); strip1->clear(); strip1->show(); }
    if (strip2) { strip2->begin(); strip2->clear(); strip2->show(); }
  }

  void drawStripBar(Adafruit_NeoPixel* st, uint16_t count, float pct,
                    uint8_t r, uint8_t g, uint8_t b, uint8_t bright, bool pulseTip) {
    if (!st || count == 0) return;
    pct = constrain(pct, 0.0f, 100.0f);
    float exact = (pct / 100.0f) * (float)count;
    int full = (int)floor(exact); float frac = exact - (float)full;
    float pScale = pulseTip ? (0.25f + 0.75f * (0.5f + 0.5f * sin((float)(millis() % 1600UL) * (2.0f * PI / 1600.0f)))) : 1.0f;
    st->setBrightness(bright);
    for (uint16_t i = 0; i < count; i++) {
      if ((int)i < full) {
        float sc = (pulseTip && (int)i == full - 1 && frac < 0.15f) ? pScale : 1.0f;
        st->setPixelColor(i, st->Color((uint8_t)(r * sc), (uint8_t)(g * sc), (uint8_t)(b * sc)));
      } else if ((int)i == full && (frac >= 0.05f || (pulseTip && full == 0))) {
        float sc = pulseTip ? pScale : frac;
        st->setPixelColor(i, st->Color((uint8_t)(r * sc), (uint8_t)(g * sc), (uint8_t)(b * sc)));
      } else st->setPixelColor(i, 0);
    }
    st->show();
  }

  void renderSingleStripByMode(Adafruit_NeoPixel* st, uint16_t count, uint8_t mode, uint8_t bright) {
    if (mode == 0) {
      uint8_t r = 0, g = 230, b = 40;
      if (mData.battPct <= mData.minBattPct) { r = 255; g = 0; b = 0; }
      else if (mData.battPct <= 50)          { r = 255; g = 110; b = 0; }
      drawStripBar(st, count, (float)mData.battPct, r, g, b, bright, mData.battNetW > 40.0f && mData.battPct < 100);
    } else if (mode == 1) {
      float maxW = (mData.maxLoadW > 100) ? (float)mData.maxLoadW : 3500.0f;
      float pct  = constrain(((float)mData.loadW / maxW) * 100.0f, 0.0f, 100.0f);
      uint8_t r = 0, g = 170, b = 255;
      if (pct > 75.0f) { r = 255; g = 15; b = 0; } else if (pct > 40.0f) { r = 255; g = 185; b = 0; }
      drawStripBar(st, count, pct, r, g, b, bright, pct >= 90.0f);
    } else {
      float pct = constrain((mData.pvW / (float)cfgMaxSolarW) * 100.0f, 0.0f, 100.0f);
      drawStripBar(st, count, pct, 255, 190, 0, bright, mData.pvW > 50.0f);
    }
  }

  void updateStrips() {
    if (!cfgLedEn || cfgNodeRole == 2 || !strip1 || !strip2) return;
    uint32_t now = millis(); if ((now - lastStripMs) < 100UL) return; lastStripMs = now;
    uint8_t baseBr = (uint8_t)map((int)cfgLedBright, 5, 100, 12, 255);
    bool isNight   = (mData.online && mData.invConnected && mData.pvW < 5.0f && !apMode);
    uint8_t effBr  = (cfgNightDim && isNight) ? max((uint8_t)8, (uint8_t)(baseBr / 4)) : baseBr;
    bool linkOk    = (!apMode && mData.online && (now - mData.lastOkMs) <= FAILSAFE_TIMEOUT_MS && mData.invConnected);
    if (!linkOk) {
      float s = 0.2f + 0.8f * (0.5f + 0.5f * sin((float)(now % 2000UL) * (2.0f * PI / 2000.0f)));
      strip1->setBrightness(effBr); strip1->clear();
      strip1->setPixelColor(0, strip1->Color((uint8_t)(255 * s), (uint8_t)(100 * s), 0));
      strip1->show(); strip2->clear(); strip2->show(); return;
    }
    renderSingleStripByMode(strip1, cfgStrip1Leds, cfgStrip1Mode, effBr);
    renderSingleStripByMode(strip2, cfgStrip2Leds, cfgStrip2Mode, effBr);
  }
#endif
