
#include <math.h>
#include <Preferences.h>
#include "config.h"

#define T_LED_TRUOC_US 280   // bật led 280us rồi đọc
#define T_LED_SAU_US   40    // đọc xong chờ 40us rồi tắt led (tổng 320us)
#define T_LED_OFF_US   9680  // tắt led để đủ chu kỳ 10ms

#define HE_SO_CHIA_AP  1.5f  // cầu chia 10k/20k
#define HE_SO_BUI      0.2f  // mg/m3 trên mỗi V (0,1 mg/m3 / K, K = 0,5 V theo datasheet)
#define SO_MAU         10    // số xung lấy trung vị

#define HE_SO_NOI_MOC      0.0005f   // mốc nền nới lên rất chậm mỗi lần đo (cỡ vài giờ)
#define CHU_KY_LUU_MOC_MS  600000UL  // lưu mốc vào flash tối đa 10 phút/lần

static uint8_t     g_pinLed = 255;
static uint8_t     g_pinVo  = 255;
static Preferences g_prefs;
static float       g_base = NAN;     // mốc "không bụi" (V tại Vo)
static float       g_vo   = NAN;     // Vo lần đo gần nhất (V)
static float       g_baseDaLuu = NAN;
static uint32_t    g_lanLuuMs  = 0;

void setupGP2Y1010(uint8_t pinLed, uint8_t pinVo)
{
  g_pinLed = pinLed;
  g_pinVo = pinVo;

  pinMode(g_pinLed, OUTPUT);
  digitalWrite(g_pinLed, HIGH);

  analogReadResolution(12);
  analogSetPinAttenuation(g_pinVo, ADC_11db);

  g_prefs.begin("gp2y", false);
  float b = g_prefs.getFloat("base", NAN);   // nhớ mốc qua lần mất điện
  if (!isnan(b)) { g_base = b; g_baseDaLuu = b; }
}

// Một xung đo: trả về Vo thực tế (V). LED tắt đúng 320us, đủ chu kỳ 10ms.
static float docDienApCB()
{
  uint32_t t0 = micros();
  digitalWrite(g_pinLed, LOW);                                   // bật led
  while (micros() - t0 < T_LED_TRUOC_US) {}                      // 280us

  int mv = analogReadMilliVolts(g_pinVo);                        // đọc adc tại Vo (đã hiệu chuẩn)

  while (micros() - t0 < T_LED_TRUOC_US + T_LED_SAU_US) {}       // đủ 320us
  digitalWrite(g_pinLed, HIGH);                                  // tắt led
  while (micros() - t0 < T_LED_TRUOC_US + T_LED_SAU_US + T_LED_OFF_US) {}  // đủ 10ms

  return (mv / 1000.0f) * HE_SO_CHIA_AP;                         // V thực tế = V * 1,5
}

static void luuMocNeuCan()
{
  uint32_t now = millis();
  if (now - g_lanLuuMs < CHU_KY_LUU_MOC_MS) return;
  g_lanLuuMs = now;
  if (isnan(g_baseDaLuu) || fabsf(g_base - g_baseDaLuu) > 0.005f) {
    g_prefs.putFloat("base", g_base);
    g_baseDaLuu = g_base;
  }
}

bool readGP2Y1010(float &bui_min)
{
  bui_min = NAN;

  if (g_pinLed == 255 || g_pinVo == 255) {
    return false; // chưa setup
  }

  float v[SO_MAU];
  for (int i = 0; i < SO_MAU; i++) v[i] = docDienApCB();

  // sắp xếp chèn, lấy trung vị (chống gai nhiễu)
  for (int i = 1; i < SO_MAU; i++) {
    float k = v[i]; int j = i - 1;
    while (j >= 0 && v[j] > k) { v[j + 1] = v[j]; j--; }
    v[j + 1] = k;
  }
  float vTb = (v[SO_MAU / 2 - 1] + v[SO_MAU / 2]) / 2.0f;        // điện áp trung vị
  g_vo = vTb;

  // mất tín hiệu (0,075 V tại Vo = 0,05 V tại chân ADC) hoặc Vo cao bất thường
  if (vTb < 0.075f || vTb > 3.7f) return false;

  // mốc nền tự theo dõi: thấy thấp hơn thì hạ ngay, ngược lại nới lên rất chậm
  if (isnan(g_base))       g_base = vTb;
  else if (vTb < g_base)   g_base = vTb;
  else                     g_base += (vTb - g_base) * HE_SO_NOI_MOC;
  luuMocNeuCan();

  float bui = (vTb - g_base) * HE_SO_BUI;      // mg/m3, tương đối so với mốc
  if (bui < 0.0f) bui = 0.0f;                  // sạch hơn mốc vẫn là phép đo hợp lệ

  bui_min = bui * 1000.0f;                     // ug/m3
  return true;
}

void calibrateGP2Y1010()
{
  if (isnan(g_vo)) return;
  g_base = g_vo;
  g_prefs.putFloat("base", g_base);
  g_baseDaLuu = g_base;
}

float getGP2Y1010Vo()       { return g_vo; }
float getGP2Y1010Baseline() { return g_base; }