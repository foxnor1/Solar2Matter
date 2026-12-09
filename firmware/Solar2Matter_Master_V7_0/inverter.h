#pragma once
/*
 * inverter.h — Voltronic PI30 Serial & Solar2MQTT WebSocket Parser + Energy kWh
 * محرك قراءة الإنفرتر عبر السيريال المباشر أو WebSocket وحساب الطاقة والتنبيهات
 */

enum SerialState : uint8_t { SER_IDLE = 0, SER_WAIT_RESP };
SerialState serState      = SER_IDLE;
uint8_t     serCmdIdx     = 0;
char        serBuf[256];
size_t      serPos        = 0;
uint32_t    serCmdSentMs  = 0;
uint32_t    serNextPollMs = 0;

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
  if (!cfgUseEma || !initialized || fabs(raw - prev) >= jumpThreshold) return raw;
  return prev + alpha * (raw - prev);
}

bool isValidAlertText(const String& s) {
  String t = s; t.trim();
  if (t.isEmpty()) return false;
  String low = t; low.toLowerCase();
  return !(low == "0" || low == "none" || low == "null" || low == "no warning" || low == "no fault" || low == "ok");
}

void updateInverterConnectionState() {
  uint32_t now = millis();
  if (cfgSource == "ws" && !inv.wsConnected) {
    inv.invConnected = false;
    return;
  }
  inv.invConnected = (inv.lastInvOkMs > 0 && (now - inv.lastInvOkMs) < INV_OFF_TIMEOUT_MS);
}

void updateEnergyAndBatteryEst() {
  uint32_t now = millis();
  if (inv.lastEnergyMs > 0 && inv.invConnected) {
    uint32_t dt = now - inv.lastEnergyMs;
    if (dt > 0 && dt < 30000UL) {
      double hrs = (double)dt / 3600000.0;
      if (inv.pvTotalW > 1.0f) inv.pvKwhToday   += ((double)inv.pvTotalW / 1000.0) * hrs;
      if (inv.outWatt > 1)     inv.loadKwhToday += ((double)inv.outWatt / 1000.0) * hrs;
    }
  }
  inv.lastEnergyMs = now;
  if ((now - inv.lastKwhSaveMs) >= KWH_SAVE_MS) saveEnergyToNvs();

  if (!inv.invConnected || cfgBattCapKwh <= 0.1f || inv.battPct <= 0) {
    inv.battEstMin = 0;
    return;
  }
  float capWh = cfgBattCapKwh * 1000.0f;
  float remWh = capWh * ((float)inv.battPct / 100.0f);
  if (inv.battNetW < -40.0f) {
    inv.battEstMin = (int)constrain(round((remWh / fabs(inv.battNetW)) * 60.0f), 1.0f, 5999.0f);
  } else if (inv.battNetW > 40.0f && inv.battPct < 100) {
    inv.battEstMin = -(int)constrain(round(((capWh - remWh) / inv.battNetW) * 60.0f), 1.0f, 5999.0f);
  } else {
    inv.battEstMin = 0;
  }
}

void updateActiveAlerts() {
  uint32_t now = millis();
  if (!inv.faultCode.isEmpty() && (now - inv.lastFaultMs > WARN_HOLD_MS)) inv.faultCode = "";
  if (!inv.warningCode.isEmpty() && (now - inv.lastWarnMs > WARN_HOLD_MS)) inv.warningCode = "";
  inv.alertLowBatt = (inv.invConnected && cfgMinBattPct > 0 && inv.battPct > 0 && inv.battPct <= cfgMinBattPct);
  inv.alertHiTemp  = (inv.invConnected && cfgMaxInvTemp > 0 && inv.invTemp > -50.0f && inv.invTemp >= cfgMaxInvTemp);
  inv.alertHiLoad  = (inv.invConnected && cfgMaxLoadW > 0 && inv.outWatt >= cfgMaxLoadW);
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

// ===== Voltronic PI30 Serial =====
uint16_t calcVoltronicCRC(const uint8_t* data, size_t len) {
  uint16_t crc = 0;
  for (size_t i = 0; i < len; i++) {
    crc ^= ((uint16_t)data[i] << 8);
    for (uint8_t b = 0; b < 8; b++) {
      if (crc & 0x8000) crc = (crc << 1) ^ 0x1021;
      else crc <<= 1;
    }
  }
  uint8_t hi = (crc >> 8) & 0xFF, lo = crc & 0xFF;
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
  while (tok && n < 24) { f[n++] = tok; tok = strtok(nullptr, " "); }
  if (n < 16) return;

  inv.gridVolt = atof(f[0]); inv.gridFreq = atof(f[1]);
  inv.outVolt  = atof(f[2]); inv.outFreq  = atof(f[3]);
  inv.outVA    = atoi(f[4]);

  inv.outWattF = smoothVal(inv.outWattF, atof(f[5]), inv.emaInit, 0.40f, 250.0f);
  inv.outWatt  = (int)round(inv.outWattF);
  inv.outPct   = atoi(f[6]);

  inv.battVolt = smoothVal(inv.battVolt, atof(f[8]), inv.emaInit, 0.35f, 1.5f);
  inv.battChgA = atof(f[9]);
  inv.battPct  = atoi(f[10]);
  inv.invTemp  = atof(f[11]);

  inv.pv1A     = atof(f[12]);
  inv.pv1V     = atof(f[13]);
  inv.battDisA = atof(f[15]);
  if (n > 16) inv.deviceStatus = String(f[16]);

  float rawPvW = (n > 19) ? atof(f[19]) : (inv.pv1V * inv.pv1A);
  inv.pv1W     = rawPvW;
  inv.pvTotalW = smoothVal(inv.pvTotalW, rawPvW, inv.emaInit, 0.40f, 250.0f);
  inv.battNetW = inv.battVolt * (inv.battChgA - inv.battDisA);
  inv.solarCovPct = (inv.outWatt > 5) ? constrain((inv.pvTotalW / (float)inv.outWatt) * 100.0f, 0.0f, 100.0f)
                                      : ((inv.pvTotalW > 10.0f) ? 100.0f : 0.0f);
  inv.espTemp = temperatureRead();
  inv.emaInit = true;
}

void parseSerialQPIWS(const char* bits) {
  static const struct { uint8_t idx; const char* txt; } MAP[] = {
    {1, "Inverter fault"}, {2, "Bus over"}, {5, "Line fail"}, {7, "Inv V low"},
    {9, "Over temp"}, {10, "Fan locked"}, {11, "Batt high"}, {12, "Batt low"},
    {14, "Batt under"}, {16, "Overload"}, {25, "PV loss"}
  };
  size_t len = strlen(bits);
  String active = "";
  for (size_t i = 0; i < sizeof(MAP) / sizeof(MAP[0]); i++) {
    if (MAP[i].idx < len && bits[MAP[i].idx] == '1') {
      if (!active.isEmpty()) active += "; ";
      active += MAP[i].txt;
    }
  }
  if (!active.isEmpty()) { inv.warningCode = active; inv.lastWarnMs = millis(); }
}

void handleSerialResponse(char* buf, size_t len) {
  if (len < 4 || buf[0] != '(') return;
  uint16_t expected = calcVoltronicCRC((const uint8_t*)buf, len - 2);
  uint16_t got      = ((uint16_t)(uint8_t)buf[len - 2] << 8) | (uint8_t)buf[len - 1];
  if (expected != got) return;

  buf[len - 2] = '\0';
  char* payload = buf + 1;
  if (strncmp(payload, "NAK", 3) == 0) return;

  uint32_t now = millis();
  inv.lastMsgMs = now; inv.lastInvOkMs = now; inv.invConnected = true;

  if (serCmdIdx == 0)      parseSerialQMOD(payload);
  else if (serCmdIdx == 1) parseSerialQPIGS(payload);
  else if (serCmdIdx == 2) parseSerialQPIWS(payload);

  updateEnergyAndBatteryEst();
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
        serPos = 0; serState = SER_IDLE; serCmdIdx = (serCmdIdx + 1) % 3; serNextPollMs = now + cfgPollMs;
        return;
      }
      if (serPos < sizeof(serBuf) - 1) serBuf[serPos++] = c;
    }
    if ((now - serCmdSentMs) >= 1200UL) {
      serPos = 0; serState = SER_IDLE; serCmdIdx = (serCmdIdx + 1) % 3; serNextPollMs = now + cfgPollMs;
    }
  } else if ((int32_t)(now - serNextPollMs) >= 0) {
    static const char* CMDS[3] = { "QMOD", "QPIGS", "QPIWS" };
    serPos = 0; serCmdSentMs = now; serState = SER_WAIT_RESP;
    sendVoltronicCmd(CMDS[serCmdIdx]);
  }
}

// ===== Solar2MQTT WebSocket =====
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

  uint32_t now = millis();
  inv.lastMsgMs = now; lastWsActivityMs = now;
  if (doc["inverterConnected"] | false) inv.lastInvOkMs = now;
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
  if (!esp.isNull()) inv.espTemp = getF(esp, "ESP_Internal_Temperature", nullptr, -99.0f);

  if (!live.isNull()) {
    inv.battVolt = smoothVal(inv.battVolt, getF(live, "Battery_Voltage", nullptr, inv.battVolt), inv.emaInit, 0.35f, 1.5f);
    inv.battPct  = (int)round(getF(live, "Battery_Percent", nullptr, (float)inv.battPct));
    inv.battChgA = getF(live, "Battery_Charge_Current", nullptr, 0.0f);
    inv.battDisA = getF(live, "Battery_Discharge_Current", nullptr, 0.0f);

    inv.gridVolt = getF(live, "AC_In_Voltage", nullptr, 0.0f);
    inv.gridFreq = getF(live, "AC_In_Frequenz", "AC_In_Frequency", 0.0f);
    inv.outVolt  = getF(live, "AC_Out_Voltage", nullptr, 0.0f);
    inv.outFreq  = getF(live, "AC_Out_Frequenz", "AC_Out_Frequency", 0.0f);

    inv.outWattF = smoothVal(inv.outWattF, getF(live, "AC_Out_Watt", nullptr, 0.0f), inv.emaInit, 0.40f, 250.0f);
    inv.outWatt  = (int)round(inv.outWattF);
    inv.outVA    = (int)round(getF(live, "AC_Out_VA", nullptr, 0.0f));
    inv.outPct   = (int)round(getF(live, "AC_Out_Percent", nullptr, 0.0f));

    inv.pv1V = getF(live, "PV1_Input_Voltage", "PV_Input_Voltage", 0.0f);
    inv.pv1A = getF(live, "PV1_Input_Current", nullptr, 0.0f);
    inv.pv1W = getF(live, "PV1_Input_Power", nullptr, 0.0f);
    inv.pv2V = getF(live, "PV2_Input_Voltage", nullptr, 0.0f);
    inv.pv2A = getF(live, "PV2_Input_Current", nullptr, 0.0f);
    inv.pv2W = getF(live, "PV2_Input_Power", nullptr, 0.0f);

    float pvMain = getF(live, "PV_Input_Power", "PV_Charging_Power", -1.0f);
    if (pvMain < 0.0f) pvMain = getF(live, "SCC_Charge_Power", nullptr, 0.0f);
    float rawPvW = (pvMain > 0.0f) ? pvMain : (inv.pv1W + inv.pv2W);
    inv.pvTotalW = smoothVal(inv.pvTotalW, rawPvW, inv.emaInit, 0.40f, 250.0f);

    inv.battNetW    = inv.battVolt * (inv.battChgA - inv.battDisA);
    inv.solarCovPct = (inv.outWatt > 5) ? constrain((inv.pvTotalW / (float)inv.outWatt) * 100.0f, 0.0f, 100.0f)
                                        : ((inv.pvTotalW > 10.0f) ? 100.0f : 0.0f);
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

    updateEnergyAndBatteryEst();
    updateActiveAlerts();
    sampleHistory();
    if (inv.invConnected) syncMatter(false);
  }
}

void webSocketEvent(WStype_t type, uint8_t* payload, size_t length) {
  switch (type) {
    case WStype_CONNECTED:
      inv.wsConnected = true; lastWsActivityMs = millis(); updateInverterConnectionState();
      Serial.println("[WS] Connected to Solar2MQTT");
      break;
    case WStype_DISCONNECTED:
      inv.wsConnected = false; inv.invConnected = false;
      Serial.println("[WS] Disconnected from Solar2MQTT");
      break;
    case WStype_TEXT:
      if (length > 2) parseStatusJson(payload, length);
      break;
    default: break;
  }
}
