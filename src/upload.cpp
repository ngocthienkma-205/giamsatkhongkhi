#include <WiFi.h>
#include <WiFiManager.h>
#include <time.h>
#include <string.h>
#include <Firebase_ESP_Client.h>
#include "upload.h"
#include "SENSOR_DATA.h"
#include "config.h"
#include "secrets.h"

extern QueueHandle_t qSample;   // tạo trong main.cpp

static FirebaseData   fbdo;     // chỉ taskUpload được dùng
static FirebaseAuth   auth;
static FirebaseConfig fbcfg;
static TaskHandle_t   s_uploadTask = nullptr;   // để taskButton báo cho taskUpload

static String apName() { return String("AirStation-") + STATION_ID; }

static void syncTime() {
  configTime(7 * 3600, 0, "vn.pool.ntp.org", "time.google.com", "time.cloudflare.com");
  Serial.print("[UPLOAD] Dong bo NTP");
  unsigned long t0 = millis();
  while (time(nullptr) < 1700000000 && millis() - t0 < 30000) { delay(500); Serial.print("."); }
}

void upload_init() {
  WiFi.mode(WIFI_STA);
  {
    WiFiManager wm;                          // cục bộ: xong việc là giải phóng RAM
    wm.setConnectTimeout(20);
    wm.setConfigPortalTimeout(WM_PORTAL_TIMEOUT_S);
    wm.setBreakAfterConfig(true);

    Serial.println("[WIFI] Dang ket noi bang Wi-Fi da luu...");
    if (!wm.autoConnect(apName().c_str(), WM_AP_PASS)) {
      delay(1000);
      ESP.restart();
    }
  }
  WiFi.mode(WIFI_STA);                    
  Serial.printf("[WIFI] OK, SSID: %s, IP: %s\n", WiFi.SSID().c_str(), WiFi.localIP().toString().c_str());

  syncTime();

  fbcfg.database_url = DATABASE_URL;
  fbcfg.signer.tokens.legacy_token = DATABASE_SECRET;
  Firebase.reconnectWiFi(true);
  Firebase.begin(&fbcfg, &auth);
  fbdo.setBSSLBufferSize(2048, 1024);      
  fbdo.setResponseSize(1024);
}

// ở cổng cấu hình 
static void openPortal() {
  WiFiManager wm;
  Serial.printf("[WIFI] Mo cong cau hinh");
  wm.setConfigPortalTimeout(WM_PORTAL_TIMEOUT_S);
  wm.setBreakAfterConfig(true);
  bool saved = wm.startConfigPortal(apName().c_str(), WM_AP_PASS);

  WiFi.mode(WIFI_STA);
  if (WiFi.status() != WL_CONNECTED) WiFi.begin();   
}

// Gửi 1 mẫu cho 1 trạm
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
  uint32_t offSince = 0;                      
  s_uploadTask = xTaskGetCurrentTaskHandle();

  for (;;) {
    if (ulTaskNotifyTake(pdTRUE, 0) > 0) openPortal();            

    if (xQueueReceive(qSample, &s, pdMS_TO_TICKS(500)) != pdTRUE) continue;

    // Mất mạng: chờ ngay tại đây, mẫu mới vẫn xếp vào queue
    while (WiFi.status() != WL_CONNECTED || !Firebase.ready()) {
      if (ulTaskNotifyTake(pdTRUE, 0) > 0) openPortal();
      if (WiFi.status() != WL_CONNECTED) {
        if (offSince == 0) offSince = millis();
        else if (millis() - offSince > WIFI_LOST_RESTART_MS) {
          Serial.println("[WIFI] Mat Wi-Fi qua lau, khoi dong lai");
          ESP.restart();
        }
        WiFi.reconnect();
      } else {
        offSince = 0;
      }
      vTaskDelay(pdMS_TO_TICKS(2000));
    }
    offSince = 0;

    bool timeOk   = s.ts > 1700000000;                       
    bool saveHist = timeOk && (s.ts - lastHistTs >= HIST_INTERVAL_S);

    bool ok = false;
    for (int i = 0; i < 3 && !ok; i++) {                     // lỗi thì thử lại tối đa 3 lần
      ok = sendStation(STATION_ID, s, saveHist);
      if (!ok) vTaskDelay(pdMS_TO_TICKS(1000));
    }
  }
}

void taskButton(void*) {
  pinMode(PIN_BTN_WIFI, INPUT_PULLUP);
  uint32_t pressedAt = 0;
  bool fired = false;

  for (;;) {
    if (digitalRead(PIN_BTN_WIFI) == LOW) {
      if (pressedAt == 0) pressedAt = millis();
      if (!fired && millis() - pressedAt >= BTN_HOLD_MS) {
        fired = true;
        Serial.println("[BTN] Giu du lau -> mo cong cau hinh Wi-Fi");
        if (s_uploadTask) xTaskNotifyGive(s_uploadTask);
      }
    } else {
      pressedAt = 0;
      fired = false;
    }
    vTaskDelay(pdMS_TO_TICKS(50));
  }
}