#pragma once
/*
 * weather.h — Lightweight Open-Meteo HTTP Client (No TLS / RAM-Safe for Matter)
 * عميل الطقس الخفيف عبر Open-Meteo (HTTP عادي بدون TLS لحماية ذاكرة Matter)
 */

uint32_t lastWxAttemptMs = 0;
String   wxStatusMsg     = "Waiting...";
float    wxTmrwSunHrs    = 0.0f;

// Fetch current weather & tomorrow solar forecast | جلب الطقس الحالي وتوقعات شمس الغد
bool fetchOpenMeteoHttp() {
  if (!cfgWxEn) {
    wxStatusMsg = "Disabled";
    return false;
  }
  if (WiFi.status() != WL_CONNECTED) {
    wxStatusMsg = "No WiFi";
    return false;
  }

  WiFiClient client;
  HTTPClient http;
  char url[384]; // 384 bytes prevents URL truncation | 384 بايت لمنع قصّ الرابط
  snprintf(url, sizeof(url),
           "http://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f"
           "&current=temperature_2m,relative_humidity_2m,cloud_cover,shortwave_radiation,weather_code"
           "&daily=weather_code,temperature_2m_max,temperature_2m_min,sunshine_duration,daylight_duration,shortwave_radiation_sum"
           "&forecast_days=2&timezone=auto",
           cfgWxLat, cfgWxLon);

  http.useHTTP10(true);   // Disable chunked transfer encoding | تعطيل تقطيع HTTP/1.1 لتوافق ArduinoJson
  http.setTimeout(4000);
  if (!http.begin(client, url)) {
    wxStatusMsg = "Begin Err";
    Serial.println("[WX] HTTP begin failed");
    return false;
  }

  int code = http.GET();
  if (code != 200) {
    wxStatusMsg = "HTTP " + String(code);
    Serial.printf("[WX] %s\n", wxStatusMsg.c_str());
    http.end();
    return false;
  }

  String payload = http.getString();
  http.end();

  JsonDocument filter;
  filter["current"]["temperature_2m"]        = true;
  filter["current"]["relative_humidity_2m"]  = true;
  filter["current"]["cloud_cover"]           = true;
  filter["current"]["shortwave_radiation"]   = true;
  filter["current"]["weather_code"]          = true;
  filter["daily"]["weather_code"]            = true;
  filter["daily"]["temperature_2m_max"]      = true;
  filter["daily"]["temperature_2m_min"]      = true;
  filter["daily"]["sunshine_duration"]       = true;
  filter["daily"]["daylight_duration"]       = true;
  filter["daily"]["shortwave_radiation_sum"] = true;

  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, payload, DeserializationOption::Filter(filter));
  if (err) {
    wxStatusMsg = "JSON Err";
    Serial.printf("[WX] JSON Error: %s\n", err.c_str());
    return false;
  }

  JsonObjectConst cur = doc["current"].as<JsonObjectConst>();
  if (cur.isNull()) {
    wxStatusMsg = "No Data";
    return false;
  }

  wx.tempC       = cur["temperature_2m"]       | 0.0f;
  wx.humidity    = cur["relative_humidity_2m"] | 0;
  wx.cloudPct    = cur["cloud_cover"]          | 0;
  wx.solarRadWm2 = cur["shortwave_radiation"]  | 0.0f;
  wx.wmoCode     = cur["weather_code"]         | 0;

  JsonObjectConst day = doc["daily"].as<JsonObjectConst>();
  if (!day.isNull()) {
    wx.tmrwWmoCode = day["weather_code"][1]            | wx.wmoCode;
    wx.tmrwMaxC    = day["temperature_2m_max"][1]      | wx.tempC;
    wx.tmrwMinC    = day["temperature_2m_min"][1]      | wx.tempC;
    wx.tmrwRadMj   = day["shortwave_radiation_sum"][1] | 0.0f;
    float sunSec   = day["sunshine_duration"][1]       | 0.0f;
    float daySec   = day["daylight_duration"][1]       | 0.0f;
    wxTmrwSunHrs   = sunSec / 3600.0f;
    wx.tmrwCloudPct = (daySec > 60.0f)
                        ? constrain((int)round((1.0f - (sunSec / daySec)) * 100.0f), 0, 100)
                        : wx.cloudPct;
  }

  wx.valid       = true;
  wx.lastFetchMs = millis();
  wxStatusMsg    = "OK";
  Serial.printf("[WX] OK -> %.1fC | RH:%d%% | Cloud:%d%% | Rad:%.0fW/m2 | Tmrw Sun:%.1fh\n",
                wx.tempC, wx.humidity, wx.cloudPct, wx.solarRadWm2, wxTmrwSunHrs);
  return true;
}

// Periodic non-blocking weather scheduler | مجدول تحديث الطقس الدوري
void loopWeatherFetch() {
  if (!cfgWxEn || apMode || WiFi.status() != WL_CONNECTED) return;
  uint32_t now = millis();
  // Wait 12s after boot so Matter & Wi-Fi settle first | انتظار 12 ثانية بعد الإقلاع لاستقرار الشبكة وMatter
  if (!wx.valid && now < 12000UL) return;

  uint32_t intervalMs = wx.valid ? ((uint32_t)cfgWxMin * 60000UL) : 30000UL;
  if (lastWxAttemptMs == 0 || (now - lastWxAttemptMs) >= intervalMs) {
    lastWxAttemptMs = now;
    fetchOpenMeteoHttp();
  }
}
