#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <Matter.h>
#include <WebSocketsClient.h>
#include <ArduinoJson.h>
#include <math.h>

// غيّر القيمة إلى 0 فقط إذا لم يدعم إصدار مكتبة Matter لديك MatterLightSensor
#define USE_LUX_SENSORS 1

// ===== أطراف السيريال على لوحة XIAO ESP32-C6 =====
constexpr int      INV_TX_PIN         = 16;       // D6 (GPIO16) -> MAX3232 RXD
constexpr int      INV_RX_PIN         = 17;       // D7 (GPIO17) -> MAX3232 TXD
constexpr int      BTN_BOOT_PIN       = 9;        // زر BOOT (الضغط 5 ثوانٍ يفتح نقطة الوصول)

// ===== ثوابت الاستقرار ومراقب الاتصال (Watchdog) =====
constexpr uint32_t AP_RETRY_REBOOT_MS = 180000UL; // 3 دقائق قبل إعادة محاولة الاتصال بالراوتر
constexpr uint32_t INV_OFF_TIMEOUT_MS = 8000UL;   // مهلة استقرار قبل إعلان انقطاع الإنفرتر
constexpr uint32_t WARN_HOLD_MS       = 15000UL;  // مهلة بقاء التنبيهات لمنع الرمشة
constexpr uint32_t WS_RECONNECT_MS    = 90000UL;  // إعادة ربط WS بعد 90 ثانية صمت
constexpr uint32_t WS_REBOOT_MS       = 360000UL; // إعادة إقلاع وقائية لـ WS بعد 6 دقائق صمت
constexpr uint32_t WIFI_REBOOT_MS     = 300000UL; // إعادة إقلاع إذا انقطع الواي فاي 5 دقائق
constexpr uint32_t HIST_INTERVAL_MS   = 10000UL;  // عينة كل 10 ثوانٍ للرسوم البيانية
constexpr uint8_t  HIST_LEN           = 30;       // آخر 30 عينة (5 دقائق)

// ===== أجهزة Matter الثمانية (eWeLink) =====
#if USE_LUX_SENSORS
MatterLightSensor       lux1;
MatterLightSensor       lux2;
#else
MatterTemperatureSensor lux1;
MatterTemperatureSensor lux2;
#endif
MatterTemperatureSensor temp1;
MatterTemperatureSensor temp2;
MatterHumiditySensor    hum1;
MatterHumiditySensor    hum2;
MatterOnOffPlugin       sw1;
MatterOnOffPlugin       sw2;

HardwareSerial   InvSerial(1);
WebSocketsClient webSocket;
WebServer        server(80);
DNSServer        dnsServer;
Preferences      prefs;

// ===== الإعدادات المحفوظة في الذاكرة الداخلية (NVS) =====
String   cfgLang       = "ar";            // "ar" أو "en"
String   cfgSource     = "ws";            // "ws" (Solar2MQTT) أو "serial" (مباشر PI30)
uint16_t cfgPollMs     = 1000;            // فترة الاستعلام في وضع السيريال المباشر
String   cfgSsid       = "";
String   cfgPass       = "";
String   cfgSsid2      = "";
String   cfgPass2      = "";
String   cfgSolarHost  = "192.168.10.4";
uint16_t cfgSolarPort  = 80;
String   cfgSolarPath  = "/ws-status";
String   cfgHostName   = "solar2matter";
int      cfgMinBattPct = 25;
int      cfgMaxInvTemp = 65;
int      cfgMaxLoadW   = 3500;
bool     cfgUseEma     = true;

// ===== المتغيرات الـ 18 القابلة للربط بحساسات Matter =====
enum MetricId : uint8_t {
  M_PV_W = 0,
  M_LOAD_W,
  M_BATT_NET_W,
  M_BATT_ABS_W,
  M_SOLAR_COV,
  M_LOAD_PCT,
  M_BATT_PCT,
  M_BATT_V,
  M_CHG_A,
  M_DIS_A,
  M_GRID_V,
  M_OUT_V,
  M_PV1_V,
  M_PV1_W,
  M_INV_T,
  M_ESP_T,
  M_GRID_ON,
  M_BATT_MODE,
  M_COUNT
};

static const char* METRIC_KEYS[M_COUNT] = {
  "pv_w", "load_w", "batt_net_w", "batt_abs_w", "solar_cov",
  "load_pct", "batt_pct", "batt_v", "chg_a", "dis_a",
  "grid_v", "out_v", "pv1_v", "pv1_w", "inv_t",
  "esp_t", "grid_on", "batt_mode"
};

String routeTarget[M_COUNT];

bool     apMode        = false;
bool     matterStarted = false;
uint32_t apStartMs     = 0;

// ===== بيانات الإنفرتر الحية والمشتقة =====
struct InverterData {
  bool     wsConnected  = false;
  bool     invConnected = false;
  bool     emaInit      = false;
  uint32_t lastInvOkMs  = 0;
  uint32_t lastMsgMs    = 0;

  String   protocol     = "-";
  String   model        = "-";
  String   mode         = "Unknown";
  String   deviceStatus = "-";

  String   faultCode    = "";
  String   warningCode  = "";
  uint32_t lastFaultMs  = 0;
  uint32_t lastWarnMs   = 0;

  bool     alertLowBatt = false;
  bool     alertHiTemp  = false;
  bool     alertHiLoad  = false;

  float    battVolt     = 0.0f;
  int      battPct      = 0;
  float    battChgA     = 0.0f;
  float    battDisA     = 0.0f;
  float    maxChgA      = 0.0f;
  float    battNetW     = 0.0f;
  float    solarCovPct  = 0.0f;

  float    gridVolt     = 0.0f;
  float    gridFreq     = 0.0f;

  float    outVolt      = 0.0f;
  float    outFreq      = 0.0f;
  float    outWattF     = 0.0f;
  int      outWatt      = 0;
  int      outVA        = 0;
  int      outPct       = 0;

  float    pvTotalW     = 0.0f;
  float    pv1V = 0.0f, pv1A = 0.0f, pv1W = 0.0f;
  float    pv2V = 0.0f, pv2A = 0.0f, pv2W = 0.0f;

  float    invTemp      = -99.0f;
  float    espTemp      = -99.0f;
  float    dsTemp0      = -99.0f;
  float    dsTemp1      = -99.0f;
} inv;

// ===== حالة محرك السيريال المباشر (غير حاجز Non-Blocking) =====
enum SerialState : uint8_t { SER_IDLE = 0, SER_WAIT_RESP };
SerialState serState      = SER_IDLE;
uint8_t     serCmdIdx     = 0; // 0: QMOD, 1: QPIGS, 2: QPIWS
char        serBuf[256];
size_t      serPos        = 0;
uint32_t    serCmdSentMs  = 0;
uint32_t    serNextPollMs = 0;

// ===== ذاكرة الرسوم البيانية الخفيفة (Sparklines) =====
uint16_t histBp[HIST_LEN];
uint16_t histLw[HIST_LEN];
uint16_t histPv[HIST_LEN];
uint8_t  histIdx    = 0;
uint8_t  histCount  = 0;
uint32_t lastHistMs = 0;

// ===== متغيرات Matter ومراقبة الاتصال =====
double   lastLux1 = -1.0, lastLux2 = -1.0;
double   lastTemp1 = -999.0, lastTemp2 = -999.0;
double   lastHum1 = -1.0, lastHum2 = -1.0;
int      lastSw1 = -1, lastSw2 = -1;
uint32_t lastMatterMs     = 0;
uint32_t lastSwSyncMs     = 0;
uint32_t lastWifiOkMs     = 0;
uint32_t lastWsActivityMs = 0;
uint32_t lastWsKickMs     = 0;

bool     pendingReboot = false;
uint32_t rebootAtMs    = 0;

// ===== دوال مساعدة وفلتر التنعيم =====
float getF(JsonObjectConst obj, const char* k1, const char* k2 = nullptr, float defVal = 0.0f) {
  if (!obj.isNull()) {
    if (!obj[k1].isNull()) return obj[k1].as<float>();
    if (k2 && !obj[k2].isNull()) return obj[k2].as<float>();
  }
  return defVal;
}

String getS(JsonObjectConst obj, const char* k1, const char* defVal = "") {
  if (!obj.isNull() && !obj[k1].isNull()) return obj[k1].as<String>();
  return String(defVal);
}

float smoothVal(float prev, float raw, bool initialized, float alpha, float jumpThreshold) {
  if (!cfgUseEma || !initialized || fabs(raw - prev) >= jumpThreshold) {
    return raw;
  }
  return prev + alpha * (raw - prev);
}

bool isValidAlertText(const String& s) {
  String t = s;
  t.trim();
  if (t.isEmpty()) return false;
  String low = t;
  low.toLowerCase();
  return !(low == "0" || low == "none" || low == "null" || low == "no warning" || low == "no fault" || low == "ok");
}

void updateActiveAlerts() {
  uint32_t now = millis();
  if (!inv.faultCode.isEmpty() && (now - inv.lastFaultMs > WARN_HOLD_MS)) {
    inv.faultCode = "";
  }
  if (!inv.warningCode.isEmpty() && (now - inv.lastWarnMs > WARN_HOLD_MS)) {
    inv.warningCode = "";
  }
  inv.alertLowBatt = (inv.invConnected && cfgMinBattPct > 0 && inv.battPct > 0 && inv.battPct <= cfgMinBattPct);
  inv.alertHiTemp  = (inv.invConnected && cfgMaxInvTemp > 0 && inv.invTemp > -50.0f && inv.invTemp >= cfgMaxInvTemp);
  inv.alertHiLoad  = (inv.invConnected && cfgMaxLoadW > 0 && inv.outWatt >= cfgMaxLoadW);
}

bool hasGridPowerNow() {
  if (inv.gridVolt > 100.0f) return true;
  String m = inv.mode;
  m.toLowerCase();
  m.trim();
  return (m.indexOf("line") >= 0 || m.indexOf("grid") >= 0);
}

bool isBatteryModeNow() {
  String m = inv.mode;
  m.toLowerCase();
  m.trim();
  return (m.indexOf("batt") >= 0 || m == "b");
}

float getMetricValue(MetricId id) {
  switch (id) {
    case M_PV_W:       return inv.pvTotalW;
    case M_LOAD_W:     return (float)inv.outWatt;
    case M_BATT_NET_W: return inv.battNetW;
    case M_BATT_ABS_W: return fabs(inv.battNetW);
    case M_SOLAR_COV:  return inv.solarCovPct;
    case M_LOAD_PCT:   return (float)inv.outPct;
    case M_BATT_PCT:   return (float)inv.battPct;
    case M_BATT_V:     return inv.battVolt;
    case M_CHG_A:      return inv.battChgA;
    case M_DIS_A:      return inv.battDisA;
    case M_GRID_V:     return inv.gridVolt;
    case M_OUT_V:      return inv.outVolt;
    case M_PV1_V:      return inv.pv1V;
    case M_PV1_W:      return inv.pv1W;
    case M_INV_T:      return inv.invTemp;
    case M_ESP_T:      return inv.espTemp;
    case M_GRID_ON:    return hasGridPowerNow() ? 1.0f : 0.0f;
    case M_BATT_MODE:  return isBatteryModeNow() ? 1.0f : 0.0f;
    default:           return 0.0f;
  }
}

void setDefaultRoutes() {
  for (int i = 0; i < M_COUNT; i++) routeTarget[i] = "none";
  routeTarget[M_PV_W]      = "lux1";
  routeTarget[M_LOAD_W]    = "lux2";
  routeTarget[M_BATT_V]    = "temp1";
  routeTarget[M_GRID_V]    = "temp2";
  routeTarget[M_BATT_PCT]  = "hum1";
  routeTarget[M_SOLAR_COV] = "hum2";
  routeTarget[M_GRID_ON]   = "sw1";
  routeTarget[M_BATT_MODE] = "sw2";
}

// ===== إدارة الإعدادات والربط (NVS) =====
void loadSettings() {
  setDefaultRoutes();

  prefs.begin("s2m_cfg", true);
  cfgLang       = prefs.getString("lang", "ar");
  cfgSource     = prefs.getString("src", "ws");
  cfgPollMs     = prefs.getUShort("poll", 1000);
  cfgSsid       = prefs.getString("ssid", "");
  cfgPass       = prefs.getString("pass", "");
  cfgSsid2      = prefs.getString("ssid2", "");
  cfgPass2      = prefs.getString("pass2", "");
  cfgSolarHost  = prefs.getString("host", "192.168.10.4");
  cfgSolarPort  = prefs.getUShort("port", 80);
  cfgSolarPath  = prefs.getString("path", "/ws-status");
  cfgHostName   = prefs.getString("mdns", "solar2matter");
  cfgMinBattPct = prefs.getInt("minbp", 25);
  cfgMaxInvTemp = prefs.getInt("maxit", 65);
  cfgMaxLoadW   = prefs.getInt("maxlw", 3500);
  cfgUseEma     = prefs.getBool("ema", true);
  prefs.end();

  prefs.begin("s2m_map", true);
  for (int i = 0; i < M_COUNT; i++) {
    String val = prefs.getString(METRIC_KEYS[i], routeTarget[i]);
    val.trim();
    if (!val.isEmpty()) routeTarget[i] = val;
  }
  prefs.end();

  if (cfgLang != "en") cfgLang = "ar";
  if (cfgSource != "serial") cfgSource = "ws";
  cfgPollMs = constrain((int)cfgPollMs, 300, 5000);
  cfgSsid.trim(); cfgSsid2.trim();
  cfgSolarHost.trim(); cfgSolarPath.trim(); cfgHostName.trim();
  if (cfgSolarHost.isEmpty()) cfgSolarHost = "192.168.10.4";
  if (cfgSolarPort == 0) cfgSolarPort = 80;
  if (cfgSolarPath.isEmpty()) cfgSolarPath = "/ws-status";
  if (!cfgSolarPath.startsWith("/")) cfgSolarPath = "/" + cfgSolarPath;
  if (cfgHostName.isEmpty()) cfgHostName = "solar2matter";
}

void saveSettings() {
  prefs.begin("s2m_cfg", false);
  prefs.putString("lang", cfgLang);
  prefs.putString("src", cfgSource);
  prefs.putUShort("poll", cfgPollMs);
  prefs.putString("ssid", cfgSsid);
  prefs.putString("pass", cfgPass);
  prefs.putString("ssid2", cfgSsid2);
  prefs.putString("pass2", cfgPass2);
  prefs.putString("host", cfgSolarHost);
  prefs.putUShort("port", cfgSolarPort);
  prefs.putString("path", cfgSolarPath);
  prefs.putString("mdns", cfgHostName);
  prefs.putInt("minbp", cfgMinBattPct);
  prefs.putInt("maxit", cfgMaxInvTemp);
  prefs.putInt("maxlw", cfgMaxLoadW);
  prefs.putBool("ema", cfgUseEma);
  prefs.end();
}

void saveLangOnly() {
  prefs.begin("s2m_cfg", false);
  prefs.putString("lang", cfgLang);
  prefs.end();
}

void saveRoutes() {
  prefs.begin("s2m_map", false);
  for (int i = 0; i < M_COUNT; i++) {
    prefs.putString(METRIC_KEYS[i], routeTarget[i]);
  }
  prefs.end();
}

void clearWifiSettings() {
  prefs.begin("s2m_cfg", false);
  prefs.putString("ssid", "");
  prefs.putString("pass", "");
  prefs.putString("ssid2", "");
  prefs.putString("pass2", "");
  prefs.end();
}

// ===== استقرار حالة الاتصال ومراقب الصحة =====
void updateInverterConnectionState() {
  uint32_t now = millis();
  if (cfgSource == "ws" && !inv.wsConnected) {
    inv.invConnected = false;
    return;
  }
  if (inv.lastInvOkMs > 0 && (now - inv.lastInvOkMs) < INV_OFF_TIMEOUT_MS) {
    inv.invConnected = true;
  } else {
    inv.invConnected = false;
  }
}

void checkConnectivityWatchdog() {
  uint32_t now = millis();
  if (WiFi.status() == WL_CONNECTED) {
    lastWifiOkMs = now;
  } else if ((now - lastWifiOkMs) >= WIFI_REBOOT_MS) {
    Serial.println("[WDT] WiFi lost > 5 min -> Restarting...");
    ESP.restart();
  }

  if (cfgSource == "ws") {
    uint32_t silentMs = now - lastWsActivityMs;
    if (silentMs >= WS_REBOOT_MS) {
      Serial.println("[WDT] No Solar2MQTT data > 6 min -> Restarting...");
      ESP.restart();
    } else if (silentMs >= WS_RECONNECT_MS && (now - lastWsKickMs) >= 30000UL) {
      Serial.println("[WDT] WS stale > 90s -> Reconnecting...");
      lastWsKickMs = now;
      webSocket.disconnect();
      webSocket.begin(cfgSolarHost.c_str(), cfgSolarPort, cfgSolarPath.c_str());
    }
  }
}

void sampleHistory() {
  uint32_t now = millis();
  if (inv.lastMsgMs == 0) return;
  if (cfgSource == "ws" && !inv.wsConnected) return;
  if (histCount > 0 && (now - lastHistMs) < HIST_INTERVAL_MS) return;

  lastHistMs = now;
  histBp[histIdx] = (uint16_t)constrain(inv.battPct, 0, 100);
  histLw[histIdx] = (uint16_t)constrain(inv.outWatt, 0, 20000);
  histPv[histIdx] = (uint16_t)constrain((int)round(inv.pvTotalW), 0, 20000);

  histIdx = (histIdx + 1) % HIST_LEN;
  if (histCount < HIST_LEN) histCount++;
}

// ===== توجيه القيم إلى حساسات Matter =====
void syncMatter(bool forceTick = false) {
  if (!matterStarted) return;

  uint32_t now = millis();
  if (!forceTick && (now - lastMatterMs < 1500UL)) return;
  lastMatterMs = now;

  bool hasLux1 = false, hasLux2 = false;
  bool hasT1 = false, hasT2 = false;
  bool hasH1 = false, hasH2 = false;
  bool hasS1 = false, hasS2 = false;

  double vLux1 = 0.0, vLux2 = 0.0;
  double vT1 = 0.0, vT2 = 0.0;
  double vH1 = 0.0, vH2 = 0.0;
  int    vS1 = 0, vS2 = 0;

  for (int i = 0; i < M_COUNT; i++) {
    const String& tgt = routeTarget[i];
    if (tgt == "none") continue;
    float raw = getMetricValue((MetricId)i);

    if (tgt == "lux1") {
      vLux1 = constrain((double)raw, 0.0, 60000.0); hasLux1 = true;
    } else if (tgt == "lux2") {
      vLux2 = constrain((double)raw, 0.0, 60000.0); hasLux2 = true;
    } else if (tgt == "temp1") {
      if (raw > -50.0f) { vT1 = constrain((double)raw, -50.0, 320.0); hasT1 = true; }
    } else if (tgt == "temp2") {
      if (raw > -50.0f) { vT2 = constrain((double)raw, -50.0, 320.0); hasT2 = true; }
    } else if (tgt == "hum1") {
      vH1 = constrain((double)raw, 0.0, 100.0); hasH1 = true;
    } else if (tgt == "hum2") {
      vH2 = constrain((double)raw, 0.0, 100.0); hasH2 = true;
    } else if (tgt == "sw1") {
      vS1 = (raw >= 0.5f) ? 1 : 0; hasS1 = true;
    } else if (tgt == "sw2") {
      vS2 = (raw >= 0.5f) ? 1 : 0; hasS2 = true;
    }
  }

#if USE_LUX_SENSORS
  if (hasLux1 && (lastLux1 < 0.0 || fabs(vLux1 - lastLux1) >= 2.0)) { lux1.setIlluminance(vLux1); lastLux1 = vLux1; }
  if (hasLux2 && (lastLux2 < 0.0 || fabs(vLux2 - lastLux2) >= 2.0)) { lux2.setIlluminance(vLux2); lastLux2 = vLux2; }
#else
  double kw1 = constrain(vLux1 / 1000.0, 0.0, 320.0);
  double kw2 = constrain(vLux2 / 1000.0, 0.0, 320.0);
  if (hasLux1 && (lastLux1 < 0.0 || fabs(kw1 - lastLux1) >= 0.02)) { lux1.setTemperature(kw1); lastLux1 = kw1; }
  if (hasLux2 && (lastLux2 < 0.0 || fabs(kw2 - lastLux2) >= 0.02)) { lux2.setTemperature(kw2); lastLux2 = kw2; }
#endif

  if (hasT1 && (lastTemp1 < -100.0 || fabs(vT1 - lastTemp1) >= 0.1)) { temp1.setTemperature(vT1); lastTemp1 = vT1; }
  if (hasT2 && (lastTemp2 < -100.0 || fabs(vT2 - lastTemp2) >= 0.1)) { temp2.setTemperature(vT2); lastTemp2 = vT2; }
  if (hasH1 && (lastHum1 < 0.0 || fabs(vH1 - lastHum1) >= 0.5)) { hum1.setHumidity(vH1); lastHum1 = vH1; }
  if (hasH2 && (lastHum2 < 0.0 || fabs(vH2 - lastHum2) >= 0.5)) { hum2.setHumidity(vH2); lastHum2 = vH2; }

  bool periodicSw = (now - lastSwSyncMs) >= 15000UL;
  if (hasS1 && (vS1 != lastSw1 || periodicSw)) { sw1.setOnOff(vS1 == 1); lastSw1 = vS1; }
  if (hasS2 && (vS2 != lastSw2 || periodicSw)) { sw2.setOnOff(vS2 == 1); lastSw2 = vS2; }
  if (periodicSw) lastSwSyncMs = now;
}

// =========================================================================
// ===== محرك السيريال المباشر (Voltronic PI30 / CRC16-XMODEM) =============
// =========================================================================
uint16_t calcVoltronicCRC(const uint8_t* data, size_t len) {
  uint16_t crc = 0;
  for (size_t i = 0; i < len; i++) {
    crc ^= ((uint16_t)data[i] << 8);
    for (uint8_t b = 0; b < 8; b++) {
      if (crc & 0x8000) crc = (crc << 1) ^ 0x1021;
      else crc <<= 1;
    }
  }
  uint8_t hi = (crc >> 8) & 0xFF;
  uint8_t lo = crc & 0xFF;
  if (hi == 0x28 || hi == 0x0D || hi == 0x0A) hi++;
  if (lo == 0x28 || lo == 0x0D || lo == 0x0A) lo++;
  return ((uint16_t)hi << 8) | lo;
}

void sendVoltronicCmd(const char* cmd) {
  while (InvSerial.available()) InvSerial.read();
  size_t len = strlen(cmd);
  uint16_t crc = calcVoltronicCRC((const uint8_t*)cmd, len);
  InvSerial.write((const uint8_t*)cmd, len);
  InvSerial.write((uint8_t)(crc >> 8));
  InvSerial.write((uint8_t)(crc & 0xFF));
  InvSerial.write((uint8_t)'\r');
  InvSerial.flush();
}

void parseSerialQMOD(const char* s) {
  if (!s || !s[0]) return;
  switch (s[0]) {
    case 'P': inv.mode = "Power On"; break;
    case 'S': inv.mode = "Standby"; break;
    case 'L': inv.mode = "Line"; break;
    case 'B': inv.mode = "Battery"; break;
    case 'F': inv.mode = "Fault"; break;
    case 'H': inv.mode = "Power Saving"; break;
    case 'C': inv.mode = "Charge"; break;
    case 'Y': inv.mode = "Bypass"; break;
    default:  inv.mode = String(s[0]); break;
  }
}

void parseSerialQPIGS(char* s) {
  char* f[24];
  int n = 0;
  char* tok = strtok(s, " ");
  while (tok && n < 24) {
    f[n++] = tok;
    tok = strtok(nullptr, " ");
  }
  if (n < 16) return;

  inv.gridVolt = atof(f[0]);
  inv.gridFreq = atof(f[1]);
  inv.outVolt  = atof(f[2]);
  inv.outFreq  = atof(f[3]);
  inv.outVA    = atoi(f[4]);

  float rawOutW = atof(f[5]);
  inv.outWattF  = smoothVal(inv.outWattF, rawOutW, inv.emaInit, 0.40f, 250.0f);
  inv.outWatt   = (int)round(inv.outWattF);
  inv.outPct    = atoi(f[6]);

  float rawBattV = atof(f[8]);
  inv.battVolt   = smoothVal(inv.battVolt, rawBattV, inv.emaInit, 0.35f, 1.5f);
  inv.battChgA   = atof(f[9]);
  inv.battPct    = atoi(f[10]);
  inv.invTemp    = atof(f[11]);

  inv.pv1A     = atof(f[12]);
  inv.pv1V     = atof(f[13]);
  inv.battDisA = atof(f[15]);
  if (n > 16) inv.deviceStatus = String(f[16]);

  float rawPvW = (n > 19) ? atof(f[19]) : (inv.pv1V * inv.pv1A);
  inv.pv1W     = rawPvW;
  inv.pvTotalW = smoothVal(inv.pvTotalW, rawPvW, inv.emaInit, 0.40f, 250.0f);

  inv.battNetW = inv.battVolt * (inv.battChgA - inv.battDisA);
  if (inv.outWatt > 5) {
    inv.solarCovPct = constrain((inv.pvTotalW / (float)inv.outWatt) * 100.0f, 0.0f, 100.0f);
  } else {
    inv.solarCovPct = (inv.pvTotalW > 10.0f) ? 100.0f : 0.0f;
  }

  inv.espTemp = temperatureRead();
  inv.emaInit = true;
}

void parseSerialQPIWS(const char* bits) {
  static const struct { uint8_t idx; const char* txt; } MAP[] = {
    {1, "Inverter fault"}, {2, "Bus over"}, {5, "Line fail"},
    {7, "Inv V low"}, {9, "Over temp"}, {10, "Fan locked"},
    {11, "Batt high"}, {12, "Batt low"}, {14, "Batt under"},
    {16, "Overload"}, {25, "PV loss"}
  };
  size_t len = strlen(bits);
  String active = "";
  for (size_t i = 0; i < sizeof(MAP) / sizeof(MAP[0]); i++) {
    if (MAP[i].idx < len && bits[MAP[i].idx] == '1') {
      if (!active.isEmpty()) active += "; ";
      active += MAP[i].txt;
    }
  }
  if (!active.isEmpty()) {
    inv.warningCode = active;
    inv.lastWarnMs  = millis();
  }
}

void handleSerialResponse(char* buf, size_t len) {
  if (len < 4 || buf[0] != '(') return;
  uint16_t expected = calcVoltronicCRC((const uint8_t*)buf, len - 2);
  uint16_t got      = ((uint16_t)(uint8_t)buf[len - 2] << 8) | (uint8_t)buf[len - 1];
  if (expected != got) return;

  buf[len - 2] = '\0';
  char* payload = buf + 1;
  if (strncmp(payload, "NAK", 3) == 0) return;

  uint32_t now    = millis();
  inv.lastMsgMs   = now;
  inv.lastInvOkMs = now;
  inv.invConnected = true;

  if (serCmdIdx == 0)      parseSerialQMOD(payload);
  else if (serCmdIdx == 1) parseSerialQPIGS(payload);
  else if (serCmdIdx == 2) parseSerialQPIWS(payload);

  updateActiveAlerts();
  sampleHistory();
  syncMatter(false);
}

void pollSerialInverter() {
  uint32_t now = millis();
  if (serState == SER_WAIT_RESP) {
    while (InvSerial.available()) {
      char c = (char)InvSerial.read();
      if (c == '\r') {
        handleSerialResponse(serBuf, serPos);
        serPos        = 0;
        serState      = SER_IDLE;
        serCmdIdx     = (serCmdIdx + 1) % 3;
        serNextPollMs = now + cfgPollMs;
        return;
      }
      if (serPos < sizeof(serBuf) - 1) {
        serBuf[serPos++] = c;
      }
    }
    if ((now - serCmdSentMs) >= 1200UL) {
      serPos        = 0;
      serState      = SER_IDLE;
      serCmdIdx     = (serCmdIdx + 1) % 3;
      serNextPollMs = now + cfgPollMs;
    }
  } else {
    if ((int32_t)(now - serNextPollMs) >= 0) {
      static const char* CMDS[3] = { "QMOD", "QPIGS", "QPIWS" };
      serPos       = 0;
      serCmdSentMs = now;
      serState     = SER_WAIT_RESP;
      sendVoltronicCmd(CMDS[serCmdIdx]);
    }
  }
}

// =========================================================================
// ===== محرك Solar2MQTT WebSocket =========================================
// =========================================================================
void parseStatusJson(uint8_t* payload, size_t length) {
  JsonDocument filter;
  filter["inverterConnected"] = true;
  filter["protocol"]          = true;
  filter["LiveData"]          = true;
  filter["DeviceData"]["Device_Model"]                 = true;
  filter["DeviceData"]["Current_Max_Charging_Current"] = true;
  filter["EspData"]["ESP_Internal_Temperature"]        = true;

  JsonDocument doc;
  if (deserializeJson(doc, payload, length, DeserializationOption::Filter(filter))) return;

  uint32_t now     = millis();
  inv.lastMsgMs    = now;
  lastWsActivityMs = now;
  if (doc["inverterConnected"] | false) {
    inv.lastInvOkMs = now;
  }
  inv.protocol = doc["protocol"] | "-";
  updateInverterConnectionState();

  JsonObjectConst live = doc["LiveData"].as<JsonObjectConst>();
  JsonObjectConst dev  = doc["DeviceData"].as<JsonObjectConst>();
  JsonObjectConst esp  = doc["EspData"].as<JsonObjectConst>();

  if (!dev.isNull()) {
    String mdl = getS(dev, "Device_Model", "");
    if (!mdl.isEmpty()) inv.model = mdl;
    inv.maxChgA = getF(dev, "Current_Max_Charging_Current", nullptr, inv.maxChgA);
  }
  if (!esp.isNull()) {
    inv.espTemp = getF(esp, "ESP_Internal_Temperature", nullptr, -99.0f);
  }

  if (!live.isNull()) {
    float rawBattV = getF(live, "Battery_Voltage", nullptr, inv.battVolt);
    inv.battVolt   = smoothVal(inv.battVolt, rawBattV, inv.emaInit, 0.35f, 1.5f);

    inv.battPct  = (int)round(getF(live, "Battery_Percent", nullptr, (float)inv.battPct));
    inv.battChgA = getF(live, "Battery_Charge_Current", nullptr, 0.0f);
    inv.battDisA = getF(live, "Battery_Discharge_Current", nullptr, 0.0f);

    inv.gridVolt = getF(live, "AC_In_Voltage", nullptr, 0.0f);
    inv.gridFreq = getF(live, "AC_In_Frequenz", "AC_In_Frequency", 0.0f);

    inv.outVolt  = getF(live, "AC_Out_Voltage", nullptr, 0.0f);
    inv.outFreq  = getF(live, "AC_Out_Frequenz", "AC_Out_Frequency", 0.0f);

    float rawOutW = getF(live, "AC_Out_Watt", nullptr, 0.0f);
    inv.outWattF  = smoothVal(inv.outWattF, rawOutW, inv.emaInit, 0.40f, 250.0f);
    inv.outWatt   = (int)round(inv.outWattF);
    inv.outVA     = (int)round(getF(live, "AC_Out_VA", nullptr, 0.0f));
    inv.outPct    = (int)round(getF(live, "AC_Out_Percent", nullptr, 0.0f));

    inv.pv1V     = getF(live, "PV1_Input_Voltage", "PV_Input_Voltage", 0.0f);
    inv.pv1A     = getF(live, "PV1_Input_Current", nullptr, 0.0f);
    inv.pv1W     = getF(live, "PV1_Input_Power", nullptr, 0.0f);

    inv.pv2V     = getF(live, "PV2_Input_Voltage", nullptr, 0.0f);
    inv.pv2A     = getF(live, "PV2_Input_Current", nullptr, 0.0f);
    inv.pv2W     = getF(live, "PV2_Input_Power", nullptr, 0.0f);

    float pvMain = getF(live, "PV_Input_Power", "PV_Charging_Power", -1.0f);
    if (pvMain < 0.0f) pvMain = getF(live, "SCC_Charge_Power", nullptr, 0.0f);
    float rawPvW = (pvMain > 0.0f) ? pvMain : (inv.pv1W + inv.pv2W);
    inv.pvTotalW = smoothVal(inv.pvTotalW, rawPvW, inv.emaInit, 0.40f, 250.0f);

    inv.battNetW = inv.battVolt * (inv.battChgA - inv.battDisA);
    if (inv.outWatt > 5) {
      inv.solarCovPct = constrain((inv.pvTotalW / (float)inv.outWatt) * 100.0f, 0.0f, 100.0f);
    } else {
      inv.solarCovPct = (inv.pvTotalW > 10.0f) ? 100.0f : 0.0f;
    }

    inv.emaInit = true;

    String opMode = getS(live, "Inverter_Operation_Mode", "");
    if (!opMode.isEmpty()) inv.mode = opMode;
    inv.deviceStatus = getS(live, "Device_Status", "-");

    String rawFault = getS(live, "Fault_Code", "");
    if (isValidAlertText(rawFault)) { inv.faultCode = rawFault; inv.lastFaultMs = now; }
    String rawWarn = getS(live, "Warning_Code", "");
    if (isValidAlertText(rawWarn))  { inv.warningCode = rawWarn; inv.lastWarnMs = now; }

    inv.invTemp = getF(live, "Inverter_Temperature", "Heatsink_Temperature", -99.0f);
    inv.dsTemp0 = getF(live, "DS18B20_0", nullptr, -99.0f);
    inv.dsTemp1 = getF(live, "DS18B20_1", nullptr, -99.0f);

    updateActiveAlerts();
    sampleHistory();
    syncMatter(false);
  }
}

void webSocketEvent(WStype_t type, uint8_t* payload, size_t length) {
  switch (type) {
    case WStype_CONNECTED:
      inv.wsConnected  = true;
      lastWsActivityMs = millis();
      updateInverterConnectionState();
      Serial.println("[WS] Connected to Solar2MQTT");
      break;
    case WStype_DISCONNECTED:
      inv.wsConnected  = false;
      inv.invConnected = false;
      Serial.println("[WS] Disconnected from Solar2MQTT");
      break;
    case WStype_TEXT:
      if (length > 2) parseStatusJson(payload, length);
      break;
    default:
      break;
  }
}

// =========================================================================
// ===== 1. الصفحة الرئيسية ثنائية اللغة (AR / EN) =========================
// =========================================================================
const char DASHBOARD_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html lang="ar" dir="rtl"><head>
<meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Solar2Matter V5</title>
<style>
:root{--bg:#0b1120;--card:#131c31;--bd:#1e293b;--tx:#f1f5f9;--mu:#94a3b8;--ac:#38bdf8}
*{box-sizing:border-box;font-family:system-ui,-apple-system,sans-serif}
body{margin:0;background:var(--bg);color:var(--tx);padding:14px;max-width:650px;margin:auto}
.top{display:flex;justify-content:space-between;align-items:center;margin-bottom:12px;gap:8px;flex-wrap:wrap}
.brand{font-size:1.18rem;font-weight:700;color:var(--ac)}
.acts{display:flex;align-items:center;gap:6px;flex-wrap:wrap}
.badge{padding:5px 10px;border-radius:20px;font-size:.74rem;font-weight:600}
.ok{background:#14532d;color:#86efac}.er{background:#7f1d1d;color:#fca5a5}
.nav{background:var(--card);border:1px solid var(--bd);color:var(--tx);padding:6px 10px;border-radius:10px;text-decoration:none;font-size:.8rem;cursor:pointer}
.alertbar{background:#451a03;border:1px solid #f59e0b;color:#fde68a;border-radius:12px;padding:9px 12px;margin-bottom:10px;font-size:.83rem;display:none}
.grid{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-bottom:10px}
.card{background:var(--card);border:1px solid var(--bd);border-radius:14px;padding:13px}
.chead{display:flex;justify-content:space-between;align-items:center}
.lbl{color:var(--mu);font-size:.79rem}
.val{font-size:1.45rem;font-weight:700;margin-top:2px}
.sub{color:var(--mu);font-size:.75rem;margin-top:4px;direction:ltr;display:inline-block}
.bar{height:5px;background:#1e293b;border-radius:6px;margin-top:6px;overflow:hidden}
.fill{height:100%;background:linear-gradient(90deg,#f59e0b,#22c55e);width:0%;transition:.4s}
.fillB{background:linear-gradient(90deg,#38bdf8,#818cf8)}
.spark{width:100%;height:28px;margin-top:6px;display:block}
.row{display:flex;justify-content:space-between;align-items:center;padding:8px 0;border-bottom:1px solid #1e293b;font-size:.85rem}
.row:last-child{border-bottom:none}
.chips{display:flex;gap:6px;flex-wrap:wrap;direction:ltr}
.chip{background:#0f172a;border:1px solid #26354d;padding:3px 8px;border-radius:8px;font-size:.78rem;color:#cbd5e1}
.foot{display:flex;justify-content:space-between;flex-wrap:wrap;gap:6px;color:var(--mu);font-size:.73rem;margin-top:10px;padding:0 4px}
</style></head><body>
<div class="top">
  <div class="brand">⚡ Solar2Matter <span style="font-size:.72rem;color:#94a3b8">V5</span></div>
  <div class="acts">
    <span id="st" class="badge er">...</span>
    <span id="mst" class="badge er">Matter</span>
    <a class="nav" href="/mapping" data-i="map">🔀 الربط</a>
    <a class="nav" href="/settings" data-i="set">⚙️ الإعدادات</a>
    <button class="nav" id="langBtn" onclick="toggleLang()">EN</button>
  </div>
</div>

<div id="smartBar" class="alertbar"></div>

<div class="grid">
  <div class="card">
    <div class="chead"><span class="lbl" data-i="batt">البطارية</span><span class="sub" style="margin:0" id="bnw">0 W</span></div>
    <div class="val"><span id="bp">0</span>%</div>
    <div class="bar"><div id="bpBar" class="fill"></div></div>
    <div class="sub"><span id="bv">0.0</span> V | +<span id="bc">0</span>A / -<span id="bd">0</span>A</div>
    <svg id="spBp" class="spark" viewBox="0 0 140 28" preserveAspectRatio="none"></svg>
  </div>
  <div class="card">
    <div class="chead"><span class="lbl" data-i="load">حمل المنزل</span><span class="sub" style="margin:0" id="lp2">0%</span></div>
    <div class="val"><span id="lw">0</span> W</div>
    <div class="bar"><div id="lpBar" class="fill fillB"></div></div>
    <div class="sub"><span id="ov">0</span> V | <span id="lva">0</span> VA</div>
    <svg id="spLw" class="spark" viewBox="0 0 140 28" preserveAspectRatio="none"></svg>
  </div>
  <div class="card">
    <div class="chead"><span class="lbl" data-i="solar">الألواح الشمسية</span><span class="sub" style="margin:0" id="scov">-</span></div>
    <div class="val"><span id="pvw">0</span> W</div>
    <div class="sub">PV1: <span id="p1v">0</span>V | <span id="p1a">0</span>A</div>
    <svg id="spPv" class="spark" viewBox="0 0 140 28" preserveAspectRatio="none"></svg>
  </div>
  <div class="card">
    <div class="lbl" data-i="mode">وضع الإنفرتر</div>
    <div class="val" id="md" style="font-size:1.15rem;margin-top:6px">-</div>
    <div class="sub" id="pr" style="margin-top:8px">-</div>
    <div class="sub" id="wifiTxt" style="display:block;margin-top:6px">Wi-Fi: -</div>
  </div>
</div>

<div class="card">
  <div class="lbl" style="margin-bottom:8px" data-i="details">تفاصيل الإنفرتر الحية</div>
  <div class="row"><span data-i="grid">الشبكة (Grid)</span><div class="chips"><span class="chip" id="gv">0 V</span><span class="chip" id="gf">0 Hz</span></div></div>
  <div class="row"><span data-i="acout">الخرج (AC Out)</span><div class="chips"><span class="chip" id="ov2">0 V</span><span class="chip" id="of">0 Hz</span></div></div>
  <div class="row"><span data-i="pv1">الألواح (PV1)</span><div class="chips"><span class="chip" id="r1v">0 V</span><span class="chip" id="r1a">0 A</span><span class="chip" id="r1w">0 W</span></div></div>
  <div class="row" id="pv2Row" style="display:none"><span data-i="pv2">الألواح (PV2)</span><div class="chips"><span class="chip" id="r2v">0 V</span><span class="chip" id="r2a">0 A</span><span class="chip" id="r2w">0 W</span></div></div>
  <div class="row"><span data-i="temps">الحرارات</span><div class="chips" id="temps"><span class="chip">-</span></div></div>
  <div class="row" id="errRow" style="display:none"><span data-i="alerts">تنبيهات الإنفرتر</span><div class="chips"><span class="chip" style="color:#fca5a5" id="errTxt"></span></div></div>
</div>

<div class="foot">
  <span id="lastSeen">-</span>
  <span id="upTxt">-</span>
  <span id="ramTxt">-</span>
</div>

<script>
let LANG='ar', LAST=null;
const DICT={
  ar:{map:'🔀 الربط',set:'⚙️ الإعدادات',batt:'البطارية',load:'حمل المنزل',solar:'الألواح الشمسية',mode:'وضع الإنفرتر',
      details:'تفاصيل الإنفرتر الحية',grid:'الشبكة (Grid)',acout:'الخرج (AC Out)',pv1:'الألواح (PV1)',pv2:'الألواح (PV2)',
      temps:'الحرارات',alerts:'تنبيهات الإنفرتر',cov:'تغطية',okInv:'متصل بالإنفرتر',okSer:'متصل (Serial)',
      noSer:'لا يوجد رد (Serial)',wsNoInv:'WS متصل - لا إنفرتر',disc:'منقطع',mOk:'Matter متصل',mWait:'Matter بانتظار الإقران',
      last:'آخر قراءة:',ago:'منذ',sec:'ث',none:'لا توجد',up:'التشغيل:',d:'ي',h:'س',m:'د',
      aBatt:'بطارية منخفضة',aTemp:'حرارة إنفرتر مرتفعة',aLoad:'حمل مرتفع',btn:'EN'},
  en:{map:'🔀 Mapping',set:'⚙️ Settings',batt:'Battery',load:'Home Load',solar:'Solar PV',mode:'Inverter Mode',
      details:'Live Inverter Details',grid:'Grid Input',acout:'AC Output',pv1:'Solar (PV1)',pv2:'Solar (PV2)',
      temps:'Temperatures',alerts:'Inverter Alerts',cov:'Cover',okInv:'Inverter Connected',okSer:'Connected (Serial)',
      noSer:'No Serial Reply',wsNoInv:'WS OK - No Inverter',disc:'Disconnected',mOk:'Matter Paired',mWait:'Matter Pairing',
      last:'Last Seen:',ago:'',sec:'s ago',none:'None',up:'Uptime:',d:'d',h:'h',m:'m',
      aBatt:'Low Battery',aTemp:'High Inverter Temp',aLoad:'High Load',btn:'عربي'}
};

function applyLang(l){
  LANG=(l==='en')?'en':'ar';
  document.documentElement.lang=LANG;
  document.documentElement.dir=(LANG==='ar')?'rtl':'ltr';
  const t=DICT[LANG];
  document.querySelectorAll('[data-i]').forEach(el=>{const k=el.getAttribute('data-i');if(t[k])el.textContent=t[k];});
  document.getElementById('langBtn').textContent=t.btn;
  if(LAST) renderLive(LAST);
}

async function toggleLang(){
  const nxt=(LANG==='ar')?'en':'ar';
  applyLang(nxt);
  try{await fetch('/api/lang',{method:'POST',body:new URLSearchParams({lang:nxt})});}catch(e){}
}

function drawSpark(id,arr,color){
  const el=document.getElementById(id);
  if(!el||!arr||arr.length<2){if(el)el.innerHTML='';return;}
  const w=140,h=28,pad=2;
  let mn=Math.min(...arr),mx=Math.max(...arr);
  if(mx===mn){mx+=1;mn=Math.max(0,mn-1);}
  const pts=arr.map((v,i)=>(((i/(arr.length-1))*w).toFixed(1)+','+(h-pad-((v-mn)/(mx-mn))*(h-pad*2)).toFixed(1))).join(' ');
  el.innerHTML='<polyline fill="none" stroke="'+color+'" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" points="'+pts+'"/>';
}

function renderLive(d){
  const t=DICT[LANG];
  const st=document.getElementById('st');
  if(d.src==='serial'){
    st.textContent=d.inv?t.okSer:t.noSer;
    st.className='badge '+(d.inv?'ok':'er');
  } else {
    if(d.ws && d.inv){st.textContent=t.okInv;st.className='badge ok';}
    else if(d.ws){st.textContent=t.wsNoInv;st.className='badge er';}
    else{st.textContent=t.disc;st.className='badge er';}
  }

  const mst=document.getElementById('mst');
  mst.textContent=d.mc?t.mOk:t.mWait;
  mst.className='badge '+(d.mc?'ok':'er');

  const sa=[];
  if(d.ab) sa.push(t.aBatt+' ('+d.bp+'%)');
  if(d.at) sa.push(t.aTemp+' ('+Math.round(d.it)+'°C)');
  if(d.al) sa.push(t.aLoad+' ('+d.lw+'W)');
  const sb=document.getElementById('smartBar');
  if(sa.length){sb.style.display='block';sb.textContent='⚠️ '+sa.join(' | ');} else sb.style.display='none';

  document.getElementById('bp').textContent=d.bp;
  document.getElementById('bpBar').style.width=Math.min(100,Math.max(0,d.bp))+'%';
  document.getElementById('bv').textContent=d.bv.toFixed(1);
  document.getElementById('bc').textContent=d.bc.toFixed(0);
  document.getElementById('bd').textContent=d.bd.toFixed(0);
  const bnw=Math.round(d.bnw);
  const bnwEl=document.getElementById('bnw');
  bnwEl.textContent=(bnw>0?'+':'')+bnw+' W';
  bnwEl.style.color=bnw>=0?'#86efac':'#fca5a5';

  document.getElementById('lw').textContent=d.lw;
  document.getElementById('lp2').textContent=d.lp+'%';
  document.getElementById('lpBar').style.width=Math.min(100,Math.max(0,d.lp))+'%';
  document.getElementById('ov').textContent=d.ov.toFixed(0);
  document.getElementById('lva').textContent=d.lva;

  document.getElementById('pvw').textContent=d.pvw.toFixed(0);
  document.getElementById('scov').textContent=t.cov+' '+Math.round(d.scov)+'%';
  document.getElementById('p1v').textContent=d.p1v.toFixed(0);
  document.getElementById('p1a').textContent=d.p1a.toFixed(1);

  document.getElementById('md').textContent=d.md;
  document.getElementById('pr').textContent=d.pr+(d.src==='serial'?' | UART':(' | '+d.host));
  document.getElementById('wifiTxt').textContent='Wi-Fi: '+d.ssid;

  document.getElementById('gv').textContent=d.gv.toFixed(0)+' V';
  document.getElementById('gf').textContent=d.gf.toFixed(1)+' Hz';
  document.getElementById('ov2').textContent=d.ov.toFixed(0)+' V';
  document.getElementById('of').textContent=d.of.toFixed(1)+' Hz';
  document.getElementById('r1v').textContent=d.p1v.toFixed(0)+' V';
  document.getElementById('r1a').textContent=d.p1a.toFixed(1)+' A';
  document.getElementById('r1w').textContent=d.p1w.toFixed(0)+' W';

  const pv2=document.getElementById('pv2Row');
  if(d.p2v>0 || d.p2w>0){
    pv2.style.display='flex';
    document.getElementById('r2v').textContent=d.p2v.toFixed(0)+' V';
    document.getElementById('r2a').textContent=d.p2a.toFixed(1)+' A';
    document.getElementById('r2w').textContent=d.p2w.toFixed(0)+' W';
  } else pv2.style.display='none';

  let tHtml='';
  if(d.it>-50) tHtml+='<span class="chip">INV '+d.it.toFixed(0)+'°C</span>';
  if(d.t0>-50) tHtml+='<span class="chip">S1 '+d.t0.toFixed(0)+'°C</span>';
  if(d.t1>-50) tHtml+='<span class="chip">S2 '+d.t1.toFixed(0)+'°C</span>';
  if(d.et>-50) tHtml+='<span class="chip">ESP '+d.et.toFixed(0)+'°C</span>';
  document.getElementById('temps').innerHTML=tHtml||'<span class="chip">-</span>';

  const er=(d.fc||'')+(d.wc?(' '+d.wc):'');
  const erRow=document.getElementById('errRow');
  if(er.trim().length>0){erRow.style.display='flex';document.getElementById('errTxt').textContent=er.trim();}
  else erRow.style.display='none';

  const ageTxt=(d.age>=0)?(LANG==='ar'?(t.ago+' '+d.age+' '+t.sec):(d.age+t.sec)):t.none;
  const dd=Math.floor(d.up/86400),hh=Math.floor((d.up%86400)/3600),mm=Math.floor((d.up%3600)/60);
  document.getElementById('lastSeen').textContent=t.last+' '+ageTxt;
  document.getElementById('upTxt').textContent=t.up+' '+(dd?dd+t.d+' ':'')+hh+t.h+' '+mm+t.m;
  document.getElementById('ramTxt').textContent='RAM: '+d.heap+' KB';
}

async function poll(){
  try{
    const r=await fetch('/api/live');const d=await r.json();
    const first=(LAST===null);
    LAST=d;
    if(first && d.lang) applyLang(d.lang);
    else renderLive(d);
  }catch(e){}
}
async function pollHist(){
  try{
    const r=await fetch('/api/history');const h=await r.json();
    drawSpark('spBp',h.bp,'#22c55e');
    drawSpark('spLw',h.lw,'#38bdf8');
    drawSpark('spPv',h.pv,'#f59e0b');
  }catch(e){}
}
poll();pollHist();
setInterval(poll,2000);
setInterval(pollHist,10000);
</script></body></html>
)rawliteral";

// =========================================================================
// ===== 2. صفحة الربط الذكية ثنائية اللغة (/mapping) ======================
// =========================================================================
const char MAPPING_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html lang="ar" dir="rtl"><head>
<meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Matter Mapping</title>
<style>
:root{--bg:#0b1120;--card:#131c31;--bd:#1e293b;--tx:#f1f5f9;--mu:#94a3b8;--ac:#38bdf8}
*{box-sizing:border-box;font-family:system-ui,-apple-system,sans-serif}
body{margin:0;background:var(--bg);color:var(--tx);padding:14px;max-width:650px;margin:auto}
.top{display:flex;justify-content:space-between;align-items:center;margin-bottom:12px;gap:8px}
.nav{background:var(--card);border:1px solid var(--bd);color:var(--tx);padding:6px 10px;border-radius:10px;text-decoration:none;font-size:.82rem;cursor:pointer}
.card{background:var(--card);border:1px solid var(--bd);border-radius:14px;padding:14px;margin-bottom:12px}
.sgrid{display:grid;grid-template-columns:1fr 1fr;gap:7px}
.sbox{background:#090e1a;border:1px solid #26354d;border-radius:9px;padding:7px 9px;font-size:.78rem}
.sbox.dup{border-color:#ef4444;background:#2b1116}
.sname{color:var(--ac);font-weight:700;margin-bottom:2px}
.sval{color:#cbd5e1}
.row{display:flex;justify-content:space-between;align-items:center;gap:10px;padding:9px 0;border-bottom:1px solid #1e293b}
.row:last-child{border-bottom:none}
.mname{font-size:.87rem;font-weight:600}
.mval{font-size:.75rem;color:var(--mu);direction:ltr}
select{background:#090e1a;color:#fff;border:1px solid #334155;border-radius:8px;padding:7px 9px;font-size:.83rem;min-width:160px}
select.dup{border-color:#ef4444;color:#fca5a5}
.warn{background:#450a0a;border:1px solid #ef4444;color:#fecaca;border-radius:10px;padding:9px;font-size:.81rem;margin:8px 0;display:none}
.btn{display:block;width:100%;padding:11px;border:none;border-radius:10px;font-size:.93rem;font-weight:600;cursor:pointer;margin-top:8px}
.b1{background:#0284c7;color:#fff}.b1:disabled{opacity:.45;cursor:not-allowed}
.b2{background:#334155;color:#fff}
#msg{text-align:center;color:#86efac;margin-top:8px;font-size:.85rem}
</style></head><body>
<div class="top">
  <h3 id="ttl" style="margin:0;color:var(--ac)">🔀 ربط المتغيرات بـ Matter</h3>
  <div style="display:flex;gap:6px">
    <a class="nav" id="homeLnk" href="/">الرئيسية</a>
    <button class="nav" id="langBtn" onclick="toggleLang()">EN</button>
  </div>
</div>

<div class="card">
  <div id="sumLbl" style="color:#94a3b8;font-size:.8rem;margin-bottom:8px">ملخص توزيع الحساسات الثمانية حالياً:</div>
  <div id="summary" class="sgrid"></div>
  <div id="dupWarn" class="warn"></div>
</div>

<div class="card">
  <form id="mf" onsubmit="saveMap(event)">
    <div id="list"></div>
    <button id="saveBtn" class="btn b1" type="submit">💾 حفظ ربط الحساسات</button>
  </form>
  <button id="rstBtn" class="btn b2" onclick="resetMap()">↺ استعادة التوزيع الافتراضي</button>
  <div id="msg"></div>
</div>

<script>
let LANG='ar', ITEMS=[];
const TXT={
  ar:{ttl:'🔀 ربط المتغيرات بـ Matter',home:'الرئيسية ←',sum:'ملخص توزيع الحساسات الثمانية حالياً:',
      dup:'⚠️ يوجد أكثر من متغير مربوط بنفس الحساس! عدّل القوائم الحمراء قبل الحفظ.',
      save:'💾 حفظ ربط الحساسات',rst:'↺ استعادة التوزيع الافتراضي',empty:'فارغ',conf:'تعارض:',
      saved:'✅ تم حفظ التوزيع وتطبيقه فوراً!',fail:'❌ فشل الحفظ.',rstOk:'✅ تم استعادة التوزيع الافتراضي.',
      rstAsk:'هل تريد استعادة التوزيع الافتراضي للحساسات؟',btn:'EN'},
  en:{ttl:'🔀 Matter Sensor Mapping',home:'← Dashboard',sum:'Active Mapping Summary (8 Sensors):',
      dup:'⚠️ Duplicate sensor assignment detected! Resolve red items before saving.',
      save:'💾 Save Sensor Mapping',rst:'↺ Reset to Defaults',empty:'Unassigned',conf:'Conflict:',
      saved:'✅ Mapping saved and applied immediately!',fail:'❌ Save failed.',rstOk:'✅ Restored default mapping.',
      rstAsk:'Restore default sensor mapping?',btn:'عربي'}
};
const TGT={
  ar:[['none','غير مربوط'],['lux1','إضاءة 1 (Lux 1)'],['lux2','إضاءة 2 (Lux 2)'],
      ['temp1','حرارة 1 (Temp 1)'],['temp2','حرارة 2 (Temp 2)'],['hum1','رطوبة 1 (Humidity 1)'],
      ['hum2','رطوبة 2 (Humidity 2)'],['sw1','مفتاح 1 (Switch 1)'],['sw2','مفتاح 2 (Switch 2)']],
  en:[['none','Unassigned'],['lux1','Light 1 (Lux 1)'],['lux2','Light 2 (Lux 2)'],
      ['temp1','Temp 1 (Temp 1)'],['temp2','Temp 2 (Temp 2)'],['hum1','Humidity 1 (Hum 1)'],
      ['hum2','Humidity 2 (Hum 2)'],['sw1','Switch 1 (Sw 1)'],['sw2','Switch 2 (Sw 2)']]
};
const MNAME={
  pv_w:['استطاعة الألواح (W)','Solar PV Power (W)'],
  load_w:['حمل المنزل (W)','Home Load (W)'],
  batt_net_w:['صافي استطاعة البطارية (W)','Battery Net Power (W)'],
  batt_abs_w:['مقدار استطاعة البطارية (W)','Battery Power Abs (W)'],
  solar_cov:['نسبة التغطية الشمسية (%)','Solar Coverage (%)'],
  load_pct:['نسبة الحمل (%)','Load Percent (%)'],
  batt_pct:['نسبة البطارية (%)','Battery Percent (%)'],
  batt_v:['فولتية البطارية (V)','Battery Voltage (V)'],
  chg_a:['تيار الشحن (A)','Charge Current (A)'],
  dis_a:['تيار التفريغ (A)','Discharge Current (A)'],
  grid_v:['فولتية الشبكة (V)','Grid Voltage (V)'],
  out_v:['فولتية الخرج (V)','AC Output Voltage (V)'],
  pv1_v:['فولتية PV1 (V)','PV1 Voltage (V)'],
  pv1_w:['استطاعة PV1 (W)','PV1 Power (W)'],
  inv_t:['حرارة الإنفرتر (°C)','Inverter Temp (°C)'],
  esp_t:['حرارة ESP (°C)','ESP Temp (°C)'],
  grid_on:['كهرباء الشبكة (Switch)','Grid Power (Switch)'],
  batt_mode:['وضع البطارية (Switch)','Battery Mode (Switch)']
};

function lblOf(k){const m=MNAME[k];return m?m[LANG==='en'?1:0]:k;}

function renderAll(){
  document.documentElement.lang=LANG;
  document.documentElement.dir=(LANG==='ar')?'rtl':'ltr';
  const t=TXT[LANG];
  document.getElementById('ttl').textContent=t.ttl;
  document.getElementById('homeLnk').textContent=t.home;
  document.getElementById('sumLbl').textContent=t.sum;
  document.getElementById('dupWarn').textContent=t.dup;
  document.getElementById('saveBtn').textContent=t.save;
  document.getElementById('rstBtn').textContent=t.rst;
  document.getElementById('langBtn').textContent=t.btn;

  const box=document.getElementById('list');
  box.innerHTML='';
  const targets=TGT[LANG];
  ITEMS.forEach(it=>{
    const div=document.createElement('div');
    div.className='row';
    let opts='';
    targets.forEach(([val,txt])=>{opts+='<option value="'+val+'"'+(it.target===val?' selected':'')+'>'+txt+'</option>';});
    div.innerHTML='<div><div class="mname">'+lblOf(it.key)+'</div><div class="mval">'+it.current+'</div></div><select name="'+it.key+'" onchange="onSel(this)">'+opts+'</select>';
    box.appendChild(div);
  });
  checkConflicts();
}

function onSel(el){
  const it=ITEMS.find(x=>x.key===el.name);
  if(it) it.target=el.value;
  checkConflicts();
}

function checkConflicts(){
  const t=TXT[LANG], targets=TGT[LANG];
  const selects=[...document.querySelectorAll('#list select')];
  const usage={};
  targets.slice(1).forEach(([k])=>usage[k]=[]);
  ITEMS.forEach(it=>{if(it.target!=='none' && usage[it.target]) usage[it.target].push(lblOf(it.key));});

  let hasDup=false;
  selects.forEach(sel=>{
    const dup=(sel.value!=='none' && usage[sel.value].length>1);
    sel.classList.toggle('dup',dup);
    if(dup) hasDup=true;
  });

  const sum=document.getElementById('summary');
  sum.innerHTML='';
  targets.slice(1).forEach(([k,name])=>{
    const list=usage[k];
    const div=document.createElement('div');
    div.className='sbox'+(list.length>1?' dup':'');
    const txt=list.length===0?t.empty:(list.length===1?list[0]:(t.conf+' '+list.join(' + ')));
    div.innerHTML='<div class="sname">'+name+'</div><div class="sval">'+txt+'</div>';
    sum.appendChild(div);
  });

  document.getElementById('dupWarn').style.display=hasDup?'block':'none';
  document.getElementById('saveBtn').disabled=hasDup;
}

async function toggleLang(){
  LANG=(LANG==='ar')?'en':'ar';
  renderAll();
  try{await fetch('/api/lang',{method:'POST',body:new URLSearchParams({lang:LANG})});}catch(e){}
}

async function loadMap(){
  const r=await fetch('/api/mapping');const d=await r.json();
  LANG=(d.lang==='en')?'en':'ar';
  ITEMS=d.items||[];
  renderAll();
}

async function saveMap(e){
  e.preventDefault();
  const body=new URLSearchParams(new FormData(e.target));
  const r=await fetch('/api/mapping',{method:'POST',body});
  document.getElementById('msg').textContent=r.ok?TXT[LANG].saved:TXT[LANG].fail;
}

async function resetMap(){
  if(!confirm(TXT[LANG].rstAsk)) return;
  await fetch('/api/mapping/reset',{method:'POST'});
  await loadMap();
  document.getElementById('msg').textContent=TXT[LANG].rstOk;
}
loadMap();
</script></body></html>
)rawliteral";

// =========================================================================
// ===== 3. صفحة الإعدادات ثنائية اللغة (/settings) ========================
// =========================================================================
const char SETTINGS_HTML[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html lang="ar" dir="rtl"><head>
<meta charset="UTF-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>Solar2Matter Settings</title>
<style>
:root{--bg:#0b1120;--card:#131c31;--bd:#1e293b;--tx:#f1f5f9;--mu:#94a3b8;--ac:#38bdf8}
*{box-sizing:border-box;font-family:system-ui,-apple-system,sans-serif}
body{margin:0;background:var(--bg);color:var(--tx);padding:14px;max-width:580px;margin:auto}
.top{display:flex;justify-content:space-between;align-items:center;margin-bottom:14px;gap:8px}
.nav{background:var(--card);border:1px solid var(--bd);color:var(--tx);padding:6px 10px;border-radius:10px;text-decoration:none;font-size:.82rem;cursor:pointer}
.card{background:var(--card);border:1px solid var(--bd);border-radius:14px;padding:15px;margin-bottom:12px}
h4{margin:0 0 8px;color:var(--ac);font-size:.94rem}
label{display:block;color:var(--mu);font-size:.8rem;margin:9px 0 4px}
input[type=text],input[type=password],input[type=number],select{width:100%;padding:9px 10px;border-radius:9px;border:1px solid #334155;background:#090e1a;color:#fff;font-size:.91rem;direction:ltr}
.row3{display:grid;grid-template-columns:1fr 1fr 1fr;gap:8px}
.chk{display:flex;align-items:center;gap:8px;margin-top:12px;font-size:.85rem;color:#e2e8f0;cursor:pointer}
.hint{background:#090e1a;border:1px solid #26354d;border-radius:9px;padding:8px 10px;font-size:.77rem;color:#cbd5e1;margin-top:8px;line-height:1.5}
.btn{display:block;width:100%;padding:11px;border:none;border-radius:10px;font-size:.93rem;font-weight:600;cursor:pointer;margin-top:10px;text-align:center;text-decoration:none}
.b1{background:#0284c7;color:#fff}.b2{background:#334155;color:#fff}.b3{background:#b91c1c;color:#fff}
.badge{padding:4px 10px;border-radius:20px;font-size:.75rem;font-weight:600}
.ok{background:#14532d;color:#86efac}.er{background:#7f1d1d;color:#fca5a5}
.code{background:#090e1a;border:1px solid #26354d;border-radius:10px;padding:10px;text-align:center;font-size:1.18rem;letter-spacing:3px;color:#fde047;margin:8px 0;direction:ltr;user-select:all}
.net{display:flex;justify-content:space-between;padding:8px 10px;background:#090e1a;border:1px solid #26354d;border-radius:8px;margin-top:6px;cursor:pointer;font-size:.85rem;direction:ltr}
#msg{margin-top:10px;font-size:.85rem;color:#86efac;text-align:center}
</style></head><body>
<div class="top">
  <h3 style="margin:0;color:var(--ac)" data-i="ttl">⚙️ إعدادات Solar2Matter V5</h3>
  <div style="display:flex;gap:6px">
    <a id="backBtn" class="nav" href="/" style="display:none" data-i="home">الرئيسية ←</a>
    <button class="nav" id="langBtn" onclick="toggleLang()">EN</button>
  </div>
</div>

<div id="matterCard" class="card" style="display:none">
  <div style="display:flex;justify-content:space-between;align-items:center">
    <b data-i="mSec">إقران Matter (eWeLink)</b>
    <span id="mst" class="badge er">...</span>
  </div>
  <div style="color:#94a3b8;font-size:.78rem;margin-top:8px" data-i="mCodeLbl">كود الإقران اليدوي:</div>
  <div class="code" id="mcode">-----------</div>
  <a id="mqr" class="btn b1" target="_blank" href="#" data-i="mQrBtn">فتح صفحة الباركود (QR)</a>
  <button class="btn b3" onclick="resetMatter()" data-i="mRstBtn">إعادة ضبط إقران Matter</button>
</div>

<div class="card">
  <h4 data-i="srcSec">مصدر بيانات الإنفرتر</h4>
  <form id="f" onsubmit="saveCfg(event)">
    <label data-i="srcLbl">اختر طريقة الربط بالإنفرتر</label>
    <select id="src" name="src" onchange="toggleSourceUI()">
      <option value="ws">Solar2MQTT (WebSocket Network)</option>
      <option value="serial">Direct Serial (Voltronic PI30 / MAX3232)</option>
    </select>

    <div id="wsBox">
      <label data-i="hostLbl">عنوان IP جهاز Solar2MQTT</label>
      <input id="host" name="host" type="text" placeholder="192.168.10.4">
      <div class="row3">
        <div><label>Port</label><input id="port" name="port" type="number" value="80"></div>
        <div><label>WS Path</label><input id="path" name="path" type="text" value="/ws-status"></div>
        <div><label>mDNS</label><input id="mdns" name="mdns" type="text" value="solar2matter"></div>
      </div>
    </div>

    <div id="serBox" style="display:none">
      <label data-i="pollLbl">فترة الاستعلام في السيريال المباشر (ms)</label>
      <input id="poll" name="poll" type="number" min="300" max="5000" value="1000">
      <div class="hint" data-i="serHint">
        التوصيل عبر محوّل MAX3232 (تغذية 3.3V حصراً): D6 (GPIO16) = TX إلى RXD، و D7 (GPIO17) = RX إلى TXD، بسرعة 2400 baud.
      </div>
    </div>

    <h4 style="margin-top:16px" data-i="wifiSec">شبكات Wi-Fi</h4>
    <button type="button" class="btn b2" style="margin-top:0" onclick="scanWifi()" data-i="scanBtn">🔍 بحث عن شبكات Wi-Fi القريبة</button>
    <div id="nets"></div>

    <label data-i="ssid1">الشبكة الرئيسية (Primary SSID)</label>
    <input id="ssid" name="ssid" type="text" required placeholder="Main WiFi">
    <label data-i="pass1">كلمة مرور الرئيسية (اتركها فارغة للإبقاء على الحالية)</label>
    <input id="pass" name="pass" type="password" placeholder="••••••••">

    <label data-i="ssid2">شبكة احتياطية اختيارية (Backup SSID)</label>
    <input id="ssid2" name="ssid2" type="text" placeholder="Backup WiFi">
    <label data-i="pass2">كلمة مرور الاحتياطية</label>
    <input id="pass2" name="pass2" type="password" placeholder="••••••••">

    <h4 style="margin-top:16px" data-i="alSec">حدود التنبيهات الذكية والفلترة</h4>
    <div class="row3">
      <div><label data-i="minbp">أدنى بطارية %</label><input id="minbp" name="minbp" type="number" min="0" max="100" value="25"></div>
      <div><label data-i="maxit">أقصى حرارة °C</label><input id="maxit" name="maxit" type="number" min="0" max="120" value="65"></div>
      <div><label data-i="maxlw">أقصى حمل W</label><input id="maxlw" name="maxlw" type="number" min="0" max="15000" value="3500"></div>
    </div>

    <label class="chk">
      <input id="ema" type="checkbox" checked>
      <span data-i="emaLbl">تفعيل فلتر تنعيم القراءات (EMA) لتقليل التذبذب العابر</span>
    </label>

    <button class="btn b1" type="submit" data-i="saveBtn">💾 حفظ الإعدادات وإعادة التشغيل</button>
  </form>
  <div id="msg"></div>
</div>

<div id="extraCard" class="card" style="display:none">
  <h4 data-i="mntSec">أدوات الصيانة</h4>
  <div style="font-size:.77rem;color:#94a3b8;margin-bottom:6px"><span data-i="apiHint">رابط JSON لـ Home Assistant / Node-RED:</span> <code style="color:#38bdf8">/api/live</code></div>
  <button class="btn b2" onclick="rebootDev()" data-i="rebBtn">🔄 إعادة تشغيل اللوحة</button>
  <button class="btn b3" onclick="resetWifi()" data-i="rstWBtn">مسح شبكات الواي فاي وفتح نقطة الوصول</button>
</div>

<script>
let LANG='ar';
const D={
  ar:{ttl:'⚙️ إعدادات Solar2Matter V5',home:'الرئيسية ←',mSec:'إقران Matter (eWeLink)',mCodeLbl:'كود الإقران اليدوي:',
      mQrBtn:'فتح صفحة الباركود (QR)',mRstBtn:'إعادة ضبط إقران Matter',srcSec:'مصدر بيانات الإنفرتر',
      srcLbl:'اختر طريقة الربط بالإنفرتر',hostLbl:'عنوان IP جهاز Solar2MQTT',pollLbl:'فترة الاستعلام في السيريال المباشر (ms)',
      serHint:'التوصيل عبر محوّل MAX3232 (تغذية 3.3V حصراً): D6 (GPIO16) = TX إلى RXD، و D7 (GPIO17) = RX إلى TXD، بسرعة 2400 baud.',
      wifiSec:'شبكات Wi-Fi',scanBtn:'🔍 بحث عن شبكات Wi-Fi القريبة',ssid1:'الشبكة الرئيسية (Primary SSID)',
      pass1:'كلمة مرور الرئيسية (اتركها فارغة للإبقاء على الحالية)',ssid2:'شبكة احتياطية اختيارية (Backup SSID)',
      pass2:'كلمة مرور الاحتياطية',alSec:'حدود التنبيهات الذكية والفلترة',minbp:'أدنى بطارية %',maxit:'أقصى حرارة °C',
      maxlw:'أقصى حمل W',emaLbl:'تفعيل فلتر تنعيم القراءات (EMA) لتقليل التذبذب العابر',
      saveBtn:'💾 حفظ الإعدادات وإعادة التشغيل',mntSec:'أدوات الصيانة',apiHint:'رابط JSON لـ Home Assistant / Node-RED:',
      rebBtn:'🔄 إعادة تشغيل اللوحة',rstWBtn:'مسح شبكات الواي فاي وفتح نقطة الوصول',
      mOk:'مقترن بنجاح',mWait:'بانتظار الإقران',saved:'✅ تم الحفظ بنجاح! جاري إعادة تشغيل اللوحة...',
      fail:'❌ حدث خطأ أثناء الحفظ.',scan:'جاري البحث...',noNet:'لم يتم العثور على شبكات.',btn:'EN'},
  en:{ttl:'⚙️ Solar2Matter V5 Settings',home:'← Dashboard',mSec:'Matter Pairing (eWeLink)',mCodeLbl:'Manual Pairing Code:',
      mQrBtn:'Open QR Code Page',mRstBtn:'Reset Matter Pairing',srcSec:'Inverter Data Source',
      srcLbl:'Select Connection Mode',hostLbl:'Solar2MQTT IP Address',pollLbl:'Direct Serial Poll Interval (ms)',
      serHint:'Use MAX3232 powered by 3.3V ONLY: XIAO D6 (GPIO16/TX) -> RXD, D7 (GPIO17/RX) -> TXD at 2400 baud.',
      wifiSec:'Wi-Fi Networks',scanBtn:'🔍 Scan Nearby Wi-Fi Networks',ssid1:'Primary Wi-Fi (SSID)',
      pass1:'Primary Password (leave empty to keep current)',ssid2:'Backup Wi-Fi (Optional SSID)',
      pass2:'Backup Password',alSec:'Smart Alert Thresholds & Filtering',minbp:'Min Battery %',maxit:'Max Temp °C',
      maxlw:'Max Load W',emaLbl:'Enable EMA smoothing filter to reduce reading noise',
      saveBtn:'💾 Save Settings & Reboot',mntSec:'Maintenance Tools',apiHint:'JSON Endpoint for Home Assistant / Node-RED:',
      rebBtn:'🔄 Reboot Device',rstWBtn:'Clear Wi-Fi & Open Setup AP',
      mOk:'Paired',mWait:'Waiting for Pairing',saved:'✅ Saved! Rebooting device...',
      fail:'❌ Save failed.',scan:'Scanning...',noNet:'No networks found.',btn:'عربي'}
};

function applyLang(l){
  LANG=(l==='en')?'en':'ar';
  document.documentElement.lang=LANG;
  document.documentElement.dir=(LANG==='ar')?'rtl':'ltr';
  const t=D[LANG];
  document.querySelectorAll('[data-i]').forEach(el=>{const k=el.getAttribute('data-i');if(t[k])el.textContent=t[k];});
  document.getElementById('langBtn').textContent=t.btn;
}

async function toggleLang(){
  applyLang(LANG==='ar'?'en':'ar');
  try{await fetch('/api/lang',{method:'POST',body:new URLSearchParams({lang:LANG})});}catch(e){}
}

function toggleSourceUI(){
  const isSer=(document.getElementById('src').value==='serial');
  document.getElementById('wsBox').style.display=isSer?'none':'block';
  document.getElementById('serBox').style.display=isSer?'block':'none';
}

async function loadCfg(){
  const r=await fetch('/api/config');const d=await r.json();
  applyLang(d.lang||'ar');
  document.getElementById('src').value=d.src||'ws';
  document.getElementById('poll').value=d.poll||1000;
  document.getElementById('ssid').value=d.ssid||'';
  document.getElementById('ssid2').value=d.ssid2||'';
  document.getElementById('host').value=d.host||'192.168.10.4';
  document.getElementById('port').value=d.port||80;
  document.getElementById('path').value=d.path||'/ws-status';
  document.getElementById('mdns').value=d.mdns||'solar2matter';
  document.getElementById('minbp').value=d.minbp??25;
  document.getElementById('maxit').value=d.maxit??65;
  document.getElementById('maxlw').value=d.maxlw??3500;
  document.getElementById('ema').checked=!!d.ema;
  toggleSourceUI();
  if(!d.ap){
    document.getElementById('backBtn').style.display='inline';
    document.getElementById('extraCard').style.display='block';
    document.getElementById('matterCard').style.display='block';
    loadMatterInfo();
  }
}

async function loadMatterInfo(){
  try{
    const r=await fetch('/api/live');const d=await r.json();
    const mst=document.getElementById('mst');
    mst.textContent=d.mc?D[LANG].mOk:D[LANG].mWait;
    mst.className='badge '+(d.mc?'ok':'er');
    document.getElementById('mcode').textContent=d.mcode||'-----------';
    document.getElementById('mqr').href=d.mqr||'#';
  }catch(e){}
}

async function resetMatter(){
  if(!confirm('Reset Matter pairing?')) return;
  await fetch('/api/decommission',{method:'POST'});
  alert('Matter reset requested.');
}

async function scanWifi(){
  const box=document.getElementById('nets');
  box.innerHTML='<div style="color:#94a3b8;font-size:.8rem;margin-top:8px">'+D[LANG].scan+'</div>';
  try{
    const r=await fetch('/api/scan');const list=await r.json();
    box.innerHTML='';
    list.forEach(n=>{
      const div=document.createElement('div');
      div.className='net';
      div.innerHTML='<span>'+n.ssid+'</span><span>'+n.rssi+' dBm</span>';
      div.onclick=()=>{document.getElementById('ssid').value=n.ssid;};
      box.appendChild(div);
    });
    if(!list.length) box.innerHTML='<div style="color:#94a3b8;font-size:.8rem;margin-top:8px">'+D[LANG].noNet+'</div>';
  }catch(e){box.innerHTML='';}
}

async function saveCfg(e){
  e.preventDefault();
  const body=new URLSearchParams(new FormData(e.target));
  body.set('ema', document.getElementById('ema').checked ? '1' : '0');
  body.set('lang', LANG);
  const r=await fetch('/api/save',{method:'POST',body});
  document.getElementById('msg').textContent=r.ok?D[LANG].saved:D[LANG].fail;
}

async function rebootDev(){
  if(!confirm('Reboot now?')) return;
  await fetch('/api/reboot',{method:'POST'});
}

async function resetWifi(){
  if(!confirm('Clear Wi-Fi & open Solar2Matter-Setup AP?')) return;
  await fetch('/api/resetwifi',{method:'POST'});
}
loadCfg();
</script></body></html>
)rawliteral";

// ===== معالجات خادم الويب =====
void handleCaptiveRedirect() {
  server.sendHeader("Location", String("http://") + WiFi.softAPIP().toString() + "/", true);
  server.send(302, "text/plain", "");
}

void setupWebServer() {
  if (apMode) {
    server.on("/", HTTP_GET, []() { server.send_P(200, "text/html", SETTINGS_HTML); });
    server.on("/settings", HTTP_GET, []() { server.send_P(200, "text/html", SETTINGS_HTML); });
    server.onNotFound(handleCaptiveRedirect);
  } else {
    server.on("/", HTTP_GET, []() { server.send_P(200, "text/html", DASHBOARD_HTML); });
    server.on("/mapping", HTTP_GET, []() { server.send_P(200, "text/html", MAPPING_HTML); });
    server.on("/settings", HTTP_GET, []() { server.send_P(200, "text/html", SETTINGS_HTML); });
    server.onNotFound([]() { server.send(404, "text/plain", "Not found"); });
  }

  server.on("/api/lang", HTTP_POST, []() {
    String l = server.arg("lang"); l.trim();
    cfgLang = (l == "en") ? "en" : "ar";
    saveLangOnly();
    server.send(200, "application/json", "{\"ok\":true}");
  });

  server.on("/api/config", HTTP_GET, []() {
    JsonDocument doc;
    doc["ap"]    = apMode;
    doc["lang"]  = cfgLang;
    doc["src"]   = cfgSource;
    doc["poll"]  = cfgPollMs;
    doc["ssid"]  = cfgSsid;
    doc["ssid2"] = cfgSsid2;
    doc["host"]  = cfgSolarHost;
    doc["port"]  = cfgSolarPort;
    doc["path"]  = cfgSolarPath;
    doc["mdns"]  = cfgHostName;
    doc["minbp"] = cfgMinBattPct;
    doc["maxit"] = cfgMaxInvTemp;
    doc["maxlw"] = cfgMaxLoadW;
    doc["ema"]   = cfgUseEma;
    String out;
    serializeJson(doc, out);
    server.send(200, "application/json", out);
  });

  server.on("/api/scan", HTTP_GET, []() {
    int n = WiFi.scanNetworks();
    JsonDocument doc;
    JsonArray arr = doc.to<JsonArray>();
    for (int i = 0; i < n && i < 15; i++) {
      String s = WiFi.SSID(i);
      if (s.isEmpty()) continue;
      JsonObject o = arr.add<JsonObject>();
      o["ssid"] = s;
      o["rssi"] = WiFi.RSSI(i);
    }
    WiFi.scanDelete();
    String out;
    serializeJson(doc, out);
    server.send(200, "application/json", out);
  });

  server.on("/api/save", HTTP_POST, []() {
    String newSsid  = server.arg("ssid");  newSsid.trim();
    String newPass  = server.arg("pass");
    String newSsid2 = server.arg("ssid2"); newSsid2.trim();
    String newPass2 = server.arg("pass2");
    String newSrc   = server.arg("src");   newSrc.trim();
    String newLang  = server.arg("lang");  newLang.trim();
    String newHost  = server.arg("host");  newHost.trim();
    int    newPort  = server.arg("port").toInt();
    int    newPoll  = server.arg("poll").toInt();
    String newPath  = server.arg("path");  newPath.trim();
    String newMdns  = server.arg("mdns");  newMdns.trim();

    if (newSsid.isEmpty()) {
      server.send(400, "text/plain", "Missing SSID");
      return;
    }

    if (newPass.length() > 0 || newSsid != cfgSsid) cfgPass = newPass;
    if (newSsid2.isEmpty()) cfgPass2 = "";
    else if (newPass2.length() > 0 || newSsid2 != cfgSsid2) cfgPass2 = newPass2;

    cfgLang       = (newLang == "en") ? "en" : "ar";
    cfgSource     = (newSrc == "serial") ? "serial" : "ws";
    cfgPollMs     = (uint16_t)constrain(newPoll > 0 ? newPoll : 1000, 300, 5000);
    cfgSsid       = newSsid;
    cfgSsid2      = newSsid2;
    if (!newHost.isEmpty()) cfgSolarHost = newHost;
    cfgSolarPort  = (newPort > 0 && newPort <= 65535) ? (uint16_t)newPort : 80;
    cfgSolarPath  = newPath.isEmpty() ? "/ws-status" : newPath;
    if (!cfgSolarPath.startsWith("/")) cfgSolarPath = "/" + cfgSolarPath;
    cfgHostName   = newMdns.isEmpty() ? "solar2matter" : newMdns;

    cfgMinBattPct = constrain(server.arg("minbp").toInt(), 0, 100);
    cfgMaxInvTemp = constrain(server.arg("maxit").toInt(), 0, 120);
    cfgMaxLoadW   = constrain(server.arg("maxlw").toInt(), 0, 20000);
    cfgUseEma     = (server.arg("ema") == "1");

    saveSettings();
    server.send(200, "application/json", "{\"ok\":true}");
    pendingReboot = true;
    rebootAtMs    = millis() + 1200UL;
  });

  server.on("/api/reboot", HTTP_POST, []() {
    server.send(200, "application/json", "{\"ok\":true}");
    pendingReboot = true;
    rebootAtMs    = millis() + 800UL;
  });

  server.on("/api/resetwifi", HTTP_POST, []() {
    clearWifiSettings();
    server.send(200, "application/json", "{\"ok\":true}");
    pendingReboot = true;
    rebootAtMs    = millis() + 1000UL;
  });

  if (!apMode) {
    server.on("/api/mapping", HTTP_GET, []() {
      JsonDocument doc;
      doc["lang"] = cfgLang;
      JsonArray items = doc["items"].to<JsonArray>();
      for (int i = 0; i < M_COUNT; i++) {
        JsonObject o = items.add<JsonObject>();
        o["key"]     = METRIC_KEYS[i];
        o["target"]  = routeTarget[i];
        o["current"] = String(getMetricValue((MetricId)i), 1);
      }
      String out;
      serializeJson(doc, out);
      server.send(200, "application/json", out);
    });

    server.on("/api/mapping", HTTP_POST, []() {
      for (int i = 0; i < M_COUNT; i++) {
        if (server.hasArg(METRIC_KEYS[i])) {
          String v = server.arg(METRIC_KEYS[i]);
          v.trim();
          if (!v.isEmpty()) routeTarget[i] = v;
        }
      }
      saveRoutes();
      lastLux1 = lastLux2 = -1.0;
      lastTemp1 = lastTemp2 = -999.0;
      lastHum1 = lastHum2 = -1.0;
      lastSw1 = lastSw2 = -1;
      syncMatter(true);
      server.send(200, "application/json", "{\"ok\":true}");
    });

    server.on("/api/mapping/reset", HTTP_POST, []() {
      setDefaultRoutes();
      saveRoutes();
      lastLux1 = lastLux2 = -1.0;
      lastTemp1 = lastTemp2 = -999.0;
      lastHum1 = lastHum2 = -1.0;
      lastSw1 = lastSw2 = -1;
      syncMatter(true);
      server.send(200, "application/json", "{\"ok\":true}");
    });

    server.on("/api/history", HTTP_GET, []() {
      JsonDocument doc;
      JsonArray aBp = doc["bp"].to<JsonArray>();
      JsonArray aLw = doc["lw"].to<JsonArray>();
      JsonArray aPv = doc["pv"].to<JsonArray>();
      uint8_t start = (histCount < HIST_LEN) ? 0 : histIdx;
      for (uint8_t i = 0; i < histCount; i++) {
        uint8_t idx = (start + i) % HIST_LEN;
        aBp.add(histBp[idx]);
        aLw.add(histLw[idx]);
        aPv.add(histPv[idx]);
      }
      String out;
      serializeJson(doc, out);
      server.send(200, "application/json", out);
    });

    server.on("/api/live", HTTP_GET, []() {
      updateActiveAlerts();
      JsonDocument doc;
      doc["lang"]  = cfgLang;
      doc["src"]   = cfgSource;
      doc["ws"]    = inv.wsConnected;
      doc["inv"]   = inv.invConnected;
      doc["pr"]    = inv.protocol;
      doc["host"]  = cfgSolarHost;
      doc["ssid"]  = WiFi.SSID();
      doc["md"]    = inv.mode;
      doc["bv"]    = inv.battVolt;
      doc["bp"]    = inv.battPct;
      doc["bc"]    = inv.battChgA;
      doc["bd"]    = inv.battDisA;
      doc["bnw"]   = inv.battNetW;
      doc["scov"]  = inv.solarCovPct;
      doc["gv"]    = inv.gridVolt;
      doc["gf"]    = inv.gridFreq;
      doc["ov"]    = inv.outVolt;
      doc["of"]    = inv.outFreq;
      doc["lw"]    = inv.outWatt;
      doc["lva"]   = inv.outVA;
      doc["lp"]    = inv.outPct;
      doc["pvw"]   = inv.pvTotalW;
      doc["p1v"]   = inv.pv1V;
      doc["p1a"]   = inv.pv1A;
      doc["p1w"]   = inv.pv1W;
      doc["p2v"]   = inv.pv2V;
      doc["p2a"]   = inv.pv2A;
      doc["p2w"]   = inv.pv2W;
      doc["it"]    = inv.invTemp;
      doc["et"]    = inv.espTemp;
      doc["t0"]    = inv.dsTemp0;
      doc["t1"]    = inv.dsTemp1;
      doc["fc"]    = inv.faultCode;
      doc["wc"]    = inv.warningCode;
      doc["ab"]    = inv.alertLowBatt;
      doc["at"]    = inv.alertHiTemp;
      doc["al"]    = inv.alertHiLoad;
      doc["mc"]    = Matter.isDeviceCommissioned();
      doc["mcode"] = Matter.getManualPairingCode();
      doc["mqr"]   = Matter.getOnboardingQRCodeUrl();
      doc["age"]   = (inv.lastMsgMs > 0) ? (int)((millis() - inv.lastMsgMs) / 1000UL) : -1;
      doc["up"]    = (uint32_t)(millis() / 1000UL);
      doc["heap"]  = (uint32_t)(ESP.getFreeHeap() / 1024UL);
      String out;
      serializeJson(doc, out);
      server.send(200, "application/json", out);
    });

    server.on("/api/decommission", HTTP_POST, []() {
      server.send(200, "application/json", "{\"ok\":true}");
      delay(200);
      Matter.decommission();
    });
  }

  server.begin();
}

bool tryConnectWifi(const String& ssid, const String& pass, uint32_t timeoutMs) {
  if (ssid.isEmpty()) return false;
  WiFi.disconnect(true);
  delay(100);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(ssid.c_str(), pass.c_str());
  Serial.print("[WiFi] Connecting to ");
  Serial.print(ssid);
  uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && (millis() - t0) < timeoutMs) {
    delay(400);
    Serial.print(".");
  }
  Serial.println();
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
  Serial.println("\n[AP] Setup Mode Active -> Solar2Matter-Setup");
}

void checkBootButton() {
  static uint32_t pressStart = 0;
  if (digitalRead(BTN_BOOT_PIN) == LOW) {
    if (pressStart == 0) pressStart = millis();
    if (millis() - pressStart >= 5000UL) {
      Serial.println("[BTN] 5s hold -> Resetting WiFi to AP Mode");
      clearWifiSettings();
      delay(300);
      ESP.restart();
    }
  } else {
    pressStart = 0;
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(BTN_BOOT_PIN, INPUT_PULLUP);
  delay(800);

  loadSettings();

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
    Serial.println("[WiFi] All networks failed -> Fallback to Setup AP");
    startAccessPoint();
    return;
  }

  Serial.print("[WiFi] Connected! IP: http://");
  Serial.println(WiFi.localIP());

  if (MDNS.begin(cfgHostName.c_str())) {
    MDNS.addService("http", "tcp", 80);
    Serial.printf("[mDNS] http://%s.local\n", cfgHostName.c_str());
  }

  // تهيئة حساسات Matter الثمانية
  lux1.begin(0.0);
  lux2.begin(0.0);
  temp1.begin(25.0);
  temp2.begin(25.0);
  hum1.begin(50.0);
  hum2.begin(50.0);
  sw1.begin(false);
  sw2.begin(false);
  Matter.begin();
  matterStarted = true;

  setupWebServer();

  lastWifiOkMs     = millis();
  lastWsActivityMs = millis();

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

  if (pendingReboot && millis() >= rebootAtMs) {
    ESP.restart();
  }

  if (apMode) {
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
  sampleHistory();
  syncMatter(false);

  if (cfgSource == "serial") {
    pollSerialInverter();
  } else {
    webSocket.loop();
  }

  server.handleClient();
}