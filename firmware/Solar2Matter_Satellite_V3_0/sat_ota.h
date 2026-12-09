#pragma once
/*
 * sat_ota.h — Wireless Web OTA Firmware Update Handler (ESP32 & ESP8266)
 * معالج تحديث فيرموير العقدة لاسلكياً من المتصفح لكل من ESP32 و ESP8266
 */

void registerSatelliteOtaRoutes() {
  server.on("/api/ota", HTTP_POST, []() {
    bool ok = !Update.hasError();
    server.sendHeader("Connection", "close");
    server.send(ok ? 200 : 500, "application/json", ok ? "{\"ok\":true}" : "{\"ok\":false}");
    if (ok) {
      pendingReboot = true;
      rebootAtMs    = millis() + 1000UL;
    }
  }, []() {
    HTTPUpload& upload = server.upload();
    if (upload.status == UPLOAD_FILE_START) {
      Serial.printf("[SAT-OTA] Start: %s\n", upload.filename.c_str());
#if defined(ESP8266)
      uint32_t maxSketchSpace = (ESP.getFreeSketchSpace() - 0x1000) & 0xFFFFF000;
      if (!Update.begin(maxSketchSpace)) Update.printError(Serial);
#else
      if (!Update.begin(UPDATE_SIZE_UNKNOWN)) Update.printError(Serial);
#endif
    } else if (upload.status == UPLOAD_FILE_WRITE) {
      if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
        Update.printError(Serial);
      }
    } else if (upload.status == UPLOAD_FILE_END) {
      if (Update.end(true)) {
        Serial.printf("[SAT-OTA] Success: %u bytes\n", upload.totalSize);
      } else {
        Update.printError(Serial);
      }
    }
  });
}
