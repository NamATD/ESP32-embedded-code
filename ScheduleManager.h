#pragma once

#include <Arduino.h>
#include <ArduinoJson.h>

#include "Config.h"
#include "Models.h"
#include "TimeService.h"

class ScheduleManager {
 public:
  explicit ScheduleManager(TimeService& timeService);

  bool loadFromJson(const String& json);
  const ScheduleItem* findDueSchedule() const;
  void markExecuted(const String& scheduleId, uint32_t dateKey);

  size_t count() const;

 private:
  TimeService& timeService_;
  ScheduleItem schedules_[Config::MAX_SCHEDULES];
  size_t count_ = 0;

  static uint8_t parseDaysMask(JsonVariantConst value);
  static bool parseTime(
      const String& timeValue,
      uint8_t& hour,
      uint8_t& minute);
};
