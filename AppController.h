#pragma once

#include <Arduino.h>

#include "DisplayManager.h"
#include "FirebaseService.h"
#include "Models.h"
#include "WifiManager.h"
#include "PumpController.h"
#include "ScheduleManager.h"
#include "SensorManager.h"
#include "TelegramService.h"
#include "TimeService.h"

class AppController : public ITelegramCommandHandler {
 public:
  AppController();

  void begin();
  void tick();

  bool handleTelegramCommand(
      const String& command,
      String& response) override;

 private:
  TimeService timeService_;
  WifiManager network_;
  SensorManager sensors_;
  PumpController pump_;
  FirebaseService firebase_;
  ScheduleManager schedules_;
  TelegramService telegram_;
  DisplayManager display_;

  ControlState control_;
  SystemMode previousMode_ = SystemMode::AUTO_MODE;

  uint32_t lastControlReadAt_ = 0;
  uint32_t lastSensorUploadAt_ = 0;
  uint32_t lastStatusUploadAt_ = 0;
  uint32_t lastHistoryAt_ = 0;
  uint32_t lastScheduleReadAt_ = 0;

  bool soilDryAlertSent_ = false;
  bool highTemperatureAlertSent_ = false;
  bool dhtErrorAlertSent_ = false;
  bool soilErrorAlertSent_ = false;

  void processConnectivityEvents();
  void processFirebaseTasks();
  void processControl();
  void processAutomaticMode();
  void processSchedules();
  void processPumpEvents();
  void processAlerts();

  void applyManualCommand(
      bool turnOn,
      PumpReason sourceReason,
      const String& sourceName);

  void switchMode(
      SystemMode mode,
      const String& sourceName);

  void uploadStatusNow();
  void logActivity(
      const String& type,
      const String& message,
      const String& source);

  String buildStatusMessage();
  String buildSensorMessage();
};
