# IOT LAB4 — ESP32-S3 Configuration Web Server (YoloUNO)

Complete PlatformIO (Arduino / FreeRTOS) firmware for **IOT Lab 4** on **YoloUNO (ESP32-S3)** — Team 09.

## Implemented Exercises
- **Exercise 0:** Wi-Fi AP Web Server (`192.168.4.1`), LED1 (GPIO48 + onboard NeoPixel GPIO45) & LED2 (4-LED RGB module on GPIO6) control via `/toggle`, DHT20 I2C reading, I2C LCD 16x2 display, and `BOOT` button return to AP mode.
- **Exercise 1:** 10-sample moving average (`AVG_N = 10`, circular buffer protected by `xSensorMutex`) in `src/ex1_sensor_avg.cpp`.
- **Exercise 2:** Browser-side temperature threshold styling (`Normal`, `Caution`, `Warning`, `Danger`) in `mainPage()`.
- **Exercise 3:** ESP32-side humidity level classification (`ok`, `dry`, `humid`, `danger`) with 1% hysteresis (`H_HYST = 1.0f`) and change-only Serial logging in `src/ex3_hum_level.cpp`.
- **Exercise 4:** Non-blocking 5-state `WIFI_AP_STA` FSM (`WF_AP_IDLE -> WF_CONNECT_REQ -> WF_CONNECTING -> WF_AP_GRACE -> WF_STA_ONLY`) with `/status` polling and 5 s AP grace window in `src/mainserver.cpp`.
- **Exercise 5:** CoreIOT MQTT telemetry publisher (`v1/devices/me/telemetry` every 10 s), rising-edge one-shot Danger alarms (`TEMP_DANGER` / `HUM_DANGER`), exponential back-off reconnect, and clean `BOOT` teardown in `src/ex5_coreiot_mqtt.cpp`.

## Build & Configure
1. Open this folder in **VS Code + PlatformIO**.
2. Set `ACTIVE_EXERCISE` (`0..5`) and replace `YOUR_COREIOT_ACCESS_TOKEN` in `include/exercise_config.h` with your own CoreIOT device access token (do **not** commit real tokens).
3. Run **Upload and Monitor** (`115200` baud).
