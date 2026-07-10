#include "ScheduleManager.h"

#include <ArduinoJson.h>

ScheduleManager::ScheduleManager(TimeService& timeService)
    : timeService_(timeService) {}

bool ScheduleManager::loadFromJson(const String& json) {
  count_ = 0;

  if (json.length() == 0 || json == "null") {
    return true;
  }

  DynamicJsonDocument document(12288);
  const DeserializationError error = deserializeJson(document, json);

  if (error) {
    Serial.printf(
        "[SCHEDULE] Loi JSON: %s\n",
        error.c_str());
    return false;
  }

  JsonObjectConst root = document.as<JsonObjectConst>();

  for (JsonPairConst pair : root) {
    if (count_ >= Config::MAX_SCHEDULES) {
      break;
    }

    JsonObjectConst object = pair.value().as<JsonObjectConst>();
    ScheduleItem item;

    item.id = pair.key().c_str();
    item.name = object["name"] | "Lich tuoi";
    item.enabled = object["enabled"] | false;
    if (!object["duration"].isNull()) {
      item.durationSeconds = object["duration"].as<uint32_t>();
    } else if (!object["durationSeconds"].isNull()) {
      item.durationSeconds = object["durationSeconds"].as<uint32_t>();
    } else {
      item.durationSeconds = 10UL;
    }
    item.lastRunDateKey = object["lastRunDateKey"] | 0UL;

    String timeValue = object["time"] | "00:00";
    if (!parseTime(timeValue, item.hour, item.minute)) {
      continue;
    }

    if (!object["days"].isNull()) {
      item.daysMask = parseDaysMask(object["days"]);
    } else if (!object["weekDays"].isNull()) {
      item.daysMask = parseDaysMask(object["weekDays"]);
    } else {
      item.daysMask = 0b01111111;
    }

    schedules_[count_++] = item;
  }

  Serial.printf(
      "[SCHEDULE] Da nap %u lich.\n",
      static_cast<unsigned>(count_));

  return true;
}

const ScheduleItem* ScheduleManager::findDueSchedule() const {
  tm timeInfo{};
  if (!timeService_.getLocalTimeInfo(timeInfo)) {
    return nullptr;
  }

  const uint32_t dateKey = timeService_.currentDateKey();
  const uint8_t isoWeekday = timeService_.currentIsoWeekday();

  if (dateKey == 0 || isoWeekday < 1 || isoWeekday > 7) {
    return nullptr;
  }

  const uint8_t dayBit = 1U << (isoWeekday - 1);

  for (size_t i = 0; i < count_; ++i) {
    const ScheduleItem& item = schedules_[i];

    if (!item.enabled ||
        (item.daysMask & dayBit) == 0 ||
        item.lastRunDateKey == dateKey) {
      continue;
    }

    if (item.hour == timeInfo.tm_hour &&
        item.minute == timeInfo.tm_min) {
      return &item;
    }
  }

  return nullptr;
}

void ScheduleManager::markExecuted(
    const String& scheduleId,
    uint32_t dateKey) {
  for (size_t i = 0; i < count_; ++i) {
    if (schedules_[i].id == scheduleId) {
      schedules_[i].lastRunDateKey = dateKey;
      return;
    }
  }
}

size_t ScheduleManager::count() const {
  return count_;
}

uint8_t ScheduleManager::parseDaysMask(JsonVariantConst value) {
  uint8_t mask = 0;

  if (value.is<JsonArrayConst>()) {
    for (JsonVariantConst dayValue : value.as<JsonArrayConst>()) {
      int day = 0;

      if (dayValue.is<int>()) {
        day = dayValue.as<int>();
      } else {
        String dayText = dayValue.as<String>();
        dayText.toUpperCase();

        if (dayText == "MON" || dayText == "T2") day = 1;
        if (dayText == "TUE" || dayText == "T3") day = 2;
        if (dayText == "WED" || dayText == "T4") day = 3;
        if (dayText == "THU" || dayText == "T5") day = 4;
        if (dayText == "FRI" || dayText == "T6") day = 5;
        if (dayText == "SAT" || dayText == "T7") day = 6;
        if (dayText == "SUN" || dayText == "CN") day = 7;
      }

      if (day >= 1 && day <= 7) {
        mask |= 1U << (day - 1);
      }
    }
  }

  return mask == 0 ? 0b01111111 : mask;
}

bool ScheduleManager::parseTime(
    const String& timeValue,
    uint8_t& hour,
    uint8_t& minute) {
  const int separator = timeValue.indexOf(':');
  if (separator <= 0) {
    return false;
  }

  const int parsedHour = timeValue.substring(0, separator).toInt();
  const int parsedMinute = timeValue.substring(separator + 1).toInt();

  if (parsedHour < 0 || parsedHour > 23 ||
      parsedMinute < 0 || parsedMinute > 59) {
    return false;
  }

  hour = static_cast<uint8_t>(parsedHour);
  minute = static_cast<uint8_t>(parsedMinute);
  return true;
}
