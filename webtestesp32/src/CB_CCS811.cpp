
#include <Wire.h>
#include "Adafruit_CCS811.h"
#include "config.h"

static Adafruit_CCS811 ccs;
static uint8_t g_errCount = 0;

bool setupCCS811()
{
    if (!ccs.begin())
    {
        return false;
    }
    ccs.setDriveMode(CCS811_DRIVE_MODE_1SEC); // đo 1 giây/lần
    return true;
}

// lấy nhiệt độ, độ ẩm từ dht sang
void updateCCS811Environment(float nhiet_do, float do_am)
{
    if (!isnan(nhiet_do) && !isnan(do_am))
    {
        ccs.setEnvironmentalData(do_am, nhiet_do);
    }
}

// trả về true và co2 = giá trị thật nếu đọc thành công.
bool readCCS811(float &co2)
{
    co2 = NAN;

    if (!ccs.available())
        return false; // chưa có dữ liệu mới

    uint8_t err = ccs.readData(); // 0 =ok khác 0 = ERROR_ID của chip
    if (err)
    {
        Serial.printf("[CCS811] ERROR_ID = 0x%02X\n", err);
        return false;
    }
    g_errCount = 0;

    uint16_t value = ccs.geteCO2();

    if (value < 400)
    {
        Serial.println("[CCS811] Gia tri eCO2 nho hon 400");
        return false;
    }

    co2 = (float)value;
    return true;
}