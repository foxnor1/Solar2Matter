#pragma once
/*
 * sat_storage.h — Settings & Telemetry State (NVS on ESP32 / EEPROM JSON on ESP8266)
 * حفظ إعدادات العقدة وحالتها (NVS على ESP32 و EEPROM JSON على ESP8266)
 */

// ===== الإعدادات المحفوظة =====
String   cfgLang         = "ar";
String   cfgNodeName     = "Node-1";
uint8_t  cfgNodeRole     = DEFAULT_ROLE; // 0 = LEDs+Relays | 1 = LEDs | 2 = Relays/Meter
String   cfgSsid         = "";
String   cfgPass         = "";
String   cfgMasterHost   = "192.168.10.100";
uint16_t cfgMasterPort   = 80;
uint16_t cfgPollMs       = 1500;

bool     cfgStaticEn     = false;
String   cfgStaticIp     = "192.168.10.120";
String   cfgGateway      = "192.168.10.1";
String   cfgSubnet       = "255.255.255.0";
String   cfgDns          = "192.168.10.1";

bool     cfgEmgEn        = true;
String   cfgEmgSsid      = "Solar2Matter-EMG";
String   cfgEmgPass      = "12345678";
String   cfgEmgHost      = "192.168.50.1";

bool     cfgOledEn       = (USE_SAT_OLED == 1);
bool     cfgLedEn        = (USE_SAT_LEDS == 1);
uint8_t  cfgStrip1Mode   = 0;
uint8_t  cfgStrip2Mode   = 1;
uint8_t  cfgStrip1Leds   = 12;
uint8_t  cfgStrip2Leds   = 12;
uint8_t  cfgLedBright    = 40;
bool     cfgNightDim     = true;
uint16_t cfgMaxSolarW    = 3360;

// الريليهات، الحماية المحلية، ومعايرة CSE7761
bool     cfgRelayEn      = true;
bool     cfgRelayActLow  = DEFAULT_ACTLO;
bool     cfgFailSafeOn   = false;
bool     cfgFollowMaster = false; // false = تحكم مستقل من الماستر/المفتاح/الويب | true = R1 يتبع الفصل الجماعي للماستر
uint8_t  cfgRel2MinBatt  = 35;
uint8_t  cfgRel2RestBatt = 55;
uint16_t cfgCh1MaxW      = 2200;  // حماية حمل زائد للمخرج 1 (0 = تعطيل)
uint16_t cfgCh2MaxW      = 2200;  // حماية حمل زائد للمخرج 2 (0 = تعطيل)
float    cfgCalV         = 1.000f;
float    cfgCalI1        = 1.000f;
float    cfgCalI2        = 1.000f;

// ===== بيانات الماستر الحية =====
struct MasterTelemetry {
  bool     online       = false;
  bool     invConnected = false;
  uint32_t lastOkMs     = 0;
  String   mode         = "-";
  int      battPct      = 0;
  float    battVolt     = 0.0f;
  float    battNetW     = 0.0f;
  float    pvW          = 0.0f;
  int      loadW        = 0;
  int      maxLoadW     = 3500;
  int      minBattPct   = 25;
  bool     gridOn       = false;
  bool     masterRelCmd = false;
  bool     autoShed     = false;
} mData;

// ===== بيانات شريحة قياس الطاقة CSE7761 =====
struct MeterData {
  bool     ready  = false;
  float    volt   = 0.0f;
  float    freq   = 0.0f;
  float    i1     = 0.0f;
  float    w1     = 0.0f;
  float    i2     = 0.0f;
  float    w2     = 0.0f;
  uint32_t lastMs = 0;
} meter;

// ===== متغيرات الحالة =====
bool     apMode             = false;
bool     onEmergencyLink    = false;
uint32_t apStartMs          = 0;
uint32_t lastSyncMs         = 0;
uint32_t lastStripMs        = 0;
uint32_t primaryFailSinceMs = 0;
uint32_t lastEmgProbeMs     = 0;

bool     relay1State        = false;
bool     relay2State        = false;
bool     ovl1Tripped        = false;
bool     ovl2Tripped        = false;
uint32_t lastMasterCmdSeq   = 0;
bool     urgentReportNeeded = false;
float    lastReportedW1     = 0.0f;
float    lastReportedW2     = 0.0f;

bool     pendingReboot      = false;
uint32_t rebootAtMs         = 0;

inline const String& activeMasterHost() {
  return onEmergencyLink ? cfgEmgHost : cfgMasterHost;
}

void sanitizeSettings() {
  if (cfgLang != "en") cfgLang = "ar";
  cfgSsid.trim(); cfgMasterHost.trim(); cfgEmgSsid.trim(); cfgEmgHost.trim();
  cfgStaticIp.trim(); cfgGateway.trim(); cfgSubnet.trim(); cfgDns.trim();
  cfgNodeName.trim();
  if (cfgNodeName.isEmpty())   cfgNodeName   = "Node-1";
  if (cfgMasterHost.isEmpty()) cfgMasterHost = "192.168.10.100";
  if (cfgEmgSsid.isEmpty())    cfgEmgSsid    = "Solar2Matter-EMG";
  if (cfgEmgHost.isEmpty())    cfgEmgHost    = "192.168.50.1";
  if (cfgMasterPort == 0)      cfgMasterPort = 80;
  cfgPollMs     = (uint16_t)constrain((int)cfgPollMs, 500, 10000);
  cfgStrip1Leds = (uint8_t)constrain((int)cfgStrip1Leds, 1, 60);
  cfgStrip2Leds = (uint8_t)constrain((int)cfgStrip2Leds, 1, 60);
  cfgLedBright  = (uint8_t)constrain((int)cfgLedBright, 5, 100);
  if (cfgMaxSolarW < 100) cfgMaxSolarW = 3360;
  if (isnan(cfgCalV)  || cfgCalV  < 0.5f || cfgCalV  > 1.5f) cfgCalV  = 1.0f;
  if (isnan(cfgCalI1) || cfgCalI1 < 0.5f || cfgCalI1 > 1.5f) cfgCalI1 = 1.0f;
  if (isnan(cfgCalI2) || cfgCalI2 < 0.5f || cfgCalI2 > 1.5f) cfgCalI2 = 1.0f;
}

#if defined(ESP8266)
void loadSettings() {
  EEPROM.begin(SAT_EEPROM_SIZE);
  uint32_t magic = 0; uint16_t len = 0;
  EEPROM.get(0, magic); EEPROM.get(4, len);
  if (magic == SAT_CFG_MAGIC && len > 2 && len <= (SAT_EEPROM_SIZE - 8)) {
    String raw; raw.reserve(len);
    for (uint16_t i = 0; i < len; i++) raw += (char)EEPROM.read(6 + i);
    JsonDocument doc;
    if (!deserializeJson(doc, raw)) {
      cfgLang         = doc["lang"]   | "ar";
      cfgNodeName     = doc["name"]   | "Node-1";
      cfgNodeRole     = doc["role"]   | DEFAULT_ROLE;
      cfgSsid         = doc["ssid"]   | "";
      cfgPass         = doc["pass"]   | "";
      cfgMasterHost   = doc["mhost"]  | "192.168.10.100";
      cfgMasterPort   = doc["mport"]  | 80;
      cfgPollMs       = doc["poll"]   | 1500;
      cfgStaticEn     = doc["st_en"]  | false;
      cfgStaticIp     = doc["st_ip"]  | "192.168.10.120";
      cfgGateway      = doc["st_gw"]  | "192.168.10.1";
      cfgSubnet       = doc["st_sn"]  | "255.255.255.0";
      cfgDns          = doc["st_dns"] | "192.168.10.1";
      cfgEmgEn        = doc["emg_en"] | true;
      cfgEmgSsid      = doc["emg_ss"] | "Solar2Matter-EMG";
      cfgEmgPass      = doc["emg_pw"] | "12345678";
      cfgEmgHost      = doc["emg_ip"] | "192.168.50.1";
      cfgOledEn       = doc["oled_en"]| (USE_SAT_OLED == 1);
      cfgLedEn        = doc["leden"]  | (USE_SAT_LEDS == 1);
      cfgStrip1Mode   = doc["s1m"]    | 0;
      cfgStrip2Mode   = doc["s2m"]    | 1;
      cfgStrip1Leds   = doc["s1n"]    | 12;
      cfgStrip2Leds   = doc["s2n"]    | 12;
      cfgLedBright    = doc["lbr"]    | 40;
      cfgNightDim     = doc["ndim"]   | true;
      cfgRelayEn      = doc["relen"]  | true;
      cfgRelayActLow  = doc["actlo"]  | DEFAULT_ACTLO;
      cfgFailSafeOn   = doc["fson"]   | false;
      cfgFollowMaster = doc["flwm"]   | false;
      cfgRel2MinBatt  = doc["r2min"]  | 35;
      cfgRel2RestBatt = doc["r2rst"]  | 55;
      cfgCh1MaxW      = doc["c1max"]  | 2200;
      cfgCh2MaxW      = doc["c2max"]  | 2200;
    }
  }
  sanitizeSettings();
}

void saveSettings() {
  JsonDocument doc;
  doc["lang"] = cfgLang; doc["name"] = cfgNodeName; doc["role"] = cfgNodeRole;
  doc["ssid"] = cfgSsid; doc["pass"] = cfgPass;
  doc["mhost"] = cfgMasterHost; doc["mport"] = cfgMasterPort; doc["poll"] = cfgPollMs;
  doc["st_en"] = cfgStaticEn; doc["st_ip"] = cfgStaticIp; doc["st_gw"] = cfgGateway;
  doc["st_sn"] = cfgSubnet; doc["st_dns"] = cfgDns;
  doc["emg_en"] = cfgEmgEn; doc["emg_ss"] = cfgEmgSsid; doc["emg_pw"] = cfgEmgPass; doc["emg_ip"] = cfgEmgHost;
  doc["oled_en"] = cfgOledEn; doc["leden"] = cfgLedEn;
  doc["s1m"] = cfgStrip1Mode; doc["s2m"] = cfgStrip2Mode;
  doc["s1n"] = cfgStrip1Leds; doc["s2n"] = cfgStrip2Leds;
  doc["lbr"] = cfgLedBright; doc["ndim"] = cfgNightDim;
  doc["relen"] = cfgRelayEn; doc["actlo"] = cfgRelayActLow;
  doc["fson"] = cfgFailSafeOn; doc["flwm"] = cfgFollowMaster;
  doc["r2min"] = cfgRel2MinBatt; doc["r2rst"] = cfgRel2RestBatt;
  doc["c1max"] = cfgCh1MaxW; doc["c2max"] = cfgCh2MaxW;
  String out; serializeJson(doc, out);
  if (out.length() > (SAT_EEPROM_SIZE - 8)) return;
  uint16_t len = (uint16_t)out.length();
  EEPROM.put(0, SAT_CFG_MAGIC); EEPROM.put(4, len);
  for (uint16_t i = 0; i < len; i++) EEPROM.write(6 + i, (uint8_t)out[i]);
  EEPROM.commit();
}
void saveLangOnly() { saveSettings(); }
void clearWifiSettings() { cfgSsid = ""; cfgPass = ""; cfgStaticEn = false; saveSettings(); }
#else
void loadSettings() {
  prefs.begin("s2m_sat3", true);
  cfgLang         = prefs.getString("lang", "ar");
  cfgNodeName     = prefs.getString("name", "Node-1");
  cfgNodeRole     = prefs.getUChar("role", DEFAULT_ROLE);
  cfgSsid         = prefs.getString("ssid", "");
  cfgPass         = prefs.getString("pass", "");
  cfgMasterHost   = prefs.getString("mhost", "192.168.10.100");
  cfgMasterPort   = prefs.getUShort("mport", 80);
  cfgPollMs       = prefs.getUShort("poll", 1500);
  cfgStaticEn     = prefs.getBool("st_en", false);
  cfgStaticIp     = prefs.getString("st_ip", "192.168.10.120");
  cfgGateway      = prefs.getString("st_gw", "192.168.10.1");
  cfgSubnet       = prefs.getString("st_sn", "255.255.255.0");
  cfgDns          = prefs.getString("st_dns", "192.168.10.1");
  cfgEmgEn        = prefs.getBool("emg_en", true);
  cfgEmgSsid      = prefs.getString("emg_ss", "Solar2Matter-EMG");
  cfgEmgPass      = prefs.getString("emg_pw", "12345678");
  cfgEmgHost      = prefs.getString("emg_ip", "192.168.50.1");
  cfgOledEn       = prefs.getBool("oled_en", USE_SAT_OLED == 1);
  cfgLedEn        = prefs.getBool("leden", USE_SAT_LEDS == 1);
  cfgStrip1Mode   = prefs.getUChar("s1m", 0);
  cfgStrip2Mode   = prefs.getUChar("s2m", 1);
  cfgStrip1Leds   = prefs.getUChar("s1n", 12);
  cfgStrip2Leds   = prefs.getUChar("s2n", 12);
  cfgLedBright    = prefs.getUChar("lbr", 40);
  cfgNightDim     = prefs.getBool("ndim", true);
  cfgRelayEn      = prefs.getBool("relen", true);
  cfgRelayActLow  = prefs.getBool("actlo", DEFAULT_ACTLO);
  cfgFailSafeOn   = prefs.getBool("fson", false);
  cfgFollowMaster = prefs.getBool("flwm", false);
  cfgRel2MinBatt  = prefs.getUChar("r2min", 35);
  cfgRel2RestBatt = prefs.getUChar("r2rst", 55);
  cfgCh1MaxW      = prefs.getUShort("c1max", 2200);
  cfgCh2MaxW      = prefs.getUShort("c2max", 2200);
  cfgCalV         = prefs.getFloat("calv", 1.0f);
  cfgCalI1        = prefs.getFloat("cali1", 1.0f);
  cfgCalI2        = prefs.getFloat("cali2", 1.0f);
  prefs.end();
  sanitizeSettings();
}

void saveSettings() {
  prefs.begin("s2m_sat3", false);
  prefs.putString("lang", cfgLang);
  prefs.putString("name", cfgNodeName);
  prefs.putUChar("role", cfgNodeRole);
  prefs.putString("ssid", cfgSsid);
  prefs.putString("pass", cfgPass);
  prefs.putString("mhost", cfgMasterHost);
  prefs.putUShort("mport", cfgMasterPort);
  prefs.putUShort("poll", cfgPollMs);
  prefs.putBool("st_en", cfgStaticEn);
  prefs.putString("st_ip", cfgStaticIp);
  prefs.putString("st_gw", cfgGateway);
  prefs.putString("st_sn", cfgSubnet);
  prefs.putString("st_dns", cfgDns);
  prefs.putBool("emg_en", cfgEmgEn);
  prefs.putString("emg_ss", cfgEmgSsid);
  prefs.putString("emg_pw", cfgEmgPass);
  prefs.putString("emg_ip", cfgEmgHost);
  prefs.putBool("oled_en", cfgOledEn);
  prefs.putBool("leden", cfgLedEn);
  prefs.putUChar("s1m", cfgStrip1Mode);
  prefs.putUChar("s2m", cfgStrip2Mode);
  prefs.putUChar("s1n", cfgStrip1Leds);
  prefs.putUChar("s2n", cfgStrip2Leds);
  prefs.putUChar("lbr", cfgLedBright);
  prefs.putBool("ndim", cfgNightDim);
  prefs.putBool("relen", cfgRelayEn);
  prefs.putBool("actlo", cfgRelayActLow);
  prefs.putBool("fson", cfgFailSafeOn);
  prefs.putBool("flwm", cfgFollowMaster);
  prefs.putUChar("r2min", cfgRel2MinBatt);
  prefs.putUChar("r2rst", cfgRel2RestBatt);
  prefs.putUShort("c1max", cfgCh1MaxW);
  prefs.putUShort("c2max", cfgCh2MaxW);
  prefs.putFloat("calv", cfgCalV);
  prefs.putFloat("cali1", cfgCalI1);
  prefs.putFloat("cali2", cfgCalI2);
  prefs.end();
}

void saveLangOnly() {
  prefs.begin("s2m_sat3", false);
  prefs.putString("lang", cfgLang);
  prefs.end();
}

void clearWifiSettings() {
  prefs.begin("s2m_sat3", false);
  prefs.putString("ssid", "");
  prefs.putString("pass", "");
  prefs.putBool("st_en", false);
  prefs.end();
}
#endif
