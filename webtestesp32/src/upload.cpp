#include <WiFi.h>
#include <time.h>
#include <string.h>
#include <Firebase_ESP_Client.h>
#include "upload.h"
#include "sensor_data.h"
#include "config.h"
#include "secrets.h"

extern QueueHandle_t qSample;   // tạo trong main.cpp

static FirebaseData   fbdo;     // chỉ taskUpload được dùng, không dùng chung với task khác
static FirebaseAuth   auth;
static FirebaseConfig fbcfg;

static void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("[UPLOAD] Dang ket noi WiFi");
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.printf("\n[UPLOAD] WiFi OK, IP: %s\n", WiFi.localIP().toString().c_str());
}

static void syncTime() {
  configTime(7 * 3600, 0, "pool.ntp.org", "time.google.com");
  Serial.print("[UPLOAD] Dong bo NTP");
  unsigned long t0 = millis();
  while (time(nullptr) < 1700000000 && millis() - t0 < 15000) { delay(300); Serial.print("."); }
  Serial.println(time(nullptr) > 1700000000 ? "\n[UPLOAD] NTP OK" : "\n[UPLOAD] NTP FAIL");
}

void upload_init() {
  connectWiFi();
  syncTime();
  fbcfg.database_url = DATABASE_URL;
  fbcfg.signer.tokens.legacy_token = DATABASE_SECRET;
  Firebase.reconnectWiFi(true);
  Firebase.begin(&fbcfg, &auth);
}

// Gửi 1 mẫu cho 1 trạm: /<station>/cam_bien và (nếu saveHist) /<station>/lich_su/<ts>
static bool sendStation(const char* station, const Sample& s, bool saveHist) {
  FirebaseJson j;
  if (!isnan(s.nhiet_do)) j.set("nhiet_do", s.nhiet_do);
  if (!isnan(s.do_am))    j.set("do_am",    s.do_am);
  if (!isnan(s.co2))      j.set("co2",      s.co2);
  if (!isnan(s.bui_min))  j.set("bui_min",  s.bui_min);
  j.set("ts", (int)s.ts);

  String base = String("/") + station;
  String pNow = base + "/cam_bien";
  if (!Firebase.RTDB.setJSON(&fbdo, pNow.c_str(), &j)) {
    Serial.printf("[UPLOAD] Loi %s: %s\n", pNow.c_str(), fbdo.errorReason().c_str());
    return false;
  }
  Serial.printf("[UPLOAD] %s T=%.1f H=%.1f CO2=%.0f PM=%.1f\n",
                station, s.nhiet_do, s.do_am, s.co2, s.bui_min);

  if (saveHist) {
    String pHis = base + "/lich_su/" + String((unsigned long)s.ts);
    if (!Firebase.RTDB.setJSON(&fbdo, pHis.c_str(), &j))
      Serial.printf("[UPLOAD] Loi %s: %s\n", pHis.c_str(), fbdo.errorReason().c_str());
  }
  return true;
}

void taskUpload(void*) {
  Sample s;
  uint32_t lastHistTs = 0;

  for (;;) {
    // chờ mẫu mới từ queue 
    if (xQueueReceive(qSample, &s, portMAX_DELAY) != pdTRUE) continue;

    // mất mạng, chờ tại đây, mẫu tiếp theo xếp vào queue
    while (WiFi.status() != WL_CONNECTED || !Firebase.ready()) {
      if (WiFi.status() != WL_CONNECTED) WiFi.reconnect();
      vTaskDelay(pdMS_TO_TICKS(2000));
    }

    bool timeOk   = s.ts > 1700000000;                       // NTP đã đúng giờ
    bool saveHist = timeOk && (s.ts - lastHistTs >= HIST_INTERVAL_S);

    bool ok = false;
    for (int i = 0; i < 3 && !ok; i++) {                   
      ok = sendStation(STATION_ID, s, saveHist);
      if (!ok) vTaskDelay(pdMS_TO_TICKS(1000));
    }
    if (ok && saveHist) lastHistTs = s.ts;
  }
}