#include "sensor.h"
#include "config.h"

#define CCS_WARMUP_MS     (5UL * 60UL * 1000UL) // làm nóng
#define CCS_ENV_PERIOD_MS  30000UL
#define CO2_HOLD_MS        10000UL

static bool     g_ccsOk      = false;
static bool     g_envSent    = false;
static uint32_t g_lastEnvMs  = 0;
static float    g_lastCo2    = NAN;
static uint32_t g_lastCo2Ms  = 0;

void sensor_init() {
  setupDHT22(DHT_PIN);

  g_ccsOk = setupCCS811();
  if (!g_ccsOk) Serial.println(" ccs811 khong khoi tao duoc");

  setupGP2Y1010(GP2Y1010_LED_PIN, GP2Y1010_VO_PIN);
}

bool sensor_read(Sample &s) {
  float t, h;
  bool okDht = readDHT22(t, h);
  if (!okDht) { delay(50); okDht = readDHT22(t, h); }   // loi thi thu lai 1 lan
  if (okDht) { s.nhiet_do = t; s.do_am = h; }

  uint32_t now = millis();

  if (g_ccsOk) {
    if (okDht && (!g_envSent || now - g_lastEnvMs >= CCS_ENV_PERIOD_MS)) {
      updateCCS811Environment(t, h);
      g_envSent = true;
      g_lastEnvMs = now;
    }
    float co2;
    if (readCCS811(co2)) { g_lastCo2 = co2; g_lastCo2Ms = now; }

    bool fresh = !isnan(g_lastCo2) && (now - g_lastCo2Ms <= CO2_HOLD_MS);
    if (fresh && now >= CCS_WARMUP_MS) s.co2 = g_lastCo2;   // dang lam nong thi giu NAN
  }

  float bui;
  if (readGP2Y1010(bui)) s.bui_min = bui;
  Serial.printf("[GP2Y] Vo=%.3f V | moc nen=%.3f V\n", getGP2Y1010Vo(), getGP2Y1010Baseline());

  return !(isnan(s.nhiet_do) && isnan(s.do_am) && isnan(s.co2) && isnan(s.bui_min));
}

void sensor_calibrate_dust() {
  calibrateGP2Y1010();
}