#pragma once
/*
 * matter_bridge.h — Anti-Offline Matter Bridge Engine (Aggregator + 8 Bridged Nodes)
 * محرك جسر Matter المضاد للانقطاع (8 بطاقات منفصلة + UniqueID + Multi-Admin)
 */

enum BridgedKind : uint8_t { BK_LUX = 0, BK_TEMP, BK_HUM, BK_SWITCH };

class MatterBridgeHelper : public ArduinoMatter {
public:
  static void initRootNode() { _init(); }
};

bool isInvalidMatterPin(uint32_t pin) {
  if (pin < 1 || pin > 99999998UL) return true;
  if (pin == 12345678UL || pin == 87654321UL) return true;
  uint32_t d = pin % 10;
  return (pin == d * 11111111UL);
}

void configureUniqueMatterIdentity() {
  uint64_t mac    = ESP.getEfuseMac();
  uint32_t low24  = (uint32_t)(mac & 0xFFFFFFULL);
  uint32_t high24 = (uint32_t)((mac >> 24) & 0xFFFFFFULL);

  uint16_t disc = (uint16_t)((low24 ^ (high24 >> 4)) & 0x0FFFU);
  uint32_t pin  = 10000000UL + ((low24 * 2654435761UL ^ high24) % 89999998UL);
  while (isInvalidMatterPin(pin)) {
    pin++;
    if (pin > 99999998UL) pin = 10000001UL;
  }

  gMatterPin  = pin;
  gMatterDisc = disc;
  snprintf(gMatterSer, sizeof(gMatterSer), "S2M-%06X", low24);

  Matter.setVendorName("Nour Almoslem");
  Matter.setProductName(BOARD_TAG);
  Matter.setDeviceName("Solar2Matter Bridge");
  Matter.setSerialNumber(gMatterSer);
  Matter.setSetupDiscriminator(disc);
  Matter.setSetupPasscode(pin);

  Serial.printf("[Matter ID] Serial: %s | Disc: 0x%03X | PIN: %08lu\n",
                gMatterSer, disc, (unsigned long)pin);
}

uint16_t createBridgedDevice(esp_matter::node_t* rootNode,
                             esp_matter::endpoint_t* aggEp,
                             BridgedKind kind,
                             const char* label,
                             uint8_t slotIndex) {
  using namespace esp_matter;
  if (!rootNode || !aggEp) return 0;

  endpoint::bridged_node::config_t bnCfg;
  bnCfg.bridged_device_basic_information.reachable = true;
  endpoint_t* ep = endpoint::bridged_node::create(rootNode, &bnCfg, ENDPOINT_FLAG_NONE, nullptr);
  if (!ep) return 0;

  endpoint::set_parent_endpoint(ep, aggEp);

  cluster_t* bdbi = cluster::get(ep, chip::app::Clusters::BridgedDeviceBasicInformation::Id);
  if (bdbi) {
    if (label && label[0]) {
      uint32_t labelId = chip::app::Clusters::BridgedDeviceBasicInformation::Attributes::NodeLabel::Id;
      if (!attribute::get(bdbi, labelId)) {
        attribute::create(bdbi, labelId, ATTRIBUTE_FLAG_NONE,
                          esp_matter_char_str((char*)label, strlen(label)));
      }
    }
    char uidBuf[32];
    snprintf(uidBuf, sizeof(uidBuf), "%s-S%u", gMatterSer, (unsigned)(slotIndex + 1));
    constexpr uint32_t kAttrUniqueId = 0x0012U;
    if (!attribute::get(bdbi, kAttrUniqueId)) {
      attribute::create(bdbi, kAttrUniqueId, ATTRIBUTE_FLAG_NONE,
                        esp_matter_char_str(uidBuf, strlen(uidBuf)));
    }
  }

  switch (kind) {
    case BK_LUX: {
      endpoint::light_sensor::config_t cfg;
      cfg.illuminance_measurement.measured_value     = (uint16_t)0;
      cfg.illuminance_measurement.min_measured_value = (uint16_t)1;
      cfg.illuminance_measurement.max_measured_value = (uint16_t)65534;
      endpoint::light_sensor::add(ep, &cfg);
      break;
    }
    case BK_TEMP: {
      endpoint::temperature_sensor::config_t cfg;
      cfg.temperature_measurement.measured_value     = (int16_t)2500;
      cfg.temperature_measurement.min_measured_value = (int16_t)-5000;
      cfg.temperature_measurement.max_measured_value = (int16_t)32000;
      endpoint::temperature_sensor::add(ep, &cfg);
      break;
    }
    case BK_HUM: {
      endpoint::humidity_sensor::config_t cfg;
      cfg.relative_humidity_measurement.measured_value     = (uint16_t)5000;
      cfg.relative_humidity_measurement.min_measured_value = (uint16_t)0;
      cfg.relative_humidity_measurement.max_measured_value = (uint16_t)10000;
      endpoint::humidity_sensor::add(ep, &cfg);
      break;
    }
    case BK_SWITCH: {
      endpoint::on_off_plug_in_unit::config_t cfg;
      cfg.on_off.on_off = false;
      endpoint::on_off_plug_in_unit::add(ep, &cfg);
      break;
    }
  }
  return endpoint::get_id(ep);
}

bool setupMatterBridge() {
  using namespace esp_matter;

  configureUniqueMatterIdentity();
  MatterBridgeHelper::initRootNode();
  node_t* rootNode = node::get();
  if (!rootNode) return false;

  endpoint::aggregator::config_t aggCfg;
  endpoint_t* aggEp = endpoint::aggregator::create(rootNode, &aggCfg, ENDPOINT_FLAG_NONE, nullptr);
  if (!aggEp) return false;

  for (uint8_t s = 0; s < SLOT_COUNT; s++) {
    BridgedKind bk = BK_TEMP;
    if (cfgSlots[s].kind == SK_HUM)      bk = BK_HUM;
    else if (cfgSlots[s].kind == SK_SW)  bk = BK_SWITCH;
    else if (cfgSlots[s].kind == SK_LUX) bk = (USE_LUX_SENSORS == 1) ? BK_LUX : BK_TEMP;
    const char* lbl = (cfgSlots[s].label[0]) ? cfgSlots[s].label : "Solar Slot";
    slotEpIds[s]        = createBridgedDevice(rootNode, aggEp, bk, lbl, s);
    slotLastSentMs[s]   = 0;
    slotLastReachMs[s]  = 0;
    slotReachPending[s] = false;
    slotHasInit[s]      = false;
  }

  Matter.begin();
  Serial.printf("[Matter Bridge V7.0] Ready on %s | Code: %s\n",
                BOARD_TAG, Matter.getManualPairingCode().c_str());
  return true;
}

bool openMatterCommissioningWindow(uint16_t timeoutSec = 900) {
  esp_matter::lock::ScopedChipStackLock lock(portMAX_DELAY);
  chip::CommissioningWindowManager& commissionMgr =
      chip::Server::GetInstance().GetCommissioningWindowManager();
  if (commissionMgr.IsCommissioningWindowOpen()) return true;
  CHIP_ERROR err = commissionMgr.OpenBasicCommissioningWindow(
      chip::System::Clock::Seconds16(timeoutSec),
      chip::CommissioningWindowAdvertisement::kDnssdOnly);
  return (err == CHIP_NO_ERROR);
}

uint16_t luxToMatterRaw(double lux) {
  if (lux < 1.0) return 0;
  double raw = 10000.0 * log10(lux) + 1.0;
  return (uint16_t)round(constrain(raw, 1.0, 65534.0));
}

void updateBridgedLux(uint16_t epId, double luxVal) {
  if (!epId) return;
  esp_matter_attr_val_t val = esp_matter_nullable_uint16(luxToMatterRaw(luxVal));
  esp_matter::attribute::update(epId,
      chip::app::Clusters::IlluminanceMeasurement::Id,
      chip::app::Clusters::IlluminanceMeasurement::Attributes::MeasuredValue::Id, &val);
}

void updateBridgedTemp(uint16_t epId, double tempC) {
  if (!epId) return;
  int16_t raw = (int16_t)round(constrain(tempC, -50.0, 320.0) * 100.0);
  esp_matter_attr_val_t val = esp_matter_nullable_int16(raw);
  esp_matter::attribute::update(epId,
      chip::app::Clusters::TemperatureMeasurement::Id,
      chip::app::Clusters::TemperatureMeasurement::Attributes::MeasuredValue::Id, &val);
}

void updateBridgedHum(uint16_t epId, double humPct) {
  if (!epId) return;
  uint16_t raw = (uint16_t)round(constrain(humPct, 0.0, 100.0) * 100.0);
  esp_matter_attr_val_t val = esp_matter_nullable_uint16(raw);
  esp_matter::attribute::update(epId,
      chip::app::Clusters::RelativeHumidityMeasurement::Id,
      chip::app::Clusters::RelativeHumidityMeasurement::Attributes::MeasuredValue::Id, &val);
}

void updateBridgedSwitch(uint16_t epId, bool state) {
  if (!epId) return;
  esp_matter_attr_val_t val = esp_matter_bool(state);
  esp_matter::attribute::update(epId,
      chip::app::Clusters::OnOff::Id,
      chip::app::Clusters::OnOff::Attributes::OnOff::Id, &val);
}

void updateBridgedReachable(uint16_t epId, bool reachable) {
  if (!epId) return;
  esp_matter_attr_val_t val = esp_matter_bool(reachable);
  esp_matter::attribute::update(epId,
      chip::app::Clusters::BridgedDeviceBasicInformation::Id,
      chip::app::Clusters::BridgedDeviceBasicInformation::Attributes::Reachable::Id, &val);
}

void queueAllSlotsReachableRefresh() {
  for (uint8_t s = 0; s < SLOT_COUNT; s++) {
    slotReachPending[s] = true;
  }
}

void syncMatter(bool forceTick = false) {
  if (!matterStarted) return;
  uint32_t now = millis();

  bool isComm = Matter.isDeviceCommissioned();
  if (isComm && !prevMatterComm) {
    queueAllSlotsReachableRefresh();
    for (uint8_t s = 0; s < SLOT_COUNT; s++) slotHasInit[s] = false;
  }
  prevMatterComm = isComm;

  if (forceTick) {
    for (uint8_t s = 0; s < SLOT_COUNT; s++) slotHasInit[s] = false;
  }

  if (WiFi.status() != WL_CONNECTED) return;

  bool hasPendingInit = false;
  for (uint8_t s = 0; s < SLOT_COUNT; s++) {
    if (!slotEpIds[s]) continue;
    if (slotReachPending[s]) { hasPendingInit = true; break; }
    if (!slotHasInit[s]) {
      MetricId midChk = (MetricId)constrain((int)cfgSlots[s].metric, 0, (int)M_COUNT - 1);
      float scChk     = applySlotScale(getMetricValue(midChk), cfgSlots[s].scaleIdx);
      if (!(cfgSlots[s].kind == SK_TEMP && scChk <= -50.0f)) {
        hasPendingInit = true;
        break;
      }
    }
  }

  if (!isComm && !hasPendingInit) return;
  uint32_t tickInterval = hasPendingInit ? 1200UL : 4000UL;
  if (!forceTick && (now - lastMatterMs < tickInterval)) return;
  lastMatterMs = now;

  constexpr uint32_t SLOT_MIN_COOLDOWN_MS = 8000UL;
  constexpr uint32_t SLOT_KEEPALIVE_MS    = 60000UL;
  constexpr uint32_t SLOT_REACH_MS        = 300000UL;

  for (uint8_t step = 0; step < SLOT_COUNT; step++) {
    uint8_t s   = (rrSlot + step) % SLOT_COUNT;
    uint16_t ep = slotEpIds[s];
    if (!ep) continue;

    bool needReach = slotReachPending[s] || (isComm && slotLastReachMs[s] > 0 && (now - slotLastReachMs[s]) >= SLOT_REACH_MS);
    MetricId mid   = (MetricId)constrain((int)cfgSlots[s].metric, 0, (int)M_COUNT - 1);
    float scaled   = applySlotScale(getMetricValue(mid), cfgSlots[s].scaleIdx);
    double val     = (double)scaled;

    bool needInit  = !slotHasInit[s];
    bool keepAlive = isComm && slotHasInit[s] && ((now - slotLastSentMs[s]) >= SLOT_KEEPALIVE_MS);
    bool cooled    = !slotHasInit[s] || ((now - slotLastSentMs[s]) >= SLOT_MIN_COOLDOWN_MS);
    bool changed   = false;

    if (cfgSlots[s].kind == SK_SW) {
      int swVal = (val >= 0.5) ? 1 : 0;
      changed = cooled && ((int)round(slotLastVal[s]) != swVal);
      if (needInit || changed || keepAlive || needReach) {
        if (needReach || needInit) { updateBridgedReachable(ep, true); slotLastReachMs[s] = now; slotReachPending[s] = false; }
        updateBridgedSwitch(ep, swVal == 1);
        slotLastVal[s] = (double)swVal; slotHasInit[s] = true; slotLastSentMs[s] = now;
        rrSlot = (s + 1) % SLOT_COUNT;
        return;
      }
    } else if (cfgSlots[s].kind == SK_HUM) {
      double hVal = constrain(val, 0.0, 100.0);
      changed = cooled && (fabs(hVal - slotLastVal[s]) >= 0.5);
      if (needInit || changed || keepAlive || needReach) {
        if (needReach || needInit) { updateBridgedReachable(ep, true); slotLastReachMs[s] = now; slotReachPending[s] = false; }
        updateBridgedHum(ep, hVal);
        slotLastVal[s] = hVal; slotHasInit[s] = true; slotLastSentMs[s] = now;
        rrSlot = (s + 1) % SLOT_COUNT;
        return;
      }
    } else if (cfgSlots[s].kind == SK_LUX && USE_LUX_SENSORS == 1) {
      double lVal = constrain(val, 0.0, 60000.0);
      changed = cooled && (fabs(lVal - slotLastVal[s]) >= 5.0);
      if (needInit || changed || keepAlive || needReach) {
        if (needReach || needInit) { updateBridgedReachable(ep, true); slotLastReachMs[s] = now; slotReachPending[s] = false; }
        updateBridgedLux(ep, lVal);
        slotLastVal[s] = lVal; slotHasInit[s] = true; slotLastSentMs[s] = now;
        rrSlot = (s + 1) % SLOT_COUNT;
        return;
      }
    } else {
      if (cfgSlots[s].kind == SK_TEMP && scaled <= -50.0f) {
        if (needReach) {
          updateBridgedReachable(ep, true);
          slotLastReachMs[s] = now; slotReachPending[s] = false;
          rrSlot = (s + 1) % SLOT_COUNT;
          return;
        }
        continue;
      }
      double tVal = constrain(val, -50.0, 320.0);
      double eps  = (cfgSlots[s].scaleIdx == 2) ? 0.05 : 0.5;
      changed = cooled && (fabs(tVal - slotLastVal[s]) >= eps);
      if (needInit || changed || keepAlive || needReach) {
        if (needReach || needInit) { updateBridgedReachable(ep, true); slotLastReachMs[s] = now; slotReachPending[s] = false; }
        updateBridgedTemp(ep, tVal);
        slotLastVal[s] = tVal; slotHasInit[s] = true; slotLastSentMs[s] = now;
        rrSlot = (s + 1) % SLOT_COUNT;
        return;
      }
    }
  }
}
