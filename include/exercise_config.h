#ifndef __EXERCISE_CONFIG_H__
#define __EXERCISE_CONFIG_H__

// ============================================================================
// CONG TAC CHON EXERCISE DE BUILD & DEMO (doi so 0..5 roi bam Upload)
//   0 = Exercise 0: Base Web Server (D1-D6, LED1/LED2, DHT20 raw + LCD 16x2)
//   1 = Exercise 1: + Moving average 10 mau (circular buffer + mutex)
//   2 = Exercise 2: + Nguong canh bao Nhiet do (mau + icon) trong trinh duyet
//   3 = Exercise 3: + Muc Do am tinh tren ESP32 (hysteresis 1%) + JSON/UI
//   4 = Exercise 4: + Giu AP song (WIFI_AP_STA) khi ket noi & bao IP/loi tren /settings
//   5 = Exercise 5: + Gui du lieu trung binh & canh bao Danger len CoreIOT (MQTT)
// ============================================================================
#define ACTIVE_EXERCISE 5

// ============================================================================
// CHE DO CAM BIEN:
//   0 = Doc DHT20 that qua I2C (mac dinh)
//   1 = Dung cam bien gia lap (dummy) de test du 4 muc canh bao Ex2, Ex3, Ex5
// ============================================================================
#define USE_DUMMY_SENSOR 0

// Khi USE_DUMMY_SENSOR = 1, doi moc ben duoi de test tung muc:
//   Nhiet do: <30 Normal | 30..<35 Caution | 35..<40 Warning | >=40 Danger
//   Do am:    <30 dry    | 30..<60 ok      | 60..<70 humid   | >=70 danger
#define DUMMY_TEMP_BASE  28.0f
#define DUMMY_HUM_BASE   58.0f

// ============================================================================
// EXERCISE 4: Thoi gian giu AP song sau khi STA da co IP de dien thoai doc /status
// ============================================================================
#define EX4_AP_GRACE_MS  5000UL

// ============================================================================
// EXERCISE 5: Cau hinh CoreIOT MQTT (ThingsBoard API)
// Luu y: Thay YOUR_COREIOT_ACCESS_TOKEN bang Access Token thiet bi tren CoreIOT
//        (KHONG dan token that vao prompt AI hay bao cao cong khai!)
// ============================================================================
#define COREIOT_HOST       "app.coreiot.io"
#define COREIOT_PORT       1883
#define COREIOT_TOKEN      "YOUR_COREIOT_ACCESS_TOKEN"
#define COREIOT_PUBLISH_MS 10000UL

#endif
