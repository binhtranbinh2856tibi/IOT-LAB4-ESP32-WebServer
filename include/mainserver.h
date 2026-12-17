#ifndef ___MAIN_SERVER__
#define ___MAIN_SERVER__

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include "global.h"

// Yolo:UNO pinout:
// - LED1 (tren board): LED don D13 (GPIO48) + LED RGB NeoPixel onboard (GPIO45)
// - LED2 (cam ngoai): Module 4 den LED RGB cam o cong trang D3-D4 -> D3 = GPIO6
#define LED1_PIN 48
#define ONBOARD_NEO_PIN 45
#define LED2_NEO_PIN 6
#define LED2_NEO_COUNT 4
#ifdef BOOT_PIN
#undef BOOT_PIN
#endif
#define BOOT_PIN 0

extern bool led1_state;
extern bool led2_state;

String mainPage();
String settingsPage();

void startAP();
void setupServer();
void connectToWiFi();

void main_server_task(void *pvParameters);

#endif
