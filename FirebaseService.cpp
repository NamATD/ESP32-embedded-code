#include "FirebaseService.h"

#include <ArduinoJson.h>

#include "Config.h"
#include "Secrets.h"

FirebaseService::FirebaseService()
    : asyncClient_(sslClient_),
      userAuth_(
          Secrets::FIREBASE_API_KEY,
          Secrets::FIREBASE_USER_EMAIL,
          Secrets::FIREBASE_USER_PASSWORD) {}

void FirebaseService::begin() {
  if (initialized_) {
    return;
  }

  sslClient_.setInsecure();
  sslClient_.setConnectionTimeout(1500);
  sslClient_.setHandshakeTimeout(5);

  initializeApp(
      asyncClient_,
      app_,
      getAuth(userAuth_),
      processResult,
      "firebaseAuth");

  app_.getApp<RealtimeDatabase>(database_);
  database_.url(Secrets::FIREBASE_DATABASE_URL);

  initialized_ = true;
  Serial.println("[FIREBASE] Da khoi tao.");
}

void FirebaseService::tick() {
  if (!initialized_) {
    return;
  }

  app_.loop();
  database_.loop();
}

bool FirebaseService::isReady() {
  return initialized_ && app_.ready();
}

bool FirebaseService::readControl(ControlState& control) {
  if (!isReady()) {
    return false;
  }

  const String json = database_.get<String>(
      asyncClient_,
      devicePath() + "/control");

  if (!operationSucceeded("Doc control")) {
    return false;
  }

  if (json.length() == 0 || json == "null") {
    return false;
  }

  DynamicJsonDocument document(2048);
  const DeserializationError error = deserializeJson(document, json);
  if (error) {
    Serial.printf(
        "[FIREBASE] Control JSON loi: %s\n",
        error.c_str());
    return false;
  }

  String modeValue = document["mode"] | "AUTO";
  String commandValue = document["pumpCommand"] | "OFF";

  control.mode = modeFromString(modeValue);
  commandValue.toUpperCase();
  control.pumpCommandOn = commandValue == "ON";

  uint32_t maxRun = document["maxRunSeconds"] |
                    Config::DEFAULT_MAX_RUN_SECONDS;
  control.maxRunSeconds = constrain(
      maxRun,
      Config::MIN_MAX_RUN_SECONDS,
      Config::MAX_MAX_RUN_SECONDS);

  return true;
}

bool FirebaseService::readSchedulesJson(String& json) {
  if (!isReady()) {
    return false;
  }

  json = database_.get<String>(
      asyncClient_,
      devicePath() + "/schedules");

  return operationSucceeded("Doc schedules");
}

bool FirebaseService::writeSensors(const SensorData& data) {
  if (!isReady()) {
    return false;
  }

  String json = "{";
  json += "\"temperature\":";
  json += data.dhtValid ? String(data.temperature, 1) : "null";
  json += ",\"airHumidity\":";
  json += data.dhtValid ? String(data.airHumidity, 1) : "null";
  json += ",\"soilMoisture\":";
  json += data.soilValid ? String(data.soilMoisture, 1) : "null";
  json += ",\"soilRaw\":";
  json += String(data.soilRaw);
  json += ",\"dhtValid\":";
  json += data.dhtValid ? "true" : "false";
  json += ",\"soilValid\":";
  json += data.soilValid ? "true" : "false";
  json += ",\"updatedAt\":";
  json += String(static_cast<double>(data.timestampMs), 0);
  json += ",\"isDemo\":false";
  json += "}";

  const bool ok = database_.set<object_t>(
      asyncClient_,
      devicePath() + "/sensors",
      object_t(json));

  return ok && operationSucceeded("Ghi sensors");
}

bool FirebaseService::writeStatus(
    bool online,
    const SensorData& data,
    const ControlState& control,
    bool pumpRunning,
    PumpReason pumpReason) {
  if (!isReady()) {
    return false;
  }

  String json = "{";
  json += "\"online\":";
  json += online ? "true" : "false";
  json += ",\"lastSeen\":";
  json += String(static_cast<double>(data.timestampMs), 0);
  json += ",\"pump\":\"";
  json += pumpRunning ? "ON" : "OFF";
  json += "\",\"mode\":\"";
  json += modeToString(control.mode);
  json += "\",\"pumpReason\":\"";
  json += pumpReasonToString(pumpReason);
  json += "\",\"firmwareVersion\":\"";
  json += Config::FIRMWARE_VERSION;
  json += "\"}";

  const bool ok = database_.set<object_t>(
      asyncClient_,
      devicePath() + "/status",
      object_t(json));

  return ok && operationSucceeded("Ghi status");
}

bool FirebaseService::writeHistory(
    const SensorData& data,
    const ControlState& control,
    bool pumpRunning,
    PumpReason pumpReason) {
  if (!isReady() || data.timestampMs == 0) {
    return false;
  }

  String json = "{";
  json += "\"temperature\":";
  json += data.dhtValid ? String(data.temperature, 1) : "null";
  json += ",\"airHumidity\":";
  json += data.dhtValid ? String(data.airHumidity, 1) : "null";
  json += ",\"soilMoisture\":";
  json += data.soilValid ? String(data.soilMoisture, 1) : "null";
  json += ",\"soilRaw\":";
  json += String(data.soilRaw);
  json += ",\"pump\":\"";
  json += pumpRunning ? "ON" : "OFF";
  json += "\",\"mode\":\"";
  json += modeToString(control.mode);
  json += "\",\"pumpReason\":\"";
  json += pumpReasonToString(pumpReason);
  json += "\",\"timestamp\":";
  json += String(static_cast<double>(data.timestampMs), 0);
  json += ",\"isDemo\":false";
  json += "}";

  const String name = database_.push<object_t>(
      asyncClient_,
      devicePath() + "/history",
      object_t(json));

  return name.length() > 0 &&
         operationSucceeded("Ghi history");
}

bool FirebaseService::writeActivity(
    const String& type,
    const String& message,
    const String& source,
    uint64_t timestampMs) {
  if (!isReady() || timestampMs == 0) {
    return false;
  }

  String json = "{";
  json += "\"type\":\"" + escapeJson(type) + "\"";
  json += ",\"message\":\"" + escapeJson(message) + "\"";
  json += ",\"source\":\"" + escapeJson(source) + "\"";
  json += ",\"createdAt\":";
  json += String(static_cast<double>(timestampMs), 0);
  json += ",\"userEmail\":\"ESP32\"";
  json += ",\"isDemo\":false";
  json += "}";

  const String name = database_.push<object_t>(
      asyncClient_,
      devicePath() + "/activityLogs",
      object_t(json));

  return name.length() > 0 &&
         operationSucceeded("Ghi activity");
}

bool FirebaseService::setControl(
    SystemMode mode,
    bool pumpCommandOn) {
  if (!isReady()) {
    return false;
  }

  String json = "{";
  json += "\"mode\":\"";
  json += modeToString(mode);
  json += "\",\"pumpCommand\":\"";
  json += pumpCommandOn ? "ON" : "OFF";
  json += "\"}";

  const bool ok = database_.update(
      asyncClient_,
      devicePath() + "/control",
      object_t(json));

  return ok && operationSucceeded("Dong bo control");
}

bool FirebaseService::setPumpCommandOff() {
  if (!isReady()) {
    return false;
  }

  const bool ok = database_.set<String>(
      asyncClient_,
      devicePath() + "/control/pumpCommand",
      "OFF");

  return ok && operationSucceeded("Tat pumpCommand");
}

bool FirebaseService::markScheduleExecuted(
    const String& scheduleId,
    uint64_t timestampMs,
    uint32_t dateKey) {
  if (!isReady() || scheduleId.length() == 0) {
    return false;
  }

  String json = "{";
  json += "\"lastRunAt\":";
  json += String(static_cast<double>(timestampMs), 0);
  json += ",\"lastRunDateKey\":";
  json += String(dateKey);
  json += "}";

  const bool ok = database_.update(
      asyncClient_,
      devicePath() + "/schedules/" + scheduleId,
      object_t(json));

  return ok && operationSucceeded("Cap nhat lich");
}

String FirebaseService::devicePath() const {
  return String("/devices/") + Config::DEVICE_ID;
}

void FirebaseService::processResult(AsyncResult& result) {
  if (!result.isResult()) {
    return;
  }

  if (result.isEvent()) {
    Firebase.printf(
        "[FIREBASE EVENT] %s: %s, code=%d\n",
        result.uid().c_str(),
        result.eventLog().message().c_str(),
        result.eventLog().code());
  }

  if (result.isError()) {
    Firebase.printf(
        "[FIREBASE ERROR] %s: %s, code=%d\n",
        result.uid().c_str(),
        result.error().message().c_str(),
        result.error().code());
  }

  // Cố ý không in result.c_str() để không lộ token đăng nhập.
}

String FirebaseService::escapeJson(const String& value) {
  String escaped;
  escaped.reserve(value.length() + 8);

  for (size_t i = 0; i < value.length(); ++i) {
    const char character = value.charAt(i);

    switch (character) {
      case '\\':
        escaped += "\\\\";
        break;
      case '"':
        escaped += "\\\"";
        break;
      case '\n':
        escaped += "\\n";
        break;
      case '\r':
        escaped += "\\r";
        break;
      case '\t':
        escaped += "\\t";
        break;
      default:
        escaped += character;
        break;
    }
  }

  return escaped;
}

bool FirebaseService::operationSucceeded(
    const char* operationName) {
  if (asyncClient_.lastError().code() == 0) {
    return true;
  }

  Firebase.printf(
      "[FIREBASE] %s that bai: %s, code=%d\n",
      operationName,
      asyncClient_.lastError().message().c_str(),
      asyncClient_.lastError().code());

  return false;
}
