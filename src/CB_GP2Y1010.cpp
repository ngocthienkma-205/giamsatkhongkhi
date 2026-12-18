
#include <math.h>
#include "config.h"

#define T_LED_TRUOC_US 280   // bật led 280us rồi đọc
#define T_LED_SAU_US   40    // đọc xong chờ 40us rồi tắt led
#define T_LED_OFF_US   9680  // tắt led để đủ chu kỳ 10ms

#define ADC_MAX        4095.0f
#define V_REF          3.3f
#define HE_SO_CHIA_AP  1.5f

#define V_MAC_DINH     0.2f  // V khi kk sạch
#define HE_SO_BUI      0.2f // = (0.1mg/m3)/K (sau đó *1000 để ra ug/m3)
#define SO_MAU         10    // số mẫu lấy trung bình

static uint8_t g_pinLed = 255;
static uint8_t g_pinVo  = 255;
static float g_Vo = NAN;
void setupGP2Y1010(uint8_t pinLed, uint8_t pinVo)
 {
  g_pinLed = pinLed;
  g_pinVo = pinVo;

  pinMode(g_pinLed, OUTPUT);
  digitalWrite(g_pinLed, HIGH);

  analogReadResolution(12); 
  analogSetPinAttenuation(g_pinVo, ADC_11db); 
 }

 static float docDienApCB()
 {
    digitalWrite(g_pinLed, LOW);
    delayMicroseconds(T_LED_TRUOC_US); // delay 280us

    float Vadc = analogReadMilliVolts(g_pinVo); // đọc adc tại Vo 

    delayMicroseconds(T_LED_SAU_US); // delay 40us 
    digitalWrite(g_pinLed, HIGH); // tắt led
    delayMicroseconds(T_LED_OFF_US); // delay 9680us để đủ chu kỳ 10ms

    return (Vadc/1000.0f )* HE_SO_CHIA_AP; // V thực tế = V * 1,5
 }


bool readGP2Y1010(float &bui_min)
 {
    bui_min = NAN;

    if (g_pinLed == 255 || g_pinVo == 255) {
        return false; // chưa setup
    }

    float tong = 0.0f;
    for(int i = 0; i < SO_MAU; i++)
    {
        tong += docDienApCB();
    }
    float vTb = tong / SO_MAU; // điện áp trung bình

    if (vTb < 0.00f || vTb > 4.70f)
    {
        return false; 
    }

    g_Vo = vTb; 
    float bui = (vTb - V_MAC_DINH) * HE_SO_BUI; // tính nồng độ bụi
    if (bui <= 0.00f) {
        bui = 0.0f;
    }

    bui_min = bui*1000.0f; 
    return true; 
 } 

void  calibrateGP2Y1010()    {}
float getGP2Y1010Vo()       { return g_Vo; }
float getGP2Y1010Baseline() { return V_MAC_DINH; }