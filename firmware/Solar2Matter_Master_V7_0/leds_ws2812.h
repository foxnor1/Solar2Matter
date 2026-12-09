#pragma once
/*
 * leds_ws2812.h — Dual WS2812B LED Strips (Battery D1 / Load D2) + Smart Status LED
 * محرك حبلي الليد القابلين للعنونة وليد الحالة الذكي
 */

void initStatusLeds() {
  pinMode(LED_USER_PIN, OUTPUT);
  digitalWrite(LED_USER_PIN, HIGH);
#if USE_EXTERNAL_MATTER_LED
  pinMode(LED_MATTER_PIN, OUTPUT);
  digitalWrite(LED_MATTER_PIN, LOW);
#endif
}

void updateStatusLeds() {
  uint32_t now = millis();
  bool wifiOk   = (!apMode && WiFi.status() == WL_CONNECTED);
  bool matterOk = (matterStarted && Matter.isDeviceCommissioned());

#if USE_EXTERNAL_MATTER_LED
  bool userOn = apMode ? ((now / 150UL) % 2 == 0) : (!wifiOk ? ((now / 600UL) % 2 == 0) : true);
  digitalWrite(LED_USER_PIN, userOn ? LOW : HIGH);
  bool matOn = matterOk ? true : ((now / 500UL) % 2 == 0);
  digitalWrite(LED_MATTER_PIN, matOn ? HIGH : LOW);
#else
  bool userOn = false;
  if (apMode)        userOn = ((now / 150UL) % 2 == 0);
  else if (!wifiOk)  userOn = ((now / 600UL) % 2 == 0);
  else if (!matterOk) {
    uint32_t phase = now % 1600UL;
    userOn = (phase < 120UL) || (phase >= 260UL && phase < 380UL);
  } else             userOn = true;
  digitalWrite(LED_USER_PIN, userOn ? LOW : HIGH);
#endif
}

#if USE_WS2812_STRIPS
  Adafruit_NeoPixel* stripBatt = nullptr;
  Adafruit_NeoPixel* stripLoad = nullptr;
  uint32_t lastStripMs = 0;

  void initAddressableStrips() {
    if (!cfgLedEn) return;
    stripBatt = new Adafruit_NeoPixel(cfgBattLeds, LED_BATT_PIN, NEO_GRB + NEO_KHZ800);
    stripLoad = new Adafruit_NeoPixel(cfgLoadLeds, LED_LOAD_PIN, NEO_GRB + NEO_KHZ800);
    if (stripBatt) { stripBatt->begin(); stripBatt->clear(); stripBatt->show(); }
    if (stripLoad) { stripLoad->begin(); stripLoad->clear(); stripLoad->show(); }
  }

  void renderBarStrip(Adafruit_NeoPixel* strip, uint16_t count, float pct,
                      uint8_t r, uint8_t g, uint8_t b, uint8_t effBright, bool pulseTip) {
    if (!strip || count == 0) return;
    pct = constrain(pct, 0.0f, 100.0f);
    float exactLit = (pct / 100.0f) * (float)count;
    int   fullLit  = (int)floor(exactLit);
    float frac     = exactLit - (float)fullLit;
    float pulseScale = 1.0f;
    if (pulseTip) {
      float s = 0.5f + 0.5f * sin((float)(millis() % 1600UL) * (2.0f * PI / 1600.0f));
      pulseScale = 0.25f + 0.75f * s;
    }
    strip->setBrightness(effBright);
    for (uint16_t i = 0; i < count; i++) {
      if ((int)i < fullLit) {
        bool isLastFull = (pulseTip && (int)i == fullLit - 1 && frac < 0.15f);
        float sc = isLastFull ? pulseScale : 1.0f;
        strip->setPixelColor(i, strip->Color((uint8_t)(r * sc), (uint8_t)(g * sc), (uint8_t)(b * sc)));
      } else if ((int)i == fullLit && (frac >= 0.05f || (pulseTip && fullLit == 0))) {
        float sc = pulseTip ? pulseScale : frac;
        strip->setPixelColor(i, strip->Color((uint8_t)(r * sc), (uint8_t)(g * sc), (uint8_t)(b * sc)));
      } else {
        strip->setPixelColor(i, 0);
      }
    }
    strip->show();
  }

  void updateAddressableStrips() {
    if (!cfgLedEn || !stripBatt || !stripLoad) return;
    uint32_t now = millis();
    if ((now - lastStripMs) < 100UL) return;
    lastStripMs = now;

    uint8_t baseBr = (uint8_t)map((int)cfgLedBright, 5, 100, 12, 255);
    bool isNight   = (inv.invConnected && inv.pvTotalW < 5.0f && !apMode);
    uint8_t effBr  = (cfgLedNightDim && isNight) ? max((uint8_t)8, (uint8_t)(baseBr / 4)) : baseBr;

    if (apMode || !inv.invConnected) {
      float s = 0.2f + 0.8f * (0.5f + 0.5f * sin((float)(now % 2000UL) * (2.0f * PI / 2000.0f)));
      stripBatt->setBrightness(effBr);
      stripBatt->clear();
      stripBatt->setPixelColor(0, stripBatt->Color((uint8_t)(255 * s), (uint8_t)(120 * s), 0));
      stripBatt->show();
      stripLoad->clear(); stripLoad->show();
      return;
    }

    uint8_t br = 0, bg = 230, bb = 40;
    if (inv.battPct <= cfgMinBattPct) { br = 255; bg = 0; bb = 0; }
    else if (inv.battPct <= 50)       { br = 255; bg = 110; bb = 0; }
    bool isCharging = (inv.battNetW > 40.0f && inv.battPct < 100);
    renderBarStrip(stripBatt, cfgBattLeds, (float)inv.battPct, br, bg, bb, effBr, isCharging);

    float maxW = (cfgMaxLoadW > 100) ? (float)cfgMaxLoadW : 3500.0f;
    float loadRatioPct = constrain(((float)inv.outWatt / maxW) * 100.0f, 0.0f, 100.0f);
    uint8_t lr = 0, lg = 170, lb = 255;
    if (loadRatioPct > 75.0f)      { lr = 255; lg = 15; lb = 0; }
    else if (loadRatioPct > 40.0f) { lr = 255; lg = 185; lb = 0; }
    renderBarStrip(stripLoad, cfgLoadLeds, loadRatioPct, lr, lg, lb, effBr, inv.alertHiLoad);
  }
#endif
