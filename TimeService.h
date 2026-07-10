#pragma once

#include <Arduino.h>
#include <time.h>

class TimeService {
 public:
  void begin();
  void tick(bool wifiConnected);

  bool isSynchronized() const;
  uint64_t epochMilliseconds() const;
  bool getLocalTimeInfo(tm& timeInfo) const;
  uint32_t currentDateKey() const;
  uint8_t currentIsoWeekday() const;
  String formattedDateTime() const;

 private:
  bool synchronized_ = false;
  uint32_t lastSyncAttemptAt_ = 0;

  void synchronize();
};
