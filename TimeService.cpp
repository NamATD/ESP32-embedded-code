#include "TimeService.h"

#include "Config.h"

void TimeService::begin() {
  synchronized_ = false;
  lastSyncAttemptAt_ = 0;
}

void TimeService::tick(bool wifiConnected) {
  if (!wifiConnected) {
    return;
  }

  if (synchronized_) {
    return;
  }

  const uint32_t now = millis();
  if (lastSyncAttemptAt_ != 0 && now - lastSyncAttemptAt_ < 10000) {
    return;
  }

  lastSyncAttemptAt_ = now;
  synchronize();
}

void TimeService::synchronize() {
  configTime(
      Config::GMT_OFFSET_SECONDS,
      Config::DAYLIGHT_OFFSET_SECONDS,
      "pool.ntp.org",
      "time.google.com",
      "time.cloudflare.com");

  tm timeInfo{};
  if (getLocalTime(&timeInfo, 200)) {
    synchronized_ = true;
    Serial.println("[TIME] Dong bo NTP thanh cong.");
  } else {
    Serial.println("[TIME] Chua dong bo duoc NTP, se thu lai.");
  }
}

bool TimeService::isSynchronized() const {
  return synchronized_;
}

uint64_t TimeService::epochMilliseconds() const {
  const time_t now = time(nullptr);
  if (now < 1700000000) {
    return 0;
  }

  return static_cast<uint64_t>(now) * 1000ULL;
}

bool TimeService::getLocalTimeInfo(tm& timeInfo) const {
  if (!synchronized_) {
    return false;
  }

  return getLocalTime(&timeInfo, 50);
}

uint32_t TimeService::currentDateKey() const {
  tm timeInfo{};
  if (!getLocalTimeInfo(timeInfo)) {
    return 0;
  }

  return static_cast<uint32_t>(
      (timeInfo.tm_year + 1900) * 10000 +
      (timeInfo.tm_mon + 1) * 100 +
      timeInfo.tm_mday);
}

uint8_t TimeService::currentIsoWeekday() const {
  tm timeInfo{};
  if (!getLocalTimeInfo(timeInfo)) {
    return 0;
  }

  // tm_wday: 0 = Chủ nhật, 1 = thứ Hai, ... 6 = thứ Bảy.
  return timeInfo.tm_wday == 0 ? 7 : static_cast<uint8_t>(timeInfo.tm_wday);
}

String TimeService::formattedDateTime() const {
  tm timeInfo{};
  if (!getLocalTimeInfo(timeInfo)) {
    return "--/--/---- --:--:--";
  }

  char buffer[24];
  strftime(buffer, sizeof(buffer), "%d/%m/%Y %H:%M:%S", &timeInfo);
  return String(buffer);
}
