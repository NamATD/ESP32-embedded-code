#pragma once

#define ENABLE_USER_AUTH
#define ENABLE_DATABASE

#include <Arduino.h>
#include <FirebaseClient.h>
#include <WiFiClientSecure.h>

#include "Models.h"

class FirebaseService {
 public:
  FirebaseService();

  void begin();
  void tick();

  bool isReady();

  bool readControl(ControlState& control);
  bool readSchedulesJson(String& json);

  bool writeSensors(const SensorData& data);
  bool writeStatus(
      bool online,
      const SensorData& data,
      const ControlState& control,
      bool pumpRunning,
      PumpReason pumpReason);

  bool writeHistory(
      const SensorData& data,
      const ControlState& control,
      bool pumpRunning,
      PumpReason pumpReason);

  bool writeActivity(
      const String& type,
      const String& message,
      const String& source,
      uint64_t timestampMs);

  bool setControl(
      SystemMode mode,
      bool pumpCommandOn);

  bool setPumpCommandOff();
  bool markScheduleExecuted(
      const String& scheduleId,
      uint64_t timestampMs,
      uint32_t dateKey);

 private:
  WiFiClientSecure sslClient_;
  AsyncClientClass asyncClient_;
  UserAuth userAuth_;
  FirebaseApp app_;
  RealtimeDatabase database_;
  bool initialized_ = false;

  String devicePath() const;
  static void processResult(AsyncResult& result);
  static String escapeJson(const String& value);
  bool operationSucceeded(const char* operationName);
};
