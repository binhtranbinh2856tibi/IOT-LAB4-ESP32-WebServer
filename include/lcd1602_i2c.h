#ifndef LCD1602_I2C_H
#define LCD1602_I2C_H

/**
 * Lightweight, zero-dependency I2C LCD 1602 driver for YoloUNO (ESP32-S3).
 * Auto-detects both common Grove / Arduino LCD 1602 I2C controllers:
 *   1. PCF8574 backpack (OhStem LCD 1602 Grove default 0x21, plus 0x27, 0x3F, 0x20)
 *   2. AiP31068 / JHD1802 native I2C Grove LCD 1602 (0x3E, optional RGB backlight 0x62)
 */

#include <Arduino.h>
#include <Wire.h>
#include <stdint.h>
#include <string.h>

class Lcd1602I2C {
public:
  enum DriverMode : uint8_t {
    MODE_NONE = 0,
    MODE_PCF8574 = 1,
    MODE_AIP31068 = 2,
  };

  bool begin(int sdaPin, int sclPin, uint8_t preferredAddr = 0x21) {
    Wire.begin(sdaPin, sclPin, 100000u);
    delay(50);

    detected_ = false;
    mode_ = MODE_NONE;
    addr_ = 0;
    rgbAddr_ = 0;
    backlight_ = true;
    memset(cached_[0], 0, sizeof(cached_[0]));
    memset(cached_[1], 0, sizeof(cached_[1]));

    const uint8_t candidates[] = {preferredAddr, 0x21u, 0x27u, 0x3Fu, 0x20u, 0x3Eu};
    for (uint8_t cand : candidates) {
      if (cand == 0 || !probeAddress(cand)) {
        continue;
      }
      addr_ = cand;
      mode_ = (cand == 0x3Eu) ? MODE_AIP31068 : MODE_PCF8574;
      detected_ = true;
      break;
    }

    if (!detected_) {
      return false;
    }

    if (mode_ == MODE_PCF8574) {
      initPcf8574();
    } else {
      initAip31068();
      if (probeAddress(0x62u)) {
        rgbAddr_ = 0x62u;
        initGroveRgbBacklight();
      }
    }
    return true;
  }

  bool isDetected() const { return detected_; }
  uint8_t address() const { return addr_; }

  const char *modeName() const {
    if (mode_ == MODE_PCF8574)
      return "PCF8574";
    if (mode_ == MODE_AIP31068)
      return "AiP31068";
    return "NONE";
  }

  void printLine(uint8_t row, const char *text) {
    if (!detected_ || row > 1 || !text)
      return;

    char padded[17];
    size_t len = strlen(text);
    if (len > 16u)
      len = 16u;
    memcpy(padded, text, len);
    for (size_t i = len; i < 16u; ++i) {
      padded[i] = ' ';
    }
    padded[16] = '\0';

    if (memcmp(cached_[row], padded, 16u) == 0) {
      return; // No change -> skip I2C write
    }
    memcpy(cached_[row], padded, 17u);

    sendCommand(row == 0 ? 0x80u : 0xC0u);
    if (mode_ == MODE_AIP31068) {
      Wire.beginTransmission(addr_);
      Wire.write(0x40u); // Co=0, RS=1 (data stream)
      for (size_t i = 0; i < 16u; ++i) {
        Wire.write((uint8_t)padded[i]);
      }
      Wire.endTransmission();
    } else {
      for (size_t i = 0; i < 16u; ++i) {
        pcfSendByte((uint8_t)padded[i], 0x01u); // RS=1 (data)
      }
    }
  }

private:
  bool detected_ = false;
  DriverMode mode_ = MODE_NONE;
  uint8_t addr_ = 0;
  uint8_t rgbAddr_ = 0;
  bool backlight_ = true;
  char cached_[2][17] = {{0}, {0}};

  static bool probeAddress(uint8_t addr) {
    Wire.beginTransmission(addr);
    return (Wire.endTransmission() == 0);
  }

  void pcfExpanderWrite(uint8_t data) {
    Wire.beginTransmission(addr_);
    Wire.write((uint8_t)(data | (backlight_ ? 0x08u : 0x00u)));
    Wire.endTransmission();
  }

  void pcfWrite4Bits(uint8_t value) {
    pcfExpanderWrite(value);
    pcfExpanderWrite((uint8_t)(value | 0x04u)); // EN high
    delayMicroseconds(2);
    pcfExpanderWrite((uint8_t)(value & (uint8_t)(~0x04u))); // EN low
    delayMicroseconds(50);
  }

  void pcfSendByte(uint8_t value, uint8_t modeBits) {
    uint8_t highNib = (uint8_t)((value & 0xF0u) | modeBits);
    uint8_t lowNib = (uint8_t)(((value << 4) & 0xF0u) | modeBits);
    pcfWrite4Bits(highNib);
    pcfWrite4Bits(lowNib);
  }

  void sendCommand(uint8_t cmd) {
    if (mode_ == MODE_PCF8574) {
      pcfSendByte(cmd, 0x00u);
    } else if (mode_ == MODE_AIP31068) {
      Wire.beginTransmission(addr_);
      Wire.write(0x80u); // Co=1, RS=0 (command)
      Wire.write(cmd);
      Wire.endTransmission();
      delayMicroseconds(50);
    }
  }

  void initPcf8574() {
    pcfExpanderWrite(0x00u);
    delay(20);
    pcfWrite4Bits(0x30u);
    delay(5);
    pcfWrite4Bits(0x30u);
    delay(5);
    pcfWrite4Bits(0x30u);
    delayMicroseconds(150);
    pcfWrite4Bits(0x20u); // 4-bit mode

    sendCommand(0x28u); // 4-bit, 2-line, 5x8 font
    sendCommand(0x0Cu); // Display ON, cursor OFF
    sendCommand(0x01u); // Clear display
    delay(2);
    sendCommand(0x06u); // Left-to-right
    sendCommand(0x02u); // Return home
    delay(2);
  }

  void initAip31068() {
    sendCommand(0x38u);
    delay(5);
    sendCommand(0x38u);
    delayMicroseconds(150);
    sendCommand(0x38u);

    sendCommand(0x0Cu);
    sendCommand(0x01u);
    delay(2);
    sendCommand(0x06u);
  }

  void writeRgbReg(uint8_t reg, uint8_t val) {
    Wire.beginTransmission(rgbAddr_);
    Wire.write(reg);
    Wire.write(val);
    Wire.endTransmission();
  }

  void initGroveRgbBacklight() {
    writeRgbReg(0x00u, 0x00u);
    writeRgbReg(0x08u, 0xFFu);
    writeRgbReg(0x01u, 0x00u);
    writeRgbReg(0x04u, 0);
    writeRgbReg(0x03u, 180);
    writeRgbReg(0x02u, 60);
  }
};

#endif // LCD1602_I2C_H
