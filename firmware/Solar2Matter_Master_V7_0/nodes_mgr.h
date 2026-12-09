#pragma once
/*
 * nodes_mgr.h — Multi-Node Satellite Registry (up to 6 Nodes) + Two-Way Relay Control
 * سجل إدارة العقد الطرفية المتعددة (حتى 6 عقد) مع التحكم الثنائي بالريليهات
 */

struct SatNodeRecord {
  bool     used       = false;
  bool     online     = false;
  char     id[24]     = {0};
  char     ip[20]     = {0};
  char     role[16]   = {0};
  char     link[8]    = {0}; // "LAN" or "EMG"
  int      rssi       = 0;
  bool     hasMeter   = false;
  float    volt       = 0.0f;
  float    freq       = 0.0f;
  bool     r1         = false;
  float    i1         = 0.0f;
  float    w1         = 0.0f;
  bool     ovl1       = false;
  bool     r2         = false;
  float    i2         = 0.0f;
  float    w2         = 0.0f;
  bool     ovl2       = false;
  uint32_t lastSeenMs = 0;

  // Pending Master -> Satellite relay commands | أوامر التحكم المرسلة من الماستر للعقدة
  int8_t   cmdR1      = -1; // -1 = none, 0 = OFF, 1 = ON
  int8_t   cmdR2      = -1;
  uint32_t cmdSeq     = 0;
};

SatNodeRecord satNodes[MAX_SAT_NODES];

void initNodesManager() {
  for (uint8_t i = 0; i < MAX_SAT_NODES; i++) {
    satNodes[i] = SatNodeRecord();
  }
}

// Auto-remove old offline record if the same IP re-registers under a new Node ID
// تنظيف تلقائي لأي سجل قديم منقطع يحمل نفس عنوان IP عند إعادة تسمية العقدة
void cleanupStaleSameIp(int keepIdx, const char* ip) {
  if (!ip || !ip[0]) return;
  for (uint8_t i = 0; i < MAX_SAT_NODES; i++) {
    if ((int)i == keepIdx) continue;
    if (satNodes[i].used && !satNodes[i].online && strcmp(satNodes[i].ip, ip) == 0) {
      satNodes[i] = SatNodeRecord();
    }
  }
}

int findOrAllocSatNode(const String& id) {
  if (id.isEmpty()) return -1;
  int freeIdx = -1;
  int oldestOfflineIdx = -1;
  uint32_t oldestMs = 0xFFFFFFFFUL;

  for (uint8_t i = 0; i < MAX_SAT_NODES; i++) {
    if (satNodes[i].used && id.equalsIgnoreCase(satNodes[i].id)) {
      return i;
    }
    if (!satNodes[i].used && freeIdx < 0) {
      freeIdx = i;
    } else if (satNodes[i].used && !satNodes[i].online && satNodes[i].lastSeenMs < oldestMs) {
      oldestMs = satNodes[i].lastSeenMs;
      oldestOfflineIdx = i;
    }
  }
  int slot = (freeIdx >= 0) ? freeIdx : oldestOfflineIdx;
  if (slot >= 0) {
    satNodes[slot] = SatNodeRecord();
    satNodes[slot].used = true;
    strlcpy(satNodes[slot].id, id.c_str(), sizeof(satNodes[slot].id));
  }
  return slot;
}

bool removeSatNodeById(const String& id) {
  for (uint8_t i = 0; i < MAX_SAT_NODES; i++) {
    if (satNodes[i].used && id.equalsIgnoreCase(satNodes[i].id)) {
      satNodes[i] = SatNodeRecord();
      return true;
    }
  }
  return false;
}

void updateNodesHealth() {
  uint32_t now = millis();
  for (uint8_t i = 0; i < MAX_SAT_NODES; i++) {
    if (satNodes[i].used && satNodes[i].online) {
      if ((now - satNodes[i].lastSeenMs) > SAT_OFFLINE_MS) {
        satNodes[i].online = false;
      }
    }
  }
}

uint8_t getOnlineNodesCount() {
  uint8_t cnt = 0;
  for (uint8_t i = 0; i < MAX_SAT_NODES; i++) {
    if (satNodes[i].used && satNodes[i].online) cnt++;
  }
  return cnt;
}

float getTotalSatNodesWatt() {
  float sum = 0.0f;
  for (uint8_t i = 0; i < MAX_SAT_NODES; i++) {
    if (satNodes[i].used && satNodes[i].online && satNodes[i].hasMeter) {
      sum += satNodes[i].w1 + satNodes[i].w2;
    }
  }
  return sum;
}

bool queueNodeRelayCommand(const String& id, uint8_t ch, int8_t state) {
  for (uint8_t i = 0; i < MAX_SAT_NODES; i++) {
    if (satNodes[i].used && id.equalsIgnoreCase(satNodes[i].id)) {
      if (ch == 1) {
        satNodes[i].cmdR1 = (state < 0) ? (satNodes[i].r1 ? 0 : 1) : (state ? 1 : 0);
      } else if (ch == 2) {
        satNodes[i].cmdR2 = (state < 0) ? (satNodes[i].r2 ? 0 : 1) : (state ? 1 : 0);
      } else {
        return false;
      }
      satNodes[i].cmdSeq++;
      return true;
    }
  }
  return false;
}
