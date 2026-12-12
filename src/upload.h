#pragma once
#include <Arduino.h>

void upload_init();            // Wi-Fi, NTP, Firebase. Gọi 1 lần trong setup()
void taskUpload(void* arg);    // task RTOS: lấy mẫu từ qSample, gửi Firebase
void taskButton(void* arg);