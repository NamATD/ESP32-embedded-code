#pragma once

#include <Arduino.h>

namespace Config {

// ========================
// Thông tin thiết bị
// ========================
inline constexpr char DEVICE_ID[] = "esp32_01";
inline constexpr char FIRMWARE_VERSION[] = "1.0.0-oop";

// ========================
// Chân phần cứng
// ========================
inline constexpr uint8_t DHT_PIN = 4;
inline constexpr uint8_t SOIL_PIN = 34;
inline constexpr uint8_t RELAY_PIN = 32;

inline constexpr uint8_t OLED_SCK_PIN = 18;   // OLED D0
inline constexpr uint8_t OLED_MOSI_PIN = 23;  // OLED D1
inline constexpr uint8_t OLED_DC_PIN = 25;
inline constexpr uint8_t OLED_CS_PIN = 26;
inline constexpr uint8_t OLED_RESET_PIN = 27;

inline constexpr uint8_t OLED_WIDTH = 128;
inline constexpr uint8_t OLED_HEIGHT = 64;

// Đa số relay 1 kênh là active LOW.
// Nếu relay của bạn bật khi GPIO32 = HIGH, đổi thành false.
inline constexpr bool RELAY_ACTIVE_LOW = true;

// ========================
// Hiệu chuẩn cảm biến đất
// Đo lại thực tế rồi thay hai số này.
// ========================
inline constexpr int SOIL_DRY_RAW = 4095;
inline constexpr int SOIL_WET_RAW = 2054;
inline constexpr int SOIL_VALID_MIN_RAW = 50;
inline constexpr int SOIL_VALID_MAX_RAW = 4095;

// ========================
// Ngưỡng tự động
// ========================
inline constexpr float AUTO_START_SOIL_PERCENT = 20.0F;
inline constexpr float AUTO_STOP_SOIL_PERCENT = 70.0F;
inline constexpr float SOIL_DRY_ALERT_PERCENT = 25.0F;
inline constexpr float SOIL_ALERT_RESET_PERCENT = 35.0F;
inline constexpr float HIGH_TEMPERATURE_C = 35.0F;
inline constexpr float HIGH_TEMPERATURE_RESET_C = 33.0F;

inline constexpr uint32_t DEFAULT_MAX_RUN_SECONDS = 120;
inline constexpr uint32_t MIN_MAX_RUN_SECONDS = 5;
inline constexpr uint32_t MAX_MAX_RUN_SECONDS = 300;
inline constexpr uint32_t AUTO_COOLDOWN_MS = 0;

// ========================
// Chu kỳ tác vụ
// ========================
inline constexpr uint32_t SENSOR_READ_INTERVAL_MS = 2000;
inline constexpr uint32_t DISPLAY_INTERVAL_MS = 1000;
inline constexpr uint32_t DISPLAY_PAGE_INTERVAL_MS = 5000;
inline constexpr uint32_t FIREBASE_CONTROL_INTERVAL_MS = 1000;
inline constexpr uint32_t FIREBASE_SENSOR_UPLOAD_INTERVAL_MS = 5000;
inline constexpr uint32_t FIREBASE_STATUS_INTERVAL_MS = 10000;
inline constexpr uint32_t FIREBASE_HISTORY_INTERVAL_MS = 60000;
inline constexpr uint32_t FIREBASE_SCHEDULE_INTERVAL_MS = 30000;
inline constexpr uint32_t TELEGRAM_POLL_INTERVAL_MS = 1000;
inline constexpr uint32_t WIFI_RECONNECT_INTERVAL_MS = 10000;

// Dashboard nên xem thiết bị Offline nếu lastSeen cũ hơn khoảng này.
inline constexpr uint32_t DEVICE_STALE_AFTER_SECONDS = 30;

// ========================
// Thời gian Việt Nam UTC+7
// ========================
inline constexpr long GMT_OFFSET_SECONDS = 7L * 3600L;
inline constexpr int DAYLIGHT_OFFSET_SECONDS = 0;

// ========================
// Giới hạn
// ========================
inline constexpr size_t MAX_SCHEDULES = 12;

}  // namespace Config
