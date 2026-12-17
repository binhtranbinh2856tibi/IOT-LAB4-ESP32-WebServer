#include "ex1_sensor_avg.h"

static float temp_buf[AVG_N], hum_buf[AVG_N];
static int buf_idx = 0, buf_count = 0;
SemaphoreHandle_t xSensorMutex = NULL; // created in setup()

void addSample(float t, float h)
{
  if (xSensorMutex == NULL)
    return;

  if (xSemaphoreTake(xSensorMutex, portMAX_DELAY) == pdTRUE)
  {
    temp_buf[buf_idx] = t;
    hum_buf[buf_idx] = h;
    buf_idx = (buf_idx + 1) % AVG_N;
    if (buf_count < AVG_N)
    {
      buf_count++;
    }
    xSemaphoreGive(xSensorMutex);
  }
}

bool getAverage(float *t_avg, float *h_avg)
{
  if (xSensorMutex == NULL || t_avg == NULL || h_avg == NULL)
    return false;

  bool ok = false;
  if (xSemaphoreTake(xSensorMutex, portMAX_DELAY) == pdTRUE)
  {
    if (buf_count > 0)
    {
      float t_sum = 0.0f;
      float h_sum = 0.0f;
      for (int i = 0; i < buf_count; i++)
      {
        t_sum += temp_buf[i];
        h_sum += hum_buf[i];
      }
      *t_avg = t_sum / buf_count;
      *h_avg = h_sum / buf_count;
      ok = true;
    }
    xSemaphoreGive(xSensorMutex);
  }
  return ok;
}
