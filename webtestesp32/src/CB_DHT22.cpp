#include "config.h"
#include <DHT.h>

#define DHTTYPE DHT22

static DHT* dht = nullptr;

void setupDHT22(uint8_t pin)
{
    // Tránh rò bộ nhớ nếu setup được gọi nhiều lần
    if (dht != nullptr) {
        delete dht;
        dht = nullptr;
    }

    dht = new DHT(pin, DHTTYPE);
    dht->begin();
}

// Trả về true và gán giá trị thật nếu đọc thành công.
// Lỗi hoặc giá trị ngoài phạm vi thì gán NAN và trả về false.
bool readDHT22(float &nhiet_do, float &do_am)
{
    nhiet_do = NAN;
    do_am = NAN;

    if (dht == nullptr) {
        return false;
    }

    float h = dht->readHumidity();
    float t = dht->readTemperature();

    if (isnan(h) || isnan(t)) {
        return false;
    }

    // Lọc dữ liệu ngoài phạm vi của DHT22
    if (h < 0 || h > 100 || t < -40 || t > 80) {
        return false;
    }

    nhiet_do = t;
    do_am = h;
    return true;
}