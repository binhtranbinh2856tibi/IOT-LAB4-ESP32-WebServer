#ifndef __EX1_SENSOR_AVG_H__
#define __EX1_SENSOR_AVG_H__

#include <Arduino.h>

// Exercise 1: Moving average of the last AVG_N = 10 samples (20 s window)
#define AVG_N 10

extern SemaphoreHandle_t xSensorMutex;

void addSample(float t, float h);
bool getAverage(float *t_avg, float *h_avg);

#endif
