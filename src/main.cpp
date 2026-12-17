#include "global.h"
#include "mainserver.h"
#include "exercise_config.h"
#include "lcd1602_i2c.h"
#include <Wire.h>

#if ACTIVE_EXERCISE >= 1
#include "ex1_sensor_avg.h"
#endif

#if ACTIVE_EXERCISE >= 3
#include "ex3_hum_level.h"
#endif

#if ACTIVE_EXERCISE >= 5
#include "ex5_coreiot_mqtt.h"
#endif

// Yolo:UNO Grove I2C (cac cong mau DO: I2C1..I2C4 dung chung SDA=11, SCL=12)
#define I2C_SDA_PIN 11
#define I2C_SCL_PIN 12
#define DHT20_I2C_ADDR 0x38
#define LCD_PREFERRED_ADDR 0x21

static Lcd1602I2C lcd;

// --- Driver DHT20 qua I2C (0x38) ---
static uint8_t dht20Crc8(const uint8_t *data, size_t len)
{
  uint8_t crc = 0xFF;
  for (size_t i = 0; i < len; ++i)
  {
    crc ^= data[i];
    for (int b = 0; b < 8; ++b)
    {
      crc = (crc & 0x80) ? (uint8_t)((crc << 1) ^ 0x31) : (uint8_t)(crc << 1);
    }
  }
  return crc;
}

static bool dht20Init()
{
  Wire.beginTransmission(DHT20_I2C_ADDR);
  Wire.write(0x71);
  if (Wire.endTransmission() != 0)
    return false;
  if (Wire.requestFrom((uint8_t)DHT20_I2C_ADDR, (uint8_t)1) != 1)
    return false;

  uint8_t status = Wire.read();
  if ((status & 0x18) != 0x18)
  {
    const uint8_t initRegs[3] = {0x1B, 0x1C, 0x1E};
    for (uint8_t reg : initRegs)
    {
      Wire.beginTransmission(DHT20_I2C_ADDR);
      Wire.write(reg);
      Wire.write(0x00);
      Wire.write(0x00);
      Wire.endTransmission();
      vTaskDelay(pdMS_TO_TICKS(5));
    }
  }
  return true;
}

static bool dht20Read(float &outTemp, float &outHum)
{
  Wire.beginTransmission(DHT20_I2C_ADDR);
  Wire.write(0xAC);
  Wire.write(0x33);
  Wire.write(0x00);
  if (Wire.endTransmission() != 0)
    return false;

  vTaskDelay(pdMS_TO_TICKS(85));

  if (Wire.requestFrom((uint8_t)DHT20_I2C_ADDR, (uint8_t)7) != 7)
    return false;

  uint8_t raw[7];
  for (int i = 0; i < 7; ++i)
    raw[i] = Wire.read();

  if ((raw[0] & 0x80u) != 0)
    return false;
  if (dht20Crc8(raw, 6) != raw[6])
    return false;

  uint32_t rawHum = ((uint32_t)raw[1] << 12) | ((uint32_t)raw[2] << 4) |
                    ((uint32_t)(raw[3] >> 4) & 0x0Fu);
  uint32_t rawTemp = (((uint32_t)raw[3] & 0x0Fu) << 16) |
                     ((uint32_t)raw[4] << 8) | (uint32_t)raw[5];

  outHum  = ((float)rawHum / 1048576.0f) * 100.0f;
  outTemp = ((float)rawTemp / 1048576.0f) * 200.0f - 50.0f;
  return true;
}

#if ACTIVE_EXERCISE < 5
// Waits for the "Internet ready" signal (Ex0-Ex4)
void internet_task(void *pvParameters)
{
  while (1)
  {
    // Blocked here until main_server_task calls xSemaphoreGive()
    if (xSemaphoreTake(xBinarySemaphoreInternet, portMAX_DELAY) == pdTRUE)
    {
      Serial.println("[NET] Internet ready");
    }
  }
}
#endif

// Doc DHT20 (hoac dummy) + tinh trung binh Ex1 + check muc do am Ex3 + cap nhat LCD 16x2
void sensor_lcd_task(void *pvParameters)
{
  bool lcdOk = lcd.begin(I2C_SDA_PIN, I2C_SCL_PIN, LCD_PREFERRED_ADDR);
  if (lcdOk)
  {
    Serial.printf("[LCD] Detected at 0x%02X (%s)\n", lcd.address(), lcd.modeName());
    lcd.printLine(0, "DHT20: Init...");
    lcd.printLine(1, "L1:OFF   L2:OFF");
  }
  else
  {
    Serial.println("[LCD] Not found on I2C (SDA=11, SCL=12)");
  }

#if USE_DUMMY_SENSOR
  bool dhtOk = true;
  Serial.printf("[SENSOR] DUMMY mode (T=%.1f..%.1f, H=%.1f..%.1f)\n",
                DUMMY_TEMP_BASE, DUMMY_TEMP_BASE + 3.0f,
                DUMMY_HUM_BASE, DUMMY_HUM_BASE + 5.0f);
#else
  bool dhtOk = dht20Init();
  Serial.printf("[DHT20] Init (0x38): %s\n", dhtOk ? "OK" : "NOT FOUND");
#endif

  bool hasValidReading = false;
  unsigned long lastSampleMs = 0;
  int sampleNum = 0;
  float dispTemp = 0.0f, dispHum = 0.0f;
  char line0[17];
  char line1[17];

  while (1)
  {
    unsigned long now = millis();
    if (lastSampleMs == 0 || (now - lastSampleMs >= 2000))
    {
      lastSampleMs = now;
      float t = 0.0f, h = 0.0f;
      bool readOk = false;

#if USE_DUMMY_SENSOR
      t = DUMMY_TEMP_BASE + random(0, 300) / 100.0f;
      h = DUMMY_HUM_BASE  + random(0, 500) / 100.0f;
      readOk = true;
#else
      if (!dhtOk)
      {
        dhtOk = dht20Init();
      }
      if (dhtOk)
      {
        readOk = dht20Read(t, h);
        if (!readOk)
        {
          Serial.println("[DHT20] Read failed");
        }
      }
#endif

      if (readOk)
      {
        glob_temperature = t;
        glob_humidity = h;
        hasValidReading = true;
        sampleNum++;

#if ACTIVE_EXERCISE >= 1
        addSample(t, h);
        float t_avg = t, h_avg = h;
        getAverage(&t_avg, &h_avg);
        dispTemp = t_avg;
        dispHum = h_avg;
        Serial.printf("[EX1][SAMPLE %02d] Raw: T=%.2f C, H=%.2f %% | Avg(10): T=%.2f C, H=%.2f %%\n",
                      sampleNum, t, h, t_avg, h_avg);
#else
        dispTemp = t;
        dispHum = h;
#endif

#if ACTIVE_EXERCISE >= 3
        // Kich hoat tinh muc do am & in [HUM] level ... -> ... chi khi doi muc
        humLevel(dispHum);
#endif
      }
    }

    // Cap nhat LCD 16x2 (cached -> khong nhap nhay, doi LED gan nhu tuc thi)
    if (lcdOk)
    {
      if (hasValidReading)
      {
        if (dispHum >= 99.95f)
          snprintf(line0, sizeof(line0), "T:%4.1fC H:%5.1f%%", dispTemp, dispHum);
        else
          snprintf(line0, sizeof(line0), "T:%4.1fC  H:%4.1f%%", dispTemp, dispHum);
      }
      else
      {
        snprintf(line0, sizeof(line0), "DHT20: Waiting..");
      }

      snprintf(line1, sizeof(line1), "L1:%-3s   L2:%-3s",
               led1_state ? "ON" : "OFF",
               led2_state ? "ON" : "OFF");

      lcd.printLine(0, line0);
      lcd.printLine(1, line1);
    }

    vTaskDelay(pdMS_TO_TICKS(200));
  }
}

void setup()
{
  Serial.begin(115200);
  delay(1500); // Cho USB CDC san sang de thay dong log dau tien

  Serial.printf("=== IOT LAB4 | ACTIVE_EXERCISE=%d | SENSOR=%s ===\n",
                ACTIVE_EXERCISE, USE_DUMMY_SENSOR ? "DUMMY" : "DHT20");

  // 1) Create semaphores/mutexes BEFORE any task uses them
  xBinarySemaphoreInternet = xSemaphoreCreateBinary();
#if ACTIVE_EXERCISE >= 1
  xSensorMutex = xSemaphoreCreateMutex();
#endif

  // 2) Start the tasks
  xTaskCreate(main_server_task, "server",     8192, NULL, 2, NULL);
#if ACTIVE_EXERCISE >= 5
  xTaskCreate(ex5_internet_task, "internet",  6144, NULL, 1, NULL);
#else
  xTaskCreate(internet_task,     "internet",  4096, NULL, 1, NULL);
#endif
  xTaskCreate(sensor_lcd_task,  "sensor_lcd", 4096, NULL, 1, NULL);
}

void loop()
{
  vTaskDelay(pdMS_TO_TICKS(1000)); // nothing to do
}
