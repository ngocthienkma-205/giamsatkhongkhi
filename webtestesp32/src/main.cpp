#include <Arduino.h>
#include <time.h>
#include "config.h"
#include "SENSOR_DATA.h"
#include "sensor.h"
#include "upload.h"

QueueHandle_t qSample;

static void taskSensor(void *)
{
  sensor_init();
  TickType_t last = xTaskGetTickCount();

  for (;;)
  {
    Sample s;
    s.nhiet_do = s.do_am = s.co2 = s.bui_min = NAN; // mac dinh "chua co"
    s.ts = 0;

    uint32_t t0 = millis();
    bool ok = sensor_read(s);
    uint32_t dt = millis() - t0;

    if (ok)
    {
      s.ts = (uint32_t)time(nullptr); // gio luc do, khong phai luc gui
      if (xQueueSend(qSample, &s, 0) != pdTRUE)
      { // queue day: bo mau cu nhat
        Sample dump;
        xQueueReceive(qSample, &dump, 0);
        xQueueSend(qSample, &s, 0);
        Serial.println("[SENSOR] queue day");
      }
    }

    //hiệu chuẩn bụi mịn
    while (Serial.available())
    {
      char c = (char)Serial.read();
      if (c == 'c' || c == 'C')
      {
        sensor_calibrate_dust();
        Serial.println(">>> Da chot moc nen cam bien bui");
      }
    } 

    vTaskDelayUntil(&last, pdMS_TO_TICKS(SAMPLE_PERIOD_MS));
  }
}

void setup()
{
  Serial.begin(115200);
  qSample = xQueueCreate(QUEUE_LEN, sizeof(Sample));

  upload_init(); // noi Wi-Fi + dong bo gio truoc, de mau dau tien da co ts dung

  xTaskCreatePinnedToCore(taskUpload, "upload", STACK_UPLOAD, nullptr, 1, nullptr, 1);
  xTaskCreatePinnedToCore(taskSensor, "sensor", STACK_SENSOR, nullptr, 2, nullptr, 1);
}

void loop() { vTaskDelete(NULL); }