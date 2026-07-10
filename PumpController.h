#pragma once

#include <Arduino.h>

#include "Models.h"

class PumpController {
 public:
  void begin();
  void tick();

  bool turnOn(PumpReason reason, uint32_t requestedDurationSeconds = 0);
  void turnOff(PumpReason reason);

  bool isRunning() const;
  PumpReason reason() const;
  uint32_t runSeconds() const;
  uint32_t remainingSeconds() const;

  void setMaxRunSeconds(uint32_t seconds);
  uint32_t maxRunSeconds() const;

  bool canStartAutomatic() const;

  bool consumeStateChanged();
  bool consumeMaxRuntimeEvent();

 private:
  bool running_ = false;
  PumpReason reason_ = PumpReason::BOOT;
  uint32_t startedAt_ = 0;
  uint32_t stoppedAt_ = 0;
  uint32_t currentRunLimitMs_ = 0;
  uint32_t maxRunSeconds_ = 30;

  bool stateChanged_ = false;
  bool maxRuntimeEvent_ = false;

  void writeRelay(bool on);
};
