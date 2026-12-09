#pragma once
/*
 * config.h — Pinouts (XIAO ESP32-S3 / C6), Data Structs, NVS Storage & 8 Matter Slots
 * تعريف الأرجل والهياكل وحفظ الإعدادات وبطاقات Matter الثمانية في NVS
 */

// ===== تحديد اللوحة والأرجل تلقائياً (XIAO ESP32-S3 و XIAO ESP32-C6) =====
#if defined(CONFIG_IDF_TARGET_ESP32S3)
  constexpr int      INV_TX_PIN     = 43; // D6 (GPIO43) -> MAX3232 RXD
  constexpr int      INV_RX_PIN     = 44; // D7 (GPIO44) -> MAX3232 TXD
  constexpr int      BTN_BOOT_PIN   = 0;  // BOOT
  constexpr int      LED_USER_PIN   = 21; // User LED (Active LOW)
  constexpr int      LED_MATTER_PIN = 1;  // D0 (GPIO1)
  constexpr int      LED_BATT_PIN   = 2;  // D1 (GPIO2)
  constexpr int      LED_LOAD_PIN   = 3;  // D2 (GPIO3)
  constexpr int      OLED_SDA_PIN   = 5;  // D4 (GPIO5)
  constexpr int      OLED_SCL_PIN   = 6;  // D5 (GPIO6)
  const char* const  BOARD_TAG      = "XIAO ESP32-S3";
#else
  constexpr int      INV_TX_PIN     = 16; // D6 (GPIO16) -> MAX3232 RXD
  constexpr int      INV_RX_PIN     = 17; // D7 (GPIO17) -> MAX3232 TXD
  constexpr int      BTN_BOOT_PIN   = 9;  // BOOT
  constexpr int      LED_USER_PIN   = 15; // User LED (Active LOW)
  constexpr int      LED_MATTER_PIN = 0;  // D0 (GPIO0)
  constexpr int      LED_BATT_PIN   = 1;  // D1 (GPIO1)
  constexpr int      LED_LOAD_PIN   = 2;  // D2 (GPIO2)
  constexpr int      OLED_SDA_PIN   = 22; // D4 (GPIO22)
  constexpr int      OLED_SCL_PIN   = 23; // D5 (GPIO23)
  const char* const  BOARD_TAG      = "XIAO ESP32-C6";
#endif

// ===== ثوابت الاستقرار والتوقيت =====
constexpr uint32_t AP_RETRY_REBOOT_MS = 180000UL;
constexpr uint32_t INV_OFF_TIMEOUT_MS = 8000UL;
constexpr uint32_t WARN_HOLD_MS       = 15000UL;
constexpr uint32_t WS_RECONNECT_MS    = 90000UL;
constexpr uint32_t WS_REBOOT_MS       = 360000UL;
constexpr uint32_t WIFI_REBOOT_MS     = 300000UL;
constexpr uint32_t HIST_INTERVAL_MS   = 10000UL;
constexpr uint8_t  HIST_LEN           = 30;
constexpr uint32_t KWH_SAVE_MS        = 900000UL;
constexpr uint8_t  SLOT_COUNT         = 8;
constexpr uint8_t  MAX_SAT_NODES      = 6;
constexpr uint32_t SAT_OFFLINE_MS     = 15000UL;

// ===== كائنات النظام الأساسية =====
HardwareSerial   InvSerial(1);
WebSocketsClient webSocket;
WebServer        server(80);
DNSServer        dnsServer;
Preferences      prefs;
WiFiClient       mqttNetClient;

// ===== المتغيرات الـ 21 القابلة للربط ببطاقات Matter الثمانية =====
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
  M_WEATHER_T,
  M_CLOUD_PCT,
  M_SOLAR_RAD,
  M_COUNT
};

enum SlotKind : uint8_t {
  SK_TEMP = 0,
  SK_HUM  = 1,
  SK_SW   = 2,
  SK_LUX  = 3
};

struct SlotConfig {
  uint8_t kind;     // SlotKind
  uint8_t metric;   // MetricId (0 .. M_COUNT-1)
  uint8_t scaleIdx; // 0: x1, 1: /10, 2: /1000
  char    label[24];
};

// ===== بيانات الإنفرتر الحية =====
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

  double   pvKwhToday   = 0.0;
  double   loadKwhToday = 0.0;
  uint32_t lastEnergyMs = 0;
  uint32_t lastKwhSaveMs= 0;
  int      battEstMin   = 0;
} inv;

// ===== بيانات الطقس الحية (Open-Meteo HTTP) =====
struct WeatherData {
  bool     valid         = false;
  uint32_t lastFetchMs   = 0;
  float    tempC         = 0.0f;
  int      humidity      = 0;
  int      cloudPct      = 0;
  float    solarRadWm2   = 0.0f;
  int      wmoCode       = -1;
  float    tmrwMaxC      = 0.0f;
  float    tmrwMinC      = 0.0f;
  int      tmrwCloudPct  = 0;
  float    tmrwRadMj     = 0.0f;
  int      tmrwWmoCode   = -1;
} wx;

// ===== الإعدادات المحفوظة في NVS =====
String   cfgLang         = "ar";
String   cfgSource       = "ws";
uint16_t cfgPollMs       = 1000;
String   cfgSsid         = "";
String   cfgPass         = "";
String   cfgSsid2        = "";
String   cfgPass2        = "";

bool     cfgStaticEn     = false;
String   cfgStaticIp     = "192.168.10.100";
String   cfgGateway      = "192.168.10.1";
String   cfgSubnet       = "255.255.255.0";
String   cfgDns          = "192.168.10.1";

String   cfgSolarHost    = "192.168.10.4";
uint16_t cfgSolarPort    = 80;
String   cfgSolarPath    = "/ws-status";
String   cfgHostName     = "solar2matter";

int      cfgMinBattPct   = 25;
int      cfgMaxInvTemp   = 65;
int      cfgMaxLoadW     = 3500;
float    cfgBattCapKwh   = 10.0f;
bool     cfgUseEma       = true;

bool     cfgMqttEn       = false;
String   cfgMqttHost     = "192.168.10.4";
uint16_t cfgMqttPort     = 1883;
String   cfgMqttUser     = "";
String   cfgMqttPass     = "";
String   cfgMqttTopic    = "solar2matter/status";
uint16_t cfgMqttSec      = 5;

bool     cfgOledEn       = true;
bool     cfgLedEn        = true;
uint8_t  cfgBattLeds     = 12;
uint8_t  cfgLoadLeds     = 12;
uint8_t  cfgLedBright    = 35;
bool     cfgLedNightDim  = true;

// إعدادات الطقس (Open-Meteo - حلب افتراضياً)
bool     cfgWxEn         = true;
float    cfgWxLat        = 36.2021f;
float    cfgWxLon        = 37.1343f;
uint16_t cfgWxMin        = 20; // تحديث كل 20 دقيقة

// إعدادات العقد الطرفية وفصل الأحمال التلقائي
bool     cfgSatEn        = true;
bool     cfgSatAutoShed  = false;
uint8_t  cfgSatShedBatt  = 30;
uint8_t  cfgSatRestBatt  = 55;
uint16_t cfgSatShedLoadW = 3200;
bool     cfgSatGlobalRel = false;

// إعدادات شبكة الطوارئ (Emergency AP)
bool     cfgEmgEn        = true;
String   cfgEmgSsid      = "Solar2Matter-EMG";
String   cfgEmgPass      = "12345678";
uint16_t cfgEmgDelaySec  = 25;
const IPAddress EMG_AP_IP(192, 168, 50, 1);
const IPAddress EMG_AP_GW(192, 168, 50, 1);
const IPAddress EMG_AP_SN(255, 255, 255, 0);

// ===== متغيرات الحالة المشتركة =====
SlotConfig cfgSlots[SLOT_COUNT];
uint16_t   slotEpIds[SLOT_COUNT]        = {0};
double     slotLastVal[SLOT_COUNT]      = {0};
bool       slotHasInit[SLOT_COUNT]      = {false};
uint32_t   slotLastSentMs[SLOT_COUNT]   = {0};
uint32_t   slotLastReachMs[SLOT_COUNT]  = {0};
bool       slotReachPending[SLOT_COUNT] = {false};
bool       prevMatterComm               = false;

uint32_t gMatterPin      = 0;
uint16_t gMatterDisc     = 0;
char     gMatterSer[24]  = {0};

bool     apMode            = false;
bool     matterStarted     = false;
uint32_t apStartMs         = 0;
bool     emgApActive       = false;
uint32_t wifiLostAtMs      = 0;
uint32_t wifiRecoveredAtMs = 0;
uint32_t lastStaRetryMs    = 0;
bool     prevWifiConnected = false;

uint16_t histBp[HIST_LEN];
uint16_t histLw[HIST_LEN];
uint16_t histPv[HIST_LEN];
uint8_t  histIdx    = 0;
uint8_t  histCount  = 0;
uint32_t lastHistMs = 0;

uint32_t lastMatterMs     = 0;
uint8_t  rrSlot           = 0;
uint32_t lastWifiOkMs     = 0;
uint32_t lastWsActivityMs = 0;
uint32_t lastWsKickMs     = 0;

bool     mqttConnected    = false;
uint32_t lastMqttTryMs    = 0;
uint32_t lastMqttPubMs    = 0;
uint32_t lastMqttPingMs   = 0;

bool     pendingReboot    = false;
uint32_t rebootAtMs       = 0;

// ===== دوال التحجيم والحالة الأساسية =====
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
    case M_WEATHER_T:  return wx.valid ? wx.tempC : -99.0f;
    case M_CLOUD_PCT:  return wx.valid ? (float)wx.cloudPct : 0.0f;
    case M_SOLAR_RAD:  return wx.valid ? wx.solarRadWm2 : 0.0f;
    default:           return 0.0f;
  }
}

float applySlotScale(float raw, uint8_t scaleIdx) {
  if (scaleIdx == 1) return raw / 10.0f;
  if (scaleIdx == 2) return raw / 1000.0f;
  return raw;
}

bool computeSatelliteRelayCommand() {
  if (!cfgSatAutoShed) return cfgSatGlobalRel;
  if (!inv.invConnected) return false;
  bool noGrid = !hasGridPowerNow();
  int loadRestoreW = (cfgSatShedLoadW > 200) ? ((int)cfgSatShedLoadW - 200) : (int)cfgSatShedLoadW;
  bool loadSafe = (cfgSatShedLoadW == 0) || (inv.outWatt <= loadRestoreW);
  if (noGrid && inv.battPct > 0 && inv.battPct <= (int)cfgSatShedBatt) {
    cfgSatGlobalRel = false;
  } else if (cfgSatShedLoadW > 0 && inv.outWatt >= (int)cfgSatShedLoadW) {
    cfgSatGlobalRel = false;
  } else if (loadSafe && (!noGrid || inv.battPct >= (int)cfgSatRestBatt)) {
    cfgSatGlobalRel = true;
  }
  return cfgSatGlobalRel;
}

// ===== إدارة بطاقات Matter الثمانية (NVS) =====
void setDefaultSlots() {
  cfgSlots[0] = { SK_LUX,  M_PV_W,      0, "Solar PV" };
  cfgSlots[1] = { SK_LUX,  M_LOAD_W,    0, "Home Load" };
  cfgSlots[2] = { SK_TEMP, M_BATT_V,    0, "Battery V" };
  cfgSlots[3] = { SK_TEMP, M_GRID_V,    0, "Grid V" };
  cfgSlots[4] = { SK_HUM,  M_BATT_PCT,  0, "Battery %" };
  cfgSlots[5] = { SK_HUM,  M_SOLAR_COV, 0, "Solar Cov %" };
  cfgSlots[6] = { SK_SW,   M_GRID_ON,   0, "Grid Power" };
  cfgSlots[7] = { SK_SW,   M_BATT_MODE, 0, "Battery Mode" };
}

void applySlotPreset(const String& preset) {
  if (preset == "all_temp") {
    const uint8_t ms[8] = { M_INV_T, M_WEATHER_T, M_BATT_V, M_GRID_V, M_PV1_V, M_PV1_W, M_PV_W, M_LOAD_W };
    const uint8_t sc[8] = { 0, 0, 0, 0, 0, 2, 2, 2 };
    const char* ls[8]   = { "Inv Temp", "Out Temp", "Batt V", "Grid V", "PV1 V", "PV1 kW", "Solar kW", "Load kW" };
    for (int i = 0; i < 8; i++) { cfgSlots[i].kind = SK_TEMP; cfgSlots[i].metric = ms[i]; cfgSlots[i].scaleIdx = sc[i]; strlcpy(cfgSlots[i].label, ls[i], sizeof(cfgSlots[i].label)); }
  } else if (preset == "all_hum") {
    const uint8_t ms[8] = { M_BATT_PCT, M_SOLAR_COV, M_LOAD_PCT, M_CLOUD_PCT, M_BATT_PCT, M_SOLAR_COV, M_LOAD_PCT, M_CLOUD_PCT };
    const char* ls[8]   = { "Batt %", "Solar Cov %", "Load %", "Clouds %", "Batt % 2", "Solar % 2", "Load % 2", "Clouds 2" };
    for (int i = 0; i < 8; i++) { cfgSlots[i].kind = SK_HUM; cfgSlots[i].metric = ms[i]; cfgSlots[i].scaleIdx = 0; strlcpy(cfgSlots[i].label, ls[i], sizeof(cfgSlots[i].label)); }
  } else if (preset == "all_sw") {
    const uint8_t ms[8] = { M_GRID_ON, M_BATT_MODE, M_GRID_ON, M_BATT_MODE, M_GRID_ON, M_BATT_MODE, M_GRID_ON, M_BATT_MODE };
    const char* ls[8]   = { "Grid ON", "Batt Mode", "Grid SW 2", "Batt SW 2", "Grid SW 3", "Batt SW 3", "Grid SW 4", "Batt SW 4" };
    for (int i = 0; i < 8; i++) { cfgSlots[i].kind = SK_SW; cfgSlots[i].metric = ms[i]; cfgSlots[i].scaleIdx = 0; strlcpy(cfgSlots[i].label, ls[i], sizeof(cfgSlots[i].label)); }
  } else if (preset == "all_watt") {
    const uint8_t ms[8] = { M_PV_W, M_LOAD_W, M_BATT_ABS_W, M_BATT_NET_W, M_PV1_W, M_SOLAR_RAD, M_PV_W, M_LOAD_W };
    const char* ls[8]   = { "Solar W", "Load W", "Batt Abs W", "Batt Net W", "PV1 W", "Sun W/m2", "Solar W 2", "Load W 2" };
    for (int i = 0; i < 8; i++) { cfgSlots[i].kind = SK_LUX; cfgSlots[i].metric = ms[i]; cfgSlots[i].scaleIdx = 0; strlcpy(cfgSlots[i].label, ls[i], sizeof(cfgSlots[i].label)); }
  } else {
    setDefaultSlots();
  }
}

void loadSlotsFromNvs() {
  setDefaultSlots();
  prefs.begin("s2m_slots", true);
  for (uint8_t i = 0; i < SLOT_COUNT; i++) {
    char kKind[12], kMet[12], kSc[12], kLbl[12];
    snprintf(kKind, sizeof(kKind), "sk_%u", i);
    snprintf(kMet,  sizeof(kMet),  "sm_%u", i);
    snprintf(kSc,   sizeof(kSc),   "ss_%u", i);
    snprintf(kLbl,  sizeof(kLbl),  "sl_%u", i);
    cfgSlots[i].kind     = (uint8_t)constrain((int)prefs.getUChar(kKind, cfgSlots[i].kind), 0, 3);
    cfgSlots[i].metric   = (uint8_t)constrain((int)prefs.getUChar(kMet,  cfgSlots[i].metric), 0, (int)M_COUNT - 1);
    cfgSlots[i].scaleIdx = (uint8_t)constrain((int)prefs.getUChar(kSc,   cfgSlots[i].scaleIdx), 0, 2);
    String lbl = prefs.getString(kLbl, cfgSlots[i].label);
    lbl.trim();
    if (!lbl.isEmpty()) strlcpy(cfgSlots[i].label, lbl.c_str(), sizeof(cfgSlots[i].label));
  }
  prefs.end();
}

void saveSlotsToNvs() {
  prefs.begin("s2m_slots", false);
  for (uint8_t i = 0; i < SLOT_COUNT; i++) {
    char kKind[12], kMet[12], kSc[12], kLbl[12];
    snprintf(kKind, sizeof(kKind), "sk_%u", i);
    snprintf(kMet,  sizeof(kMet),  "sm_%u", i);
    snprintf(kSc,   sizeof(kSc),   "ss_%u", i);
    snprintf(kLbl,  sizeof(kLbl),  "sl_%u", i);
    prefs.putUChar(kKind, cfgSlots[i].kind);
    prefs.putUChar(kMet,  cfgSlots[i].metric);
    prefs.putUChar(kSc,   cfgSlots[i].scaleIdx);
    prefs.putString(kLbl, cfgSlots[i].label);
  }
  prefs.end();
}

// ===== تحميل وحفظ الإعدادات (NVS) =====
void saveEnergyToNvs() {
  prefs.begin("s2m_nrg", false);
  prefs.putDouble("pvkwh", inv.pvKwhToday);
  prefs.putDouble("ldkwh", inv.loadKwhToday);
  prefs.end();
  inv.lastKwhSaveMs = millis();
}

void resetEnergyCounters() {
  inv.pvKwhToday   = 0.0;
  inv.loadKwhToday = 0.0;
  saveEnergyToNvs();
}

void loadSettings() {
  prefs.begin("s2m_cfg", true);
  cfgLang         = prefs.getString("lang", "ar");
  cfgSource       = prefs.getString("src", "ws");
  cfgPollMs       = prefs.getUShort("poll", 1000);
  cfgSsid         = prefs.getString("ssid", "");
  cfgPass         = prefs.getString("pass", "");
  cfgSsid2        = prefs.getString("ssid2", "");
  cfgPass2        = prefs.getString("pass2", "");

  cfgStaticEn     = prefs.getBool("stip_en", false);
  cfgStaticIp     = prefs.getString("stip", "192.168.10.100");
  cfgGateway      = prefs.getString("stgw", "192.168.10.1");
  cfgSubnet       = prefs.getString("stsn", "255.255.255.0");
  cfgDns          = prefs.getString("stdns", "192.168.10.1");

  cfgSolarHost    = prefs.getString("host", "192.168.10.4");
  cfgSolarPort    = prefs.getUShort("port", 80);
  cfgSolarPath    = prefs.getString("path", "/ws-status");
  cfgHostName     = prefs.getString("mdns", "solar2matter");

  cfgMinBattPct   = prefs.getInt("minbp", 25);
  cfgMaxInvTemp   = prefs.getInt("maxit", 65);
  cfgMaxLoadW     = prefs.getInt("maxlw", 3500);
  cfgBattCapKwh   = prefs.getFloat("bcap", 10.0f);
  cfgUseEma       = prefs.getBool("ema", true);

  cfgMqttEn       = prefs.getBool("mq_en", false);
  cfgMqttHost     = prefs.getString("mq_host", "192.168.10.4");
  cfgMqttPort     = prefs.getUShort("mq_port", 1883);
  cfgMqttUser     = prefs.getString("mq_user", "");
  cfgMqttPass     = prefs.getString("mq_pass", "");
  cfgMqttTopic    = prefs.getString("mq_top", "solar2matter/status");
  cfgMqttSec      = prefs.getUShort("mq_sec", 5);

  cfgOledEn       = prefs.getBool("oled_en", true);
  cfgLedEn        = prefs.getBool("led_en", true);
  cfgBattLeds     = prefs.getUChar("bled_n", 12);
  cfgLoadLeds     = prefs.getUChar("lled_n", 12);
  cfgLedBright    = prefs.getUChar("led_br", 35);
  cfgLedNightDim  = prefs.getBool("led_nd", true);

  cfgWxEn         = prefs.getBool("wx_en", true);
  cfgWxLat        = prefs.getFloat("wx_lat", 36.2021f);
  cfgWxLon        = prefs.getFloat("wx_lon", 37.1343f);
  cfgWxMin        = prefs.getUShort("wx_min", 20);

  cfgSatEn        = prefs.getBool("sat_en", true);
  cfgSatAutoShed  = prefs.getBool("sat_as", false);
  cfgSatShedBatt  = prefs.getUChar("sat_sb", 30);
  cfgSatRestBatt  = prefs.getUChar("sat_rb", 55);
  cfgSatShedLoadW = prefs.getUShort("sat_sl", 3200);

  cfgEmgEn        = prefs.getBool("emg_en", true);
  cfgEmgSsid      = prefs.getString("emg_ss", "Solar2Matter-EMG");
  cfgEmgPass      = prefs.getString("emg_pw", "12345678");
  cfgEmgDelaySec  = prefs.getUShort("emg_dl", 25);
  prefs.end();

  loadSlotsFromNvs();

  prefs.begin("s2m_nrg", true);
  inv.pvKwhToday   = prefs.getDouble("pvkwh", 0.0);
  inv.loadKwhToday = prefs.getDouble("ldkwh", 0.0);
  prefs.end();

  if (cfgLang != "en") cfgLang = "ar";
  if (cfgSource != "serial") cfgSource = "ws";
  cfgPollMs = constrain((int)cfgPollMs, 300, 5000);
  cfgSsid.trim(); cfgSsid2.trim();
  cfgStaticIp.trim(); cfgGateway.trim(); cfgSubnet.trim(); cfgDns.trim();
  cfgSolarHost.trim(); cfgSolarPath.trim(); cfgHostName.trim();
  cfgMqttHost.trim(); cfgMqttTopic.trim(); cfgEmgSsid.trim();
  if (cfgSolarHost.isEmpty()) cfgSolarHost = "192.168.10.4";
  if (cfgSolarPort == 0) cfgSolarPort = 80;
  if (cfgSolarPath.isEmpty()) cfgSolarPath = "/ws-status";
  if (!cfgSolarPath.startsWith("/")) cfgSolarPath = "/" + cfgSolarPath;
  if (cfgHostName.isEmpty()) cfgHostName = "solar2matter";
  if (cfgBattCapKwh < 0.5f || cfgBattCapKwh > 200.0f) cfgBattCapKwh = 10.0f;
  if (cfgMqttPort == 0) cfgMqttPort = 1883;
  if (cfgMqttTopic.isEmpty()) cfgMqttTopic = "solar2matter/status";
  cfgMqttSec      = constrain((int)cfgMqttSec, 2, 300);
  if (cfgEmgSsid.isEmpty()) cfgEmgSsid = "Solar2Matter-EMG";
  cfgEmgDelaySec  = (uint16_t)constrain((int)cfgEmgDelaySec, 10, 300);
  cfgBattLeds     = (uint8_t)constrain((int)cfgBattLeds, 1, 60);
  cfgLoadLeds     = (uint8_t)constrain((int)cfgLoadLeds, 1, 60);
  cfgLedBright    = (uint8_t)constrain((int)cfgLedBright, 5, 100);
  cfgWxMin        = (uint16_t)constrain((int)cfgWxMin, 5, 120);
  if (isnan(cfgWxLat) || cfgWxLat < -90.0f || cfgWxLat > 90.0f) cfgWxLat = 36.2021f;
  if (isnan(cfgWxLon) || cfgWxLon < -180.0f || cfgWxLon > 180.0f) cfgWxLon = 37.1343f;
  cfgSatShedBatt  = (uint8_t)constrain((int)cfgSatShedBatt, 5, 95);
  cfgSatRestBatt  = (uint8_t)constrain((int)cfgSatRestBatt, (int)cfgSatShedBatt + 5, 100);
  cfgSatShedLoadW = (uint16_t)constrain((int)cfgSatShedLoadW, 200, 20000);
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

  prefs.putBool("stip_en", cfgStaticEn);
  prefs.putString("stip", cfgStaticIp);
  prefs.putString("stgw", cfgGateway);
  prefs.putString("stsn", cfgSubnet);
  prefs.putString("stdns", cfgDns);

  prefs.putString("host", cfgSolarHost);
  prefs.putUShort("port", cfgSolarPort);
  prefs.putString("path", cfgSolarPath);
  prefs.putString("mdns", cfgHostName);

  prefs.putInt("minbp", cfgMinBattPct);
  prefs.putInt("maxit", cfgMaxInvTemp);
  prefs.putInt("maxlw", cfgMaxLoadW);
  prefs.putFloat("bcap", cfgBattCapKwh);
  prefs.putBool("ema", cfgUseEma);

  prefs.putBool("mq_en", cfgMqttEn);
  prefs.putString("mq_host", cfgMqttHost);
  prefs.putUShort("mq_port", cfgMqttPort);
  prefs.putString("mq_user", cfgMqttUser);
  prefs.putString("mq_pass", cfgMqttPass);
  prefs.putString("mq_top", cfgMqttTopic);
  prefs.putUShort("mq_sec", cfgMqttSec);

  prefs.putBool("oled_en", cfgOledEn);
  prefs.putBool("led_en", cfgLedEn);
  prefs.putUChar("bled_n", cfgBattLeds);
  prefs.putUChar("lled_n", cfgLoadLeds);
  prefs.putUChar("led_br", cfgLedBright);
  prefs.putBool("led_nd", cfgLedNightDim);

  prefs.putBool("wx_en", cfgWxEn);
  prefs.putFloat("wx_lat", cfgWxLat);
  prefs.putFloat("wx_lon", cfgWxLon);
  prefs.putUShort("wx_min", cfgWxMin);

  prefs.putBool("sat_en", cfgSatEn);
  prefs.putBool("sat_as", cfgSatAutoShed);
  prefs.putUChar("sat_sb", cfgSatShedBatt);
  prefs.putUChar("sat_rb", cfgSatRestBatt);
  prefs.putUShort("sat_sl", cfgSatShedLoadW);

  prefs.putBool("emg_en", cfgEmgEn);
  prefs.putString("emg_ss", cfgEmgSsid);
  prefs.putString("emg_pw", cfgEmgPass);
  prefs.putUShort("emg_dl", cfgEmgDelaySec);
  prefs.end();
}

void saveLangOnly() {
  prefs.begin("s2m_cfg", false);
  prefs.putString("lang", cfgLang);
  prefs.end();
}

void clearWifiSettings() {
  prefs.begin("s2m_cfg", false);
  prefs.putString("ssid", "");
  prefs.putString("pass", "");
  prefs.putString("ssid2", "");
  prefs.putString("pass2", "");
  prefs.putBool("stip_en", false);
  prefs.end();
}
