#pragma once
/*
 * cse7761.h — Zero-Dependency Chipsea CSE7761 Dual-Channel Energy Meter Driver (38400 8E1)
 * تعريف شريحة قياس الطاقة المزدوجة CSE7761 بدون مكتبات خارجية للوحة Sonoff DUALR3 V1.6
 */

#if USE_CSE7761
// تعريف شريحة القياس المزدوجة Chipsea CSE7761 بدون مكتبات خارجية
// وفق الدليل الرسمي REV 2.1 وإعدادات Sonoff DUALR3-POW V1.6 (38400 8E1 على Serial2)

constexpr uint16_t CSE_DEF_UREF    = 42563;
constexpr uint16_t CSE_DEF_IREF    = 52241;
constexpr uint16_t CSE_DEF_PREF    = 44513;

constexpr uint8_t  CSE_REG_SYSCON    = 0x00;
constexpr uint8_t  CSE_REG_EMUCON    = 0x01;
constexpr uint8_t  CSE_REG_EMUCON2   = 0x13;
constexpr uint8_t  CSE_REG_PULSE1SEL = 0x1D;
constexpr uint8_t  CSE_REG_UFREQ     = 0x23;
constexpr uint8_t  CSE_REG_RMSIA     = 0x24;
constexpr uint8_t  CSE_REG_RMSIB     = 0x25;
constexpr uint8_t  CSE_REG_RMSU      = 0x26;
constexpr uint8_t  CSE_REG_POWERPA   = 0x2C;
constexpr uint8_t  CSE_REG_POWERPB   = 0x2D;
constexpr uint8_t  CSE_REG_SYSSTATUS = 0x43;
constexpr uint8_t  CSE_REG_COEFFCHK  = 0x6F;
constexpr uint8_t  CSE_REG_RMSIAC    = 0x70;
constexpr uint8_t  CSE_SPECIAL_CMD   = 0xEA;

enum CseCoeffIdx : uint8_t {
  C_RMS_IAC = 0, C_RMS_IBC, C_RMS_UC, C_POWER_PAC, C_POWER_PBC, C_POWER_SC, C_ENERGY_AC, C_ENERGY_BC
};

uint16_t cseCoeff[8]   = {0};
uint32_t lastCsePollMs = 0;

void cseWrite(uint8_t reg, uint16_t data) {
  uint8_t buf[5];
  buf[0] = 0xA5;
  buf[1] = reg;
  size_t len = 2;
  if (data) {
    if (data <= 0xFF) {
      buf[2] = (uint8_t)(data & 0xFF);
      len = 3;
    } else {
      buf[2] = (uint8_t)((data >> 8) & 0xFF);
      buf[3] = (uint8_t)(data & 0xFF);
      len = 4;
    }
    uint8_t crc = 0;
    for (size_t i = 0; i < len; i++) crc += buf[i];
    buf[len++] = (uint8_t)(~crc);
  }
  Serial2.write(buf, len);
  Serial2.flush();
}

bool cseReadOnce(uint8_t reg, uint8_t size, uint32_t& outVal) {
  while (Serial2.available()) Serial2.read();
  cseWrite(reg, 0);

  uint8_t buf[8] = {0};
  uint8_t need = size + 1;
  uint8_t got  = 0;
  uint32_t t0  = millis();
  while (got < need && (millis() - t0) < 35UL) {
    if (Serial2.available()) {
      buf[got++] = (uint8_t)Serial2.read();
    }
  }
  if (got != need) return false;

  uint32_t res = 0;
  uint8_t crc  = (uint8_t)(0xA5 + reg);
  for (uint8_t i = 0; i < size; i++) {
    res = (res << 8) | buf[i];
    crc += buf[i];
  }
  crc = (uint8_t)(~crc);
  if (crc != buf[size]) return false;

  outVal = res;
  return true;
}

uint32_t cseRead(uint8_t reg, uint8_t size, bool* okOut = nullptr) {
  uint32_t val = 0;
  for (uint8_t tries = 0; tries < 3; tries++) {
    if (cseReadOnce(reg, size, val)) {
      if (okOut) *okOut = true;
      return val;
    }
    delay(2);
  }
  if (okOut) *okOut = false;
  return 0;
}

bool initCse7761() {
  Serial2.begin(38400, SERIAL_8E1, PIN_CSE_RX, PIN_CSE_TX);
  delay(20);

  cseWrite(CSE_SPECIAL_CMD, 0x96); // Software Reset
  delay(20);

  bool ok = false;
  uint32_t syscon = cseRead(CSE_REG_SYSCON, 2, &ok);
  if (!ok || syscon != 0x0A04) {
    Serial.printf("[CSE7761] Not detected (syscon=0x%04X, ok=%d)\n", (unsigned)syscon, ok ? 1 : 0);
    meter.ready = false;
    return false;
  }

  uint16_t calcChk = 0xFFFF;
  for (uint8_t i = 0; i < 8; i++) {
    cseCoeff[i] = (uint16_t)cseRead(CSE_REG_RMSIAC + i, 2);
    calcChk += cseCoeff[i];
  }
  calcChk = (uint16_t)(~calcChk);
  uint16_t chipChk = (uint16_t)cseRead(CSE_REG_COEFFCHK, 2);

  if (calcChk != chipChk || calcChk == 0) {
    Serial.println("[CSE7761] Using DUALR3 default calibration coefficients");
    cseCoeff[C_RMS_IAC]   = CSE_DEF_IREF;
    cseCoeff[C_RMS_IBC]   = CSE_DEF_IREF;
    cseCoeff[C_RMS_UC]    = CSE_DEF_UREF;
    cseCoeff[C_POWER_PAC] = CSE_DEF_PREF;
    cseCoeff[C_POWER_PBC] = CSE_DEF_PREF;
  }
  if (cseCoeff[C_RMS_IBC] == 0)   cseCoeff[C_RMS_IBC]   = cseCoeff[C_RMS_IAC];
  if (cseCoeff[C_POWER_PBC] == 0) cseCoeff[C_POWER_PBC] = cseCoeff[C_POWER_PAC];

  cseWrite(CSE_SPECIAL_CMD, 0xE5); // Enable write
  delay(5);
  uint8_t st = (uint8_t)cseRead(CSE_REG_SYSSTATUS, 1);
  if (!(st & 0x10)) {
    Serial.println("[CSE7761] Write-enable failed");
    meter.ready = false;
    return false;
  }

  // تفعيل القناتين A و B (PGA=16x للتيار، 1x للفولت)، UART non-clear، وكشف عبور الصفر والتردد
  cseWrite(CSE_REG_SYSCON    | 0x80, 0xFF04);
  cseWrite(CSE_REG_EMUCON    | 0x80, 0x1183);
  cseWrite(CSE_REG_EMUCON2   | 0x80, 0x0FE5); // EPB_CB=1, EPA_CB=1, DUPSEL=11, CHS_IB=1, PfactorEN=1, WaveEN=1, ZxEN=1
  cseWrite(CSE_REG_PULSE1SEL | 0x80, 0x3290); // Pulse2 -> Voltage Zero-Cross on GPIO4
  cseWrite(CSE_SPECIAL_CMD, 0xDC);            // Close write

  meter.ready = true;
  Serial.printf("[CSE7761] Ready! Coeff U=%u IA=%u IB=%u PA=%u PB=%u\n",
                cseCoeff[C_RMS_UC], cseCoeff[C_RMS_IAC], cseCoeff[C_RMS_IBC],
                cseCoeff[C_POWER_PAC], cseCoeff[C_POWER_PBC]);
  return true;
}

void pollCse7761() {
  uint32_t now = millis();
  if (!meter.ready) {
    if ((now - lastCsePollMs) >= 10000UL) {
      lastCsePollMs = now;
      initCse7761();
    }
    return;
  }
  if ((now - lastCsePollMs) < 1000UL) return;
  lastCsePollMs = now;

  bool okU = false;
  uint32_t rawU = cseRead(CSE_REG_RMSU, 3, &okU);
  if (!okU) return;
  if (rawU >= 0x800000UL) rawU = 0;

  uint32_t rawF  = cseRead(CSE_REG_UFREQ, 2);
  uint32_t rawIA = cseRead(CSE_REG_RMSIA, 3);
  uint32_t rawPA = cseRead(CSE_REG_POWERPA, 4);
  uint32_t rawIB = cseRead(CSE_REG_RMSIB, 3);
  uint32_t rawPB = cseRead(CSE_REG_POWERPB, 4);

  if (rawIA >= 0x800000UL || rawIA < 1600UL) rawIA = 0; // عتبة لا-حمل ~10mA
  if (rawIB >= 0x800000UL || rawIB < 1600UL) rawIB = 0;

  double uCoeff  = (double)cseCoeff[C_RMS_UC];
  double iaCoeff = (double)cseCoeff[C_RMS_IAC];
  double ibCoeff = (double)cseCoeff[C_RMS_IBC];
  double paCoeff = (double)cseCoeff[C_POWER_PAC];
  double pbCoeff = (double)cseCoeff[C_POWER_PBC];

  meter.volt = (float)(((double)rawU * uCoeff / (double)(0x400000UL * 100UL)) * cfgCalV);
  if (meter.volt < 5.0f) meter.volt = 0.0f;

  meter.freq = (rawF > 4000UL && rawF < 15000UL) ? (3579545.0f / 8.0f / (float)rawF) : 0.0f;

  meter.i1 = (float)(((double)rawIA * iaCoeff / (double)(0x800000UL * 1000UL)) * cfgCalI1);
  meter.i2 = (float)(((double)rawIB * ibCoeff / (double)(0x800000UL * 1000UL)) * cfgCalI2);

  int32_t pA = (rawIA == 0) ? 0 : (int32_t)rawPA;
  int32_t pB = (rawIB == 0) ? 0 : (int32_t)rawPB;
  meter.w1 = (float)(fabs((double)pA * paCoeff / (double)0x80000000UL) * cfgCalV * cfgCalI1);
  meter.w2 = (float)(fabs((double)pB * pbCoeff / (double)0x80000000UL) * cfgCalV * cfgCalI2);

  if (meter.w1 < 1.0f) meter.w1 = 0.0f;
  if (meter.w2 < 1.0f) meter.w2 = 0.0f;
  meter.lastMs = now;

  // إشعار فوري للماستر إذا تغيّر الحمل بأكثر من 20 واط
  if (fabs(meter.w1 - lastReportedW1) >= 20.0f || fabs(meter.w2 - lastReportedW2) >= 20.0f) {
    urgentReportNeeded = true;
  }
}
#endif
