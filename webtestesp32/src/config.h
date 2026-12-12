#pragma once
#include "Arduino.h"

#define STATION_ID        "trong_nha"  
#define SIMULATE_BOTH     0             // upload.cpp vẫn còn khối #if SIMULATE_BOTH

#define SAMPLE_PERIOD_MS  5000
#define HIST_INTERVAL_S   300           
#define QUEUE_LEN         20

#define STACK_SENSOR      6144
#define STACK_UPLOAD      10240

#define DHT_PIN            14
#define GP2Y1010_LED_PIN   27
#define GP2Y1010_VO_PIN    34

void  setupGP2Y1010(uint8_t pinLed, uint8_t pinVo);
bool  readGP2Y1010(float &bui_min);   // ug/m3, tương đối so với mốc nền
void  calibrateGP2Y1010();            // lấy Vo hiện tại làm mốc "không bụi"
float getGP2Y1010Vo();                // Vo đo lần gần nhất (V), để debug
float getGP2Y1010Baseline();          // mốc đang dùng để debug

//dht22
void setupDHT22(uint8_t pin);
bool readDHT22(float &nhiet_do, float &do_am);

//ccs811
bool setupCCS811();
void updateCCS811Environment(float nhiet_do, float do_am);
bool readCCS811(float &co2);