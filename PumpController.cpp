#include "PumpController.h"

#include "Config.h"

void PumpController::begin() {
  pinMode(Config::RELAY_PIN, OUTPUT);
  writeRelay(false);

  running_ = false;
  reason_ = PumpReason::BOOT;
  stoppedAt_ = millis();
  stateChanged_ = true;

  Serial.println("[PUMP] Khoi dong an toan: OFF.");
}

void PumpController::tick() {
  if (!running_) {
    return;
  }

  if (millis() - startedAt_ >= currentRunLimitMs_) {
    turnOff(PumpReason::MAX_RUNTIME);
    maxRuntimeEvent_ = true;
  }
}

bool PumpController::turnOn(
    PumpReason reason,
    uint32_t requestedDurationSeconds) {
  uint32_t effectiveSeconds = maxRunSeconds_;

  if (requestedDurationSeconds > 0) {
    effectiveSeconds = min(effectiveSeconds, requestedDurationSeconds);
  }

  effectiveSeconds = constrain(
      effectiveSeconds,
      Config::MIN_MAX_RUN_SECONDS,
      Config::MAX_MAX_RUN_SECONDS);

  if (running_) {
    // Không reset bộ đếm khi cùng một lệnh ON được đọc lặp lại.
    return true;
  }

  running_ = true;
  reason_ = reason;
  startedAt_ = millis();
  currentRunLimitMs_ = effectiveSeconds * 1000UL;
  stateChanged_ = true;

  writeRelay(true);

  Serial.printf(
      "[PUMP] ON, reason=%s, limit=%lus\n",
      pumpReasonToString(reason_),
      static_cast<unsigned long>(effectiveSeconds));

  return true;
}

void PumpController::turnOff(PumpReason reason) {
  if (!running_) {
    reason_ = reason;
    return;
  }

  writeRelay(false);

  running_ = false;
  reason_ = reason;
  stoppedAt_ = millis();
  stateChanged_ = true;

  Serial.printf(
      "[PUMP] OFF, reason=%s\n",
      pumpReasonToString(reason_));
}

bool PumpController::isRunning() const {
  return running_;
}

PumpReason PumpController::reason() const {
  return reason_;
}

uint32_t PumpController::runSeconds() const {
  if (!running_) {
    return 0;
  }

  return (millis() - startedAt_) / 1000UL;
}

uint32_t PumpController::remainingSeconds() const {
  if (!running_) {
    return 0;
  }

  const uint32_t elapsed = millis() - startedAt_;
  if (elapsed >= currentRunLimitMs_) {
    return 0;
  }

  return (currentRunLimitMs_ - elapsed + 999UL) / 1000UL;
}

void PumpController::setMaxRunSeconds(uint32_t seconds) {
  maxRunSeconds_ = constrain(
      seconds,
      Config::MIN_MAX_RUN_SECONDS,
      Config::MAX_MAX_RUN_SECONDS);
}

uint32_t PumpController::maxRunSeconds() const {
  return maxRunSeconds_;
}

bool PumpController::canStartAutomatic() const {
  return !running_ &&
         millis() - stoppedAt_ >= Config::AUTO_COOLDOWN_MS;
}

bool PumpController::consumeStateChanged() {
  const bool value = stateChanged_;
  stateChanged_ = false;
  return value;
}

bool PumpController::consumeMaxRuntimeEvent() {
  const bool value = maxRuntimeEvent_;
  maxRuntimeEvent_ = false;
  return value;
}

void PumpController::writeRelay(bool on) {
  const uint8_t onLevel = Config::RELAY_ACTIVE_LOW ? LOW : HIGH;
  const uint8_t offLevel = Config::RELAY_ACTIVE_LOW ? HIGH : LOW;
  digitalWrite(Config::RELAY_PIN, on ? onLevel : offLevel);
}
