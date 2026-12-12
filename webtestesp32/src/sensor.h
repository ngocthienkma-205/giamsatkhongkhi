#pragma once
#include "SENSOR_DATA.h"

void sensor_init();
bool sensor_read(Sample &s);
void sensor_calibrate_dust();