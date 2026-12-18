#pragma once
#include "Arduino.h"

#define STATION_ID        "ngoai_troi"  

#define SAMPLE_PERIOD_MS  5000
#define HIST_INTERVAL_S   300           
#define QUEUE_LEN         20

#define STACK_SENSOR      6144
#define STACK_UPLOAD      14336

#define DHT_PIN            26
#define GP2Y1010_LED_PIN   27
#define GP2Y1010_VO_PIN    34

#define PIN_BTN_WIFI          0                    // nút BOOT trên board
#define BTN_HOLD_MS           3000                          
#define WM_PORTAL_TIMEOUT_S   300                  
#define WIFI_LOST_RESTART_MS  (10UL * 60UL * 1000UL) // mất Wi-Fi quá 10 phút thì tự khởi động lại
#define STACK_BUTTON          2048
#define PRIO_BUTTON           1
#define PRIO_UPLOAD    1
#define PRIO_SENSOR    2 
#define CORE_APP       1

#define WM_BOOT_PORTAL_TIMEOUT_S  120      // cổng cấu hình lúc khởi động
#define WIFI_RECONNECT_MS         20000UL  // giãn cách giữa các lần WiFi.reconnect()
#define FB_NOT_READY_MS           60000UL  // Wi-Fi còn mà Firebase chưa sẵn sàng quá lâu thì begin() lại

void  setupGP2Y1010(uint8_t pinLed, uint8_t pinVo);
bool  readGP2Y1010(float &bui_min);   // ug/m3, tương đối so với mốc nền
void  calibrateGP2Y1010();            // lấy Vo hiện tại làm mốc "không bụi"
float getGP2Y1010Vo();                // Vo đo lần gần nhất V
float getGP2Y1010Baseline();          // mốc đang dùng để debug

//dht22
void setupDHT22(uint8_t pin);
bool readDHT22(float &nhiet_do, float &do_am);

//ccs811
bool setupCCS811();
void updateCCS811Environment(float nhiet_do, float do_am);
bool readCCS811(float &co2);