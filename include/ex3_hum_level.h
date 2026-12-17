#ifndef __EX3_HUM_LEVEL_H__
#define __EX3_HUM_LEVEL_H__

#include <Arduino.h>

// Exercise 3: Humidity thresholds (%) and hysteresis (%)
#define H_DRY    30.0f
#define H_HUMID  60.0f
#define H_DANGER 70.0f
#define H_HYST    1.0f

// Tra ve "ok", "dry", "humid", hoac "danger" (co hysteresis 1% va log Serial khi doi muc)
const char *humLevel(float h);

#endif
