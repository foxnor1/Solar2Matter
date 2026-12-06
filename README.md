<p align="center">
  <img src="Solar2Matter/assets/banner.png" alt="Solar2Matter Banner" width="100%">
</p>

<h1 align="center">⚡ Solar2Matter</h1>

<p align="center">
  <b>Voltronic / Axpert Solar Inverter to Matter Bridge for ESP32-C6 & ESP32-S3</b><br>
  Dual-Source (Direct RS232 PI30 & Solar2MQTT WebSocket) • Dynamic Matter Mapping • Bilingual Web UI (EN / AR)
</p>

<p align="center">
  <img src="https://img.shields.io/badge/Platform-ESP32--C6%20%7C%20ESP32--S3-0284c7?style=flat-square&logo=espressif" alt="Platform">
  <img src="https://img.shields.io/badge/Protocol-Matter%20over%20Wi--Fi-22c55e?style=flat-square" alt="Matter">
  <img src="https://img.shields.io/badge/Inverter-Voltronic%20PI30-f59e0b?style=flat-square" alt="Voltronic">
  <img src="https://img.shields.io/badge/UI-Arabic%20%2F%20English-8b5cf6?style=flat-square" alt="Bilingual">
  <img src="https://img.shields.io/badge/License-MIT-slate?style=flat-square" alt="License">
</p>

---

## 📖 Overview

**Solar2Matter** turns a compact **Seeed Studio XIAO ESP32-C6** or **XIAO ESP32-S3** into a standalone, locally controlled **Matter Bridge** for **Voltronic / Axpert / MPP Solar** inverters.

It exposes live inverter telemetry directly to **eWeLink**, **Home Assistant**, **Apple Home**, and **Google Home** over **Matter**, without relying on external cloud services. You can operate it either **standalone via Direct RS232 (`MAX3232`)** or **over your local network via `Solar2MQTT` WebSocket (`/ws-status`)**—and switch between both modes anytime from the built-in web UI.

> **نبذة بالعربية:** مشروع **Solar2Matter** يحوّل لوحة **XIAO ESP32-C6** أو **XIAO ESP32-S3** إلى جسر **Matter** محلي بالكامل لربط إنفرترات **Voltronic** مع تطبيق **eWeLink** ومنظومات المنزل الذكي، مع واجهة ويب عربية/إنكليزية، ربط مرن لـ 8 حساسات، وخيار العمل المباشر عبر السيريال (`MAX3232`) أو عبر شبكة `Solar2MQTT`.

---

## ✨ Key Features

- **Dual Data Source Engine:**
  - **Direct Serial (`PI30`):** Non-blocking RS232 engine (`QMOD`, `QPIGS`, `QPIWS` + `CRC16-XMODEM`) at `2400 baud` via `MAX3232`.
  - **Solar2MQTT Network Mode:** Connects directly to an existing `Solar2MQTT` instance via `/ws-status` WebSocket.
- **8 Native Matter Endpoints (`Matter.h`):**
  - `2× Light Sensors (Lux)` — Ideal for high-range wattage telemetry (PV Power, Home Load).
  - `2× Temperature Sensors` — Ideal for decimal readings (Battery Voltage, Grid Voltage, Inverter Temp).
  - `2× Humidity Sensors (%)` — Ideal for percentages (Battery SoC %, Load %, Solar Coverage %).
  - `2× On/Off Switches` — Ideal for binary states (Grid Power Present, Battery Mode Active).
- **Dynamic Sensor Mapping (`/mapping`):** Map any of **18 live & derived inverter metrics** to any of the 8 Matter endpoints on the fly, with built-in **conflict detection** and instant NVS persistence (no reboot or re-pairing required).
- **Derived Metrics & Smart Filtering:**
  - Automatic calculation of **Battery Net Power (`W`)** and **Solar Load Coverage (`%`)**.
  - Optional **EMA Smoothing Filter** to suppress transient spikes while reacting instantly to large load/PV jumps.
  - **15-second Alert Latching** and **8-second Connection Debounce** to eliminate UI/status flickering.
- **Modern Bilingual Web UI (`AR` RTL / `EN` LTR):**
  - Live dashboard with embedded **SVG Sparklines** (5-minute rolling history for Battery, Load, and PV).
  - Custom smart alert thresholds (Low Battery %, High Inverter Temp °C, High Load W).
  - Captive Portal AP (`Solar2Matter-Setup`), **Primary + Backup Wi-Fi**, connectivity Watchdog, and REST JSON API (`/api/live`, `/api/history`) for Home Assistant / Node-RED.

---

## 📸 Screenshots

| Arabic Dashboard (`RTL`) | English Dashboard (`LTR`) |
| :---: | :---: |
| <img src="Solar2Matter/assets/dashboard_ar.png" alt="Arabic Dashboard" width="100%"> | <img src="Solar2Matter/assets/dashboard_en.png" alt="English Dashboard" width="100%"> |

| Dynamic Sensor Mapping (`/mapping`) | Settings & Dual Source (`/settings`) |
| :---: | :---: |
| <img src="Solar2Matter/assets/mapping.png" alt="Sensor Mapping" width="100%"> | <img src="Solar2Matter/assets/settings.png" alt="Settings Page" width="100%"> |

---

## 🔌 Hardware & Wiring (`Direct Serial Mode`)

> ⚠️ **HARDWARE SAFETY WARNING:**
> Voltronic RS232 ports operate at **±12V**. Never connect the inverter cable directly to ESP32 GPIO pins. Always use a **MAX3232** level shifter powered from **`3V3` ONLY** (do **not** use `5V` or legacy `MAX232` chips).

<p align="center">
  <img src="Solar2Matter/assets/wiring_max3232.png" alt="MAX3232 Wiring Diagram" width="90%">
</p>

### 1. TTL Side (`XIAO` ↔ `MAX3232`)

| MAX3232 Pin | XIAO ESP32-C6 | XIAO ESP32-S3 | Function |
| :--- | :--- | :--- | :--- |
| **VCC** | `3V3` | `3V3` | 3.3V Power **ONLY** |
| **GND** | `GND` | `GND` | Common Ground |
| **RXD** | `D6` (`GPIO16`) | `D6` (`GPIO43`) | ESP32 UART TX → MAX3232 |
| **TXD** | `D7` (`GPIO17`) | `D7` (`GPIO44`) | MAX3232 → ESP32 UART RX |

*(Note: Some clone MAX3232 modules invert TTL labels. If no data is received in Direct Serial mode, safely swap `D6` and `D7`.)*

### 2. RS232 Side (`MAX3232 DB9` ↔ `Voltronic RJ45`)

You can plug the original Voltronic **RJ45-to-DB9 cable** directly into the MAX3232 DB9 port, or wire a custom RJ45 connector (locking tab facing down, pins `1–8` left to right):

| Voltronic RJ45 Pin | DB9 Pin (Female) | Signal |
| :--- | :--- | :--- |
| **Pin 1** | **Pin 2 (`RX`)** | Inverter TX |
| **Pin 2** | **Pin 3 (`TX`)** | Inverter RX |
| **Pin 8** | **Pin 5 (`GND`)** | Signal Ground |

---

## 🛠️ Build & Flash (Arduino IDE)

### Prerequisites
1. **Arduino IDE 2.x** with **ESP32 Board Package (`arduino-esp32` v3.x+)** installed.
2. Install the following libraries via **Arduino Library Manager**:
   - `ArduinoJson` (v7.x) by Benoît Blanchon
   - `WebSockets` by Markus Sattler (Links2004)
   *(WiFi, WebServer, DNSServer, ESPmDNS, Preferences, and Matter are bundled with `arduino-esp32` 3.x).*

### Board Configuration

| Tool Setting | Seeed Studio XIAO ESP32-C6 | Seeed Studio XIAO ESP32-S3 |
| :--- | :--- | :--- |
| **Board** | `XIAO_ESP32C6` | `XIAO_ESP32S3` |
| **Partition Scheme** | `Huge APP (3MB No OTA/1MB SPIFFS)` | `8M with spiffs (3MB APP/1.5MB SPIFFS)` |
| **USB CDC On Boot** | `Enabled` | `Enabled` |
| **Flash Size** | `4MB (32Mb)` | `8MB (64Mb)` |
| **PSRAM** | N/A | `OPI PSRAM` |

> **XIAO ESP32-S3 Pin Update:** Before flashing onto `XIAO ESP32-S3`, update lines 15–17 of `Solar2Matter.ino` to:
> ```cpp
> constexpr int INV_TX_PIN   = 43; // D6 (GPIO43)
> constexpr int INV_RX_PIN   = 44; // D7 (GPIO44)
> constexpr int BTN_BOOT_PIN = 0;  // BOOT Button on S3
> ```

---

## 🚀 First-Time Setup & Matter Pairing

1. Power the board and connect your phone to the Wi-Fi hotspot **`Solar2Matter-Setup`**.
2. The captive portal opens automatically (or browse to `http://192.168.4.1`).
3. Enter your **Wi-Fi credentials**, select your data source (**`Solar2MQTT`** or **`Direct Serial`**), and click **Save & Reboot**.
4. Open `http://solar2matter.local` (or the board's IP address).
5. Go to **Settings (`/settings`)** to view the **Matter Manual Pairing Code** and **QR Code** link, then scan it in **eWeLink** (or any Matter controller).
6. Go to **Mapping (`/mapping`)** to assign your preferred inverter metrics to each of the 8 Matter endpoints.

*(Hold the onboard **BOOT** button for 5 seconds at any time to reset Wi-Fi credentials and reopen the Setup AP without erasing Matter pairing.)*

---

## 📡 Local JSON API

Integrate seamlessly with **Home Assistant (RESTful Sensor)** or **Node-RED**:

- `GET /api/live` — Live raw telemetry, derived metrics (`bnw`, `scov`), alert flags, Matter status, uptime, and free heap.
- `GET /api/history` — Rolling 5-minute history arrays (`bp`, `lw`, `pv`) used by the dashboard sparklines.

---

## 🙏 Credits, References & Dependencies

This project builds upon open-source libraries, community protocols, and hardware documentation:

- **[Solar2MQTT by softwarecrash](https://github.com/softwarecrash/Solar2MQTT)** — Inspiration for the `/ws-status` live WebSocket JSON telemetry structure and Voltronic inverter monitoring architecture.
-
- **Voltronic Power / Axpert PI30 Serial Protocol** — Community-documented RS232 command specification (`QMOD`, `QPIGS`, `QPIWS`) and `CRC16-XMODEM` framing used for standalone direct inverter communication.
- **[Espressif `arduino-esp32`](https://github.com/espressif/arduino-esp32) & [ESP-Matter](https://github.com/espressif/esp-matter)** — Core ESP32 Arduino framework and native Matter over Wi-Fi SDK (`Matter.h`).
- **[ArduinoJson](https://github.com/bblanchon/ArduinoJson)** by Benoît Blanchon — Lightweight JSON filtering and serialization.
- **[arduinoWebSockets](https://github.com/Links2004/arduinoWebSockets)** by Markus Sattler — Reliable WebSocket client implementation for ESP32.
- **[Seeed Studio XIAO ESP32-C6 / ESP32-S3](https://wiki.seeedstudio.com/)** — Hardware pinout and peripheral documentation.
- **Connectivity Standards Alliance (Matter) & eWeLink** — Smart home interoperability standard and Matter hub ecosystem.

---

## ⚠️ Disclaimer & License

Working with solar inverters and AC/DC power systems involves electrical hazards. Always double-check `3.3V` power and `MAX3232` isolation before connecting any cables. Use at your own risk.

Released under the **MIT License** — see the [LICENSE](LICENSE) file for details.
