#include "ex5_coreiot_mqtt.h"
#include "exercise_config.h"
#include "global.h"
#include "ex1_sensor_avg.h"
#include "ex3_hum_level.h"
#include <WiFi.h>
#include <PubSubClient.h>
#include <string.h>

const char *tempLevel(float t)
{
  if (t >= T_DANGER)
    return "danger";
  if (t >= T_WARNING)
    return "warning";
  if (t >= T_CAUTION)
    return "caution";
  return "normal";
}

// Exercise 5: MQTT client lives ONLY in this task.
// - Waits on xBinarySemaphoreInternet (0% CPU while in AP mode)
// - Publishes averaged telemetry every 10 s to v1/devices/me/telemetry
// - Publishes Danger alarm ONCE per Danger event (edge-triggered)
// - Reconnects with exponential back-off (2 s -> 30 s) if broker drops
// - Stops cleanly and returns to semaphore wait when BOOT sets isWifiConnected = false
void ex5_internet_task(void *pvParameters)
{
  WiFiClient wifiClient;
  wifiClient.setTimeout(3); // 3 s TCP timeout so BOOT exits quickly if broker is down
  PubSubClient mqtt(wifiClient);
  mqtt.setServer(COREIOT_HOST, COREIOT_PORT);
  mqtt.setBufferSize(512);

  while (1)
  {
    // 1) Block cho den khi main_server_task cap semaphore (Internet ready)
    if (xSemaphoreTake(xBinarySemaphoreInternet, portMAX_DELAY) != pdTRUE)
    {
      continue;
    }

    Serial.println("[NET] Internet ready");
    if (strcmp(COREIOT_TOKEN, "YOUR_COREIOT_ACCESS_TOKEN") == 0)
    {
      Serial.println("[MQTT] Note: Hay dien COREIOT_TOKEN that trong include/exercise_config.h!");
    }

    unsigned long backoffMs = 2000UL;
    const unsigned long MAX_BACKOFF_MS = 30000UL;
    unsigned long lastTelemetryMs = 0;
    bool prevTempDanger = false;
    bool prevHumDanger  = false;

    // 2) Chay trong khi Wi-Fi STA van ket noi
    while (isWifiConnected && WiFi.status() == WL_CONNECTED)
    {
      // 2a) Ket noi lai broker voi exponential back-off neu bi dut
      if (!mqtt.connected())
      {
        String clientId = "YoloUNO-" + String((uint32_t)(ESP.getEfuseMac() & 0xFFFFFF), HEX);
        Serial.printf("[MQTT] Connecting to %s:%d as %s...\n",
                      COREIOT_HOST, COREIOT_PORT, clientId.c_str());

        if (mqtt.connect(clientId.c_str(), COREIOT_TOKEN, NULL))
        {
          Serial.println("[MQTT] Connected to CoreIOT!");
          backoffMs = 2000UL; // reset back-off khi ket noi thanh cong
        }
        else
        {
          Serial.printf("[MQTT] Connect failed (rc=%d). Retry in %lu ms\n",
                        mqtt.state(), backoffMs);
          // Chia nho thoi gian cho (200 ms) de khi bam BOOT thoat ngay lap tuc
          unsigned long waitStart = millis();
          while (isWifiConnected && WiFi.status() == WL_CONNECTED &&
                 (millis() - waitStart < backoffMs))
          {
            vTaskDelay(pdMS_TO_TICKS(200));
          }
          backoffMs = (backoffMs * 2UL > MAX_BACKOFF_MS) ? MAX_BACKOFF_MS : (backoffMs * 2UL);
          continue;
        }
      }

      mqtt.loop();

      float t = 0.0f, h = 0.0f;
      if (getAverage(&t, &h))
      {
        const char *tLvl = tempLevel(t);
        const char *hLvl = humLevel(h);

        // 2b) Gui alarm CHI 1 LAN moi khi buoc vao trang thai "danger" (edge-triggered)
        bool isTempDanger = (strcmp(tLvl, "danger") == 0);
        bool isHumDanger  = (strcmp(hLvl, "danger") == 0);

        if (isTempDanger && !prevTempDanger)
        {
          char alarmPayload[128];
          snprintf(alarmPayload, sizeof(alarmPayload),
                   "{\"alarm\":\"TEMP_DANGER\",\"alarm_active\":true,\"temperature\":%.2f}", t);
          mqtt.publish("v1/devices/me/telemetry", alarmPayload);
          Serial.printf("[MQTT][ALARM] %s\n", alarmPayload);
        }
        if (isHumDanger && !prevHumDanger)
        {
          char alarmPayload[128];
          snprintf(alarmPayload, sizeof(alarmPayload),
                   "{\"alarm\":\"HUM_DANGER\",\"alarm_active\":true,\"humidity\":%.2f}", h);
          mqtt.publish("v1/devices/me/telemetry", alarmPayload);
          Serial.printf("[MQTT][ALARM] %s\n", alarmPayload);
        }
        if ((!isTempDanger && prevTempDanger) || (!isHumDanger && prevHumDanger))
        {
          if (!isTempDanger && !isHumDanger)
          {
            mqtt.publish("v1/devices/me/telemetry",
                         "{\"alarm\":\"NONE\",\"alarm_active\":false}");
            Serial.println("[MQTT][ALARM] Cleared -> NONE");
          }
        }
        prevTempDanger = isTempDanger;
        prevHumDanger  = isHumDanger;

        // 2c) Gui du lieu trung binh + muc canh bao moi 10 s
        unsigned long now = millis();
        if (lastTelemetryMs == 0 || (now - lastTelemetryMs >= COREIOT_PUBLISH_MS))
        {
          lastTelemetryMs = now;
          char payload[160];
          snprintf(payload, sizeof(payload),
                   "{\"temperature\":%.2f,\"humidity\":%.2f,\"temp_level\":\"%s\",\"hum_level\":\"%s\"}",
                   t, h, tLvl, hLvl);
          bool ok = mqtt.publish("v1/devices/me/telemetry", payload);
          Serial.printf("[MQTT][TX %s] %s\n", ok ? "OK" : "FAIL", payload);
        }
      }

      vTaskDelay(pdMS_TO_TICKS(200));
    }

    // 3) BOOT quay ve AP hoac mat Wi-Fi -> dong sach MQTT, quay ve cho semaphore
    if (mqtt.connected())
    {
      mqtt.disconnect();
    }
    wifiClient.stop();
    Serial.println("[MQTT] Stopped cleanly (AP mode / Wi-Fi lost) -> waiting for semaphore.");
  }
}
