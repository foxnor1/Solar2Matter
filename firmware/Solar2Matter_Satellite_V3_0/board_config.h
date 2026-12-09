#pragma once
/*
 * board_config.h — Automatic Board Pinouts & USB Pin Safety Guard
 * توزيع الأرجل التلقائي للوحات العقد الطرفية مع حماية منفذ USB عند التجميع
 */

// Compile-time USB safety guard: GPIO13 on ESP32-C6 is USB D+!
// حماية عند التجميع: منع رفع ملف DUALR3 بالخطأ على لوحات C6 / S3 / ESP8266 لحماية منفذ USB
#if SAT_BOARD_SONOFF_DUALR3 && !defined(CONFIG_IDF_TARGET_ESP32)
  #error "SAT_BOARD_SONOFF_DUALR3=1 is ONLY for classic ESP32 (Sonoff DUALR3). Set it to 0 for XIAO C6 / S3 / ESP8266!"
#endif


#if SAT_BOARD_SONOFF_DUALR3
  // ===== توزيع أرجل Sonoff DUALR3-POW V1.6 (ESP32-D0WD-V3) =====
  constexpr int     PIN_RELAY_1   = 27;   // L Out 1 (Active HIGH)
  constexpr int     PIN_RELAY_2   = 14;   // L Out 2 (Active HIGH)
  constexpr int     PIN_SW_1      = 32;   // مفتاح الحائط S1
  constexpr int     PIN_SW_2      = 33;   // مفتاح الحائط S2
  constexpr int     PIN_BTN_RST   = 0;    // الزر المدمج S1 (GPIO0)
  constexpr int     PIN_LED_STAT  = 13;   // الليد الأزرق (Active LOW)
  constexpr uint8_t LED_STAT_ON   = LOW;
  constexpr uint8_t LED_STAT_OFF  = HIGH;
  constexpr int     PIN_CSE_TX    = 25;   // UART TX -> CSE7761 RX
  constexpr int     PIN_CSE_RX    = 26;   // UART RX <- CSE7761 TX
  constexpr int     PIN_CSE_ZC    = 4;    // Zero-Cross Pulse2
  constexpr int     PIN_STRIP_1   = -1;
  constexpr int     PIN_STRIP_2   = -1;
  constexpr int     PIN_OLED_SDA  = -1;
  constexpr int     PIN_OLED_SCL  = -1;
  constexpr bool    DEFAULT_ACTLO = false; // DUALR3 يعمل بمنطق Active HIGH
  constexpr uint8_t DEFAULT_ROLE  = 2;     // Relays + Power Meter Only
  const char* const SAT_ARCH      = "Sonoff DUALR3-POW V1.6";
#elif defined(ESP8266)
  #if USE_SAT_OLED
    constexpr int   PIN_OLED_SCL  = D1;
    constexpr int   PIN_OLED_SDA  = D2;
    constexpr int   PIN_STRIP_1   = D7;
    constexpr int   PIN_STRIP_2   = D8;
  #else
    constexpr int   PIN_OLED_SCL  = -1;
    constexpr int   PIN_OLED_SDA  = -1;
    constexpr int   PIN_STRIP_1   = D1;
    constexpr int   PIN_STRIP_2   = D2;
  #endif
  constexpr int     PIN_RELAY_1   = D5;
  constexpr int     PIN_RELAY_2   = D6;
  constexpr int     PIN_SW_1      = -1;
  constexpr int     PIN_SW_2      = -1;
  constexpr int     PIN_BTN_RST   = D3;
  constexpr int     PIN_LED_STAT  = LED_BUILTIN;
  constexpr uint8_t LED_STAT_ON   = LOW;
  constexpr uint8_t LED_STAT_OFF  = HIGH;
  constexpr bool    DEFAULT_ACTLO = true;
  constexpr uint8_t DEFAULT_ROLE  = 0;
  const char* const SAT_ARCH      = "ESP8266 (NodeMCU / D1 Mini)";
#elif defined(CONFIG_IDF_TARGET_ESP32C6)
  constexpr int     PIN_STRIP_1   = 1;
  constexpr int     PIN_STRIP_2   = 2;
  constexpr int     PIN_RELAY_1   = 21;
  constexpr int     PIN_OLED_SDA  = 22;
  constexpr int     PIN_OLED_SCL  = 23;
  constexpr int     PIN_RELAY_2   = 18;
  constexpr int     PIN_SW_1      = -1;
  constexpr int     PIN_SW_2      = -1;
  constexpr int     PIN_BTN_RST   = 9;
  constexpr int     PIN_LED_STAT  = 15;
  constexpr uint8_t LED_STAT_ON   = LOW;
  constexpr uint8_t LED_STAT_OFF  = HIGH;
  constexpr bool    DEFAULT_ACTLO = true;
  constexpr uint8_t DEFAULT_ROLE  = 0;
  const char* const SAT_ARCH      = "XIAO ESP32-C6";
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
  constexpr int     PIN_STRIP_1   = 2;
  constexpr int     PIN_STRIP_2   = 3;
  constexpr int     PIN_RELAY_1   = 4;
  constexpr int     PIN_OLED_SDA  = 5;
  constexpr int     PIN_OLED_SCL  = 6;
  constexpr int     PIN_RELAY_2   = 9;
  constexpr int     PIN_SW_1      = -1;
  constexpr int     PIN_SW_2      = -1;
  constexpr int     PIN_BTN_RST   = 0;
  constexpr int     PIN_LED_STAT  = 21;
  constexpr uint8_t LED_STAT_ON   = LOW;
  constexpr uint8_t LED_STAT_OFF  = HIGH;
  constexpr bool    DEFAULT_ACTLO = true;
  constexpr uint8_t DEFAULT_ROLE  = 0;
  const char* const SAT_ARCH      = "XIAO ESP32-S3";
#else
  constexpr int     PIN_STRIP_1   = 16;
  constexpr int     PIN_STRIP_2   = 17;
  constexpr int     PIN_RELAY_1   = 18;
  constexpr int     PIN_RELAY_2   = 19;
  constexpr int     PIN_OLED_SDA  = 21;
  constexpr int     PIN_OLED_SCL  = 22;
  constexpr int     PIN_SW_1      = -1;
  constexpr int     PIN_SW_2      = -1;
  constexpr int     PIN_BTN_RST   = 0;
  constexpr int     PIN_LED_STAT  = 2;
  constexpr uint8_t LED_STAT_ON   = HIGH;
  constexpr uint8_t LED_STAT_OFF  = LOW;
  constexpr bool    DEFAULT_ACTLO = true;
  constexpr uint8_t DEFAULT_ROLE  = 0;
  const char* const SAT_ARCH      = "ESP32 Generic";
#endif

constexpr uint32_t FAILSAFE_TIMEOUT_MS = 30000UL;
constexpr uint32_t EMG_TRIGGER_MS      = 20000UL;
constexpr uint32_t EMG_RETURN_PROBE_MS = 120000UL;
constexpr uint32_t AP_RETRY_REBOOT_MS  = 180000UL;

WebServerType server(80);
DNSServer     dnsServer;
#if defined(ESP8266)
  constexpr size_t   SAT_EEPROM_SIZE = 1280;
  constexpr uint32_t SAT_CFG_MAGIC   = 0x53324D33UL; // "S2M3"
#else
  Preferences prefs;
#endif
