#ifndef __EX5_COREIOT_MQTT_H__
#define __EX5_COREIOT_MQTT_H__

#include <Arduino.h>

// Temperature thresholds matching Exercise 2 table
#define T_CAUTION 30.0f
#define T_WARNING 35.0f
#define T_DANGER  40.0f

const char *tempLevel(float t);
void ex5_internet_task(void *pvParameters);

#endif
