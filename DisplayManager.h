#pragma once

#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Arduino.h>
#include <SPI.h>

#include "Models.h"

class DisplayManager {
 public:
  DisplayManager();

  void begin();
  void tick(
      const SensorData& data,
      const ControlState& control,
      bool pumpRunning,
      PumpReason pumpReason,
      uint32_t remainingSeconds,
      bool wifiConnected,
      bool firebaseReady,
      const String& ipAddress);

 private:
  Adafruit_SSD1306 display_;
  bool ready_ = false;
  uint32_t lastDrawAt_ = 0;
  uint32_t lastPageChangedAt_ = 0;
  uint8_t page_ = 0;

  void drawSensorPage(const SensorData& data);
  void drawSystemPage(
      const ControlState& control,
      bool pumpRunning,
      PumpReason pumpReason,
      bool wifiConnected,
      bool firebaseReady);
  void drawPumpPage(
      bool pumpRunning,
      PumpReason pumpReason,
      uint32_t remainingSeconds,
      const String& ipAddress);
};
