# ⚡ Solar2Matter V7.0 Modular

[![Platform](https://img.shields.io/badge/Platform-ESP32--S3%20%7C%20ESP32--C6%20%7C%20ESP32%20%7C%20ESP8266-0284c7?style=flat-square)](https://www.espressif.com/)
[![Protocol](https://img.shields.io/badge/Smart%20Home-Matter%20Bridge%20%7C%20MQTT%20%7C%20WebSocket-22c55e?style=flat-square)](#)
[![Inverter](https://img.shields.io/badge/Inverter-Voltronic%20PI30%20%7C%20Solar2MQTT-f59e0b?style=flat-square)](#)
[![License](https://img.shields.io/badge/License-MIT-64748b?style=flat-square)](LICENSE)

**Solar2Matter** is a modular, local-first ESP32 **Matter Bridge & Distributed Smart Load Ecosystem** for **Voltronic / Axpert hybrid solar inverters** (via direct RS232 PI30 or Solar2MQTT WebSocket). It bridges live solar telemetry into **eWeLink (NSPanel Pro 120), Tuya, Apple Home, Google Home, and Home Assistant** with zero cloud dependency, plus local OLED displays, WS2812B LED gauges, lightweight Open-Meteo solar weather forecasting, Emergency AP failover, and wireless Satellite Nodes (including native **Sonoff DUALR3-POW V1.6 + CSE7761** dual-channel energy metering).

> **العربية:** نظام **Solar2Matter V7.0 Modular** هو جسر **Matter** ومنظومة إدارة طاقة شمسية وأحمال منزلية موزّعة لإنفرترات **Voltronic / Axpert** (عبر السيريال المباشر PI30 أو Solar2MQTT)، يعمل محلياً بالكامل ويعرض القراءات مباشرة على تطبيق **eWeLink وشاشة NSPanel Pro 120** وTuya وHome Assistant، مع دعم شاشات OLED، حبلي الليد WS2812B، طقس Open-Meteo الخفيف، شبكة الطوارئ، والعقد الطرفية اللاسلكية ومنها لوحات **Sonoff DUALR3-POW V1.6** بشريحة قياس الطاقة المزدوجة `CSE7761`.

---

## 📸 Screenshots & Hardware Showcase | لقطات الواجهة والعتاد

> **Note:** Placeholder images are included in `docs/images/`. Simply overwrite them with your own screenshots/photos using the same filenames and GitHub will display them automatically.

| Arabic Dashboard (`RTL`) | English Dashboard (`LTR`) |
| :---: | :---: |
| ![Arabic Dashboard](docs/images/dashboard_ar.png) | ![English Dashboard](docs/images/dashboard_en.png) |

| eWeLink / NSPanel Pro Matter Cards | Master Hardware Setup | Satellite / DUALR3 Setup |
| :---: | :---: | :---: |
| ![Matter Cards](docs/images/ewelink_matter_cards.png) | ![Master Hardware](docs/images/hardware_master_setup.png) | ![Satellite Hardware](docs/images/hardware_satellite_dualr3.png) |

---

## ✨ Key Features | الميزات الرئيسية

### 🧠 Master Node (`Solar2Matter_Master_V7_0` — XIAO ESP32-S3 / C6)
* **Anti-Offline Matter Bridge:** Exposes **8 fully configurable bridged cards** (Temperature, Humidity, Illuminance/Watts, On/Off Switch) with fixed per-slot `UniqueID`, smart deadband throttling, periodic `Reachable` refresh, and **Multi-Admin** commissioning window.
* **Dual Inverter Input:** Connect via **Solar2MQTT WebSocket** over Wi-Fi OR directly via **Voltronic PI30 RS232** (`MAX3232` at `3.3V`, `2400 bps`).
* **Lightweight Weather & Solar Forecast (`weather.h`):** Fetches current temperature, humidity, cloud cover `%`, solar irradiance ($\text{W/m}^2$), and tomorrow's sunshine hours & solar energy ($\text{MJ}$) over plain **HTTP** (Open-Meteo, no TLS RAM overhead).
* **Multi-Node Satellite Manager (`nodes_mgr.h`):** Auto-discovers up to **6 wireless satellite nodes**, shows per-channel Voltage, Frequency, Current (A), Power (W), total satellite load, and provides instant two-way relay control.
* **Emergency AP Failover (`network_emg.h`):** Automatically opens a dedicated `Solar2Matter-EMG` (`192.168.50.1`) hotspot if the main router drops, keeping satellite nodes and load-shedding relays operational.
* **Local Visuals & Integrations:** 3-page rotating `0.96"` I2C OLED (with burn-in pixel shift), Dual `WS2812B` LED bar gauges (with auto night dimming), built-in zero-dependency **MQTT 3.1.1** publisher, daily `kWh` energy counters, **Web OTA**, and polished **AR/EN** Web UI.

### 🛰️ Satellite Node (`Solar2Matter_Satellite_V3_0` — DUALR3 / XIAO / ESP32 / ESP8266)
* **Native Sonoff DUALR3-POW V1.6 Support:** Built-in zero-dependency **`CSE7761`** dual-channel metering driver (`Serial2`, `38400 8E1`) reading Voltage, Frequency, Current (A), and Active Power (W) on both outputs independently, with web-adjustable calibration (`Cal V / I1 / I2`).
* **Local Safety & Wall Switches:** Per-channel **Overload Protection** (auto-cuts after 3s over limit and alerts Master), physical wall switches (`SW1/SW2`), and `Fail-Safe` relay behavior on link loss.
* **Multi-Board Support & USB Safety Guard:** Works on `Sonoff DUALR3` (`ESP32`), `XIAO ESP32-C6/S3`, generic `ESP32`, and `ESP8266` (`NodeMCU / D1 Mini` with built-in EEPROM JSON storage). Includes a compile-time `#error` guard preventing accidental DUALR3 flashing on XIAO C6 (protecting `GPIO13` USB D+).
* **Wireless Web OTA:** Browser-based `.bin` firmware updates for both `ESP32` and `ESP8266` nodes.

---

## 🗂️ Repository Structure | هيكلية المشروع

```text
Solar2Matter/
├── README.md
├── LICENSE
├── firmware/
│   ├── Solar2Matter_Master_V7_0/          # Open .ino in Arduino IDE (10 clean modular tabs)
│   │   ├── Solar2Matter_Master_V7_0.ino   # Main setup/loop & Feature Flags
│   │   ├── config.h                       # Pinouts (XIAO S3/C6), structs, NVS, 8 Matter Slots
│   │   ├── nodes_mgr.h                    # Multi-Node Registry (up to 6 nodes) & relay queue
│   │   ├── weather.h                      # Open-Meteo HTTP weather & solar forecast
│   │   ├── matter_bridge.h                # Anti-Offline Matter Bridge & Multi-Admin
│   │   ├── inverter.h                     # Voltronic PI30 Serial & Solar2MQTT WebSocket
│   │   ├── oled_display.h                 # 0.96" I2C SSD1306 (3 pages)
│   │   ├── leds_ws2812.h                  # Dual WS2812B strips & Smart Status LED
│   │   ├── network_emg.h                  # Wi-Fi, Static IP, Emergency AP, Watchdog, MQTT
│   │   └── web_ui.h                       # Bilingual AR/EN Dashboard, Mapping, Settings & OTA
│   └── Solar2Matter_Satellite_V3_0/       # Open .ino in Arduino IDE (8 clean modular tabs)
│       ├── Solar2Matter_Satellite_V3_0.ino# Main entry (#define SAT_BOARD_SONOFF_DUALR3)
│       ├── board_config.h                 # Auto pinouts + USB compile-time safety guard
│       ├── sat_storage.h                  # NVS (ESP32) / EEPROM JSON (ESP8266)
│       ├── cse7761.h                      # Native Chipsea CSE7761 driver (38400 8E1)
│       ├── sat_hardware.h                 # Relays, Overload Cut, SW1/SW2, OLED, WS2812B
│       ├── sat_network.h                  # Wi-Fi, Emergency Failover & Master V7.0 sync
│       ├── sat_ota.h                      # Web OTA for ESP32 & ESP8266
│       └── sat_web.h                      # Bilingual AR/EN UI with live metering & OTA
└── docs/
    ├── diagrams/                          # High-resolution wiring & flashing schematics
    └── images/                            # Screenshots & hardware photos (placeholders ready)
```

---

## 🔌 Wiring Diagrams | مخططات التوصيل

### 1. Master Node — XIAO ESP32-S3 / C6 + OLED + WS2812B + MAX3232
![Master Wiring Diagram](docs/diagrams/master_wiring_xiao_s3_c6.png)

| Function | XIAO Pin | XIAO ESP32-S3 GPIO | XIAO ESP32-C6 GPIO | Notes |
| :--- | :---: | :---: | :---: | :--- |
| **Battery Strip (`WS2812B`)** | `D1` | `GPIO2` | `GPIO1` | Via `330Ω` resistor |
| **Load Strip (`WS2812B`)** | `D2` | `GPIO3` | `GPIO2` | Via `330Ω` resistor |
| **OLED `I2C SDA`** | `D4` | `GPIO5` | `GPIO22` | `0.96"` SSD1306 (`0x3C/0x3D`) |
| **OLED `I2C SCL`** | `D5` | `GPIO6` | `GPIO23` | Powered by `3.3V` |
| **PI30 `TX` -> `MAX3232 RXD`** | `D6` | `GPIO43` | `GPIO16` | Optional Direct Serial (`2400 bps`) |
| **PI30 `RX` <- `MAX3232 TXD`** | `D7` | `GPIO44` | `GPIO17` | Power MAX3232 with **`3.3V` ONLY** |
| **Ext Matter LED (Optional)** | `D0` | `GPIO1` | `GPIO0` | Enable `USE_EXTERNAL_MATTER_LED 1` |

---

### 2. Satellite Node — ESP8266 (NodeMCU / D1 Mini) & XIAO C6/S3
![Satellite Wiring Diagram](docs/diagrams/satellite_wiring_esp8266_xiao.png)

---

### 3. WS2812B Addressable LED Strips Power & Data Wiring
![WS2812B LED Wiring](docs/diagrams/ws2812b_led_wiring.png)

---

### 4. Sonoff DUALR3-POW V1.6 Pinout & Safe 3.3V Flashing
> ⚠️ **DANGER — HIGH VOLTAGE:** Disconnect `220V AC` completely before opening or connecting any programmer (`USB-TTL` or `XIAO C6`) to a Sonoff DUALR3. Board `GND` is NOT isolated from AC mains. Do NOT connect external OLED or LED strips to a DUALR3 running on `220V`.

![Sonoff DUALR3 Flashing & Pinout](docs/diagrams/dualr3_flashing_pinout.png)

---

## 🛠️ Arduino IDE Build & Flash Guide | دليل التجميع والرفع

### Required Libraries | المكتبات المطلوبة
Install via **Arduino IDE Library Manager**:
1. `ArduinoJson` (v7.x)
2. `WebSockets` by Markus Sattler *(Master only)*
3. `Adafruit GFX Library` & `Adafruit SSD1306` *(if OLED enabled)*
4. `Adafruit NeoPixel` *(if WS2812B strips enabled)*

### Board Settings | إعدادات اللوحات

| Target | Sketch Folder | Board in Arduino IDE | Key Setting |
| :--- | :--- | :--- | :--- |
| **Master** | `firmware/Solar2Matter_Master_V7_0` | `XIAO_ESP32S3` or `XIAO_ESP32C6` | Partition: **Huge APP (3MB No OTA)** or **Default 4MB / 8MB with OTA** |
| **Satellite (XIAO / ESP8266)** | `firmware/Solar2Matter_Satellite_V3_0` | `XIAO_ESP32C6` / `NodeMCU 1.0` | Keep `#define SAT_BOARD_SONOFF_DUALR3 0` |
| **Satellite (Sonoff DUALR3)** | `firmware/Solar2Matter_Satellite_V3_0` | `ESP32 Dev Module` | Set `#define SAT_BOARD_SONOFF_DUALR3 1`, **Flash Mode: `DOUT`**, **4MB** |

### First Boot Setup | الإعداد الأول
1. Power the board and connect your phone to **`Solar2Matter-Setup`** (Master) or **`Solar2Matter-Sat-Setup`** (Satellite).
2. Open **`http://192.168.4.1`** in your browser, configure Wi-Fi, Inverter source (or Master IP), and click **Save & Reboot**.
3. On the Master dashboard, open **Settings** to copy the unique **Matter Pairing Code / QR** and pair it with **eWeLink / NSPanel Pro / Tuya / Google Home**.

---

## 👤 Author & License | المطور والترخيص
Developed by **Nour Almoslem (`foxnor1`)** — Licensed under the [MIT License](LICENSE).
