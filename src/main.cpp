#include <Arduino.h>
#include <time.h>
#include "config.h"
#include "SENSOR_DATA.h"
#include "sensor.h"
#include "upload.h"

QueueHandle_t qSample;

static void taskSensor(void*) {
  sensor_init();
  TickType_t last = xTaskGetTickCount();

  for (;;) {
    Sample s;
    s.nhiet_do = s.do_am = s.co2 = s.bui_min = NAN;   // mac dinh "chua co"
    s.ts = 0;

    uint32_t t0 = millis();
    bool ok = sensor_read(s);
    uint32_t dt = millis() - t0;

    if (ok) {
      s.ts = (uint32_t)time(nullptr);                 // gio luc do
      if (xQueueSend(qSample, &s, 0) != pdTRUE) {     // queue day: bo mau cu nhat
        Sample dump;
        xQueueReceive(qSample, &dump, 0);
        xQueueSend(qSample, &s, 0);
        Serial.println("[SENSOR] queue day, bo mau cu nhat");
      }
    }

    Serial.printf("[SENSOR] T=%.1f H=%.1f CO2=%.0f PM=%.1f\n",
                  s.nhiet_do, s.do_am, s.co2, s.bui_min);


    vTaskDelayUntil(&last, pdMS_TO_TICKS(SAMPLE_PERIOD_MS));
  }
}

void setup() {
  Serial.begin(115200);
  qSample = xQueueCreate(QUEUE_LEN, sizeof(Sample));

  upload_init();   // Wi-Fi (da luu hoac mo cong cau hinh) + NTP + Firebase

  xTaskCreatePinnedToCore(taskUpload, "upload", STACK_UPLOAD, nullptr, PRIO_UPLOAD, nullptr, CORE_APP);
  xTaskCreatePinnedToCore(taskButton, "button", STACK_BUTTON, nullptr, PRIO_BUTTON, nullptr, CORE_APP);
  xTaskCreatePinnedToCore(taskSensor, "sensor", STACK_SENSOR, nullptr, PRIO_SENSOR, nullptr, CORE_APP);
}

void loop() { vTaskDelete(NULL); }