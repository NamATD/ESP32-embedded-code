#include "AppController.h"

#include "Config.h"

AppController::AppController()
    : sensors_(timeService_),
      schedules_(timeService_),
      telegram_(*this) {}

void AppController::begin() {
  Serial.begin(115200);
  delay(300);

  Serial.println();
  Serial.println("================================");
  Serial.println(" AUTOMATED TREE - OOP FIRMWARE");
  Serial.println("================================");

  // Bơm phải OFF trước mọi kết nối mạng.
  pump_.begin();
  pump_.setMaxRunSeconds(Config::DEFAULT_MAX_RUN_SECONDS);

  timeService_.begin();
  sensors_.begin();
  display_.begin();
  network_.begin();

  timeService_.tick(network_.isConnected());
  firebase_.begin();
  telegram_.begin();

  control_.mode = SystemMode::AUTO_MODE;
  control_.pumpCommandOn = false;
  control_.maxRunSeconds = Config::DEFAULT_MAX_RUN_SECONDS;
  previousMode_ = control_.mode;

  telegram_.send(
      "ESP32 da khoi dong.\n"
      "Bom dang OFF de dam bao an toan.");
}

void AppController::tick() {
  network_.tick();
  timeService_.tick(network_.isConnected());
  firebase_.tick();
  sensors_.tick();
  pump_.tick();

  // Xử lý sự kiện bơm ngay sau safety tick để lệnh ON cũ
  // không thể bật lại bơm sau khi vừa hết maxRunSeconds.
  processPumpEvents();

  processConnectivityEvents();
  processFirebaseTasks();
  processControl();
  processSchedules();
  processAutomaticMode();
  processAlerts();

  telegram_.tick(
      network_.isConnected(),
      timeService_.isSynchronized());

  display_.tick(
      sensors_.data(),
      control_,
      pump_.isRunning(),
      pump_.reason(),
      pump_.remainingSeconds(),
      network_.isConnected(),
      firebase_.isReady(),
      network_.ipAddress());

  delay(2);
}

bool AppController::handleTelegramCommand(
    const String& command,
    String& response) {
  if (command == "/status") {
    response = buildStatusMessage();
    return true;
  }

  if (command == "/sensors") {
    response = buildSensorMessage();
    return true;
  }

  if (command == "/ip") {
    response =
        "IP: " + network_.ipAddress() +
        "\nWi-Fi: " +
        String(network_.isConnected() ? "ONLINE" : "OFFLINE");
    return true;
  }

  if (command == "/pump_on") {
    applyManualCommand(
        true,
        PumpReason::MANUAL_TELEGRAM,
        "TELEGRAM");
    response =
        "Da yeu cau BAT bom o che do MANUAL.\n"
        "Bom se tu tat khi het gioi han an toan.";
    return true;
  }

  if (command == "/pump_off") {
    applyManualCommand(
        false,
        PumpReason::MANUAL_TELEGRAM,
        "TELEGRAM");
    response = "Da TAT bom.";
    return true;
  }

  if (command == "/auto") {
    switchMode(SystemMode::AUTO_MODE, "TELEGRAM");
    response =
        "Da chuyen sang AUTO.\n"
        "He thong se dua vao do am dat va lich tuoi.";
    return true;
  }

  if (command == "/manual") {
    switchMode(SystemMode::MANUAL_MODE, "TELEGRAM");
    response =
        "Da chuyen sang MANUAL.\n"
        "Bom hien dang OFF.";
    return true;
  }

  return false;
}

void AppController::processConnectivityEvents() {
  if (network_.consumeDisconnectedEvent()) {
    // Không thể gửi Telegram khi đã mất mạng.
    Serial.println(
        "[APP] Mat mang. AUTO cuc bo va gioi han bom van hoat dong.");
  }

  if (network_.consumeConnectedEvent()) {
    timeService_.tick(true);

    if (millis() > 5000) {
      telegram_.send(
          "Wi-Fi da duoc khoi phuc.\nIP: " +
          network_.ipAddress());
    }
  }
}

void AppController::processFirebaseTasks() {
  if (!network_.isConnected() || !firebase_.isReady()) {
    return;
  }

  const uint32_t now = millis();

  if (lastControlReadAt_ == 0 ||
      now - lastControlReadAt_ >=
          Config::FIREBASE_CONTROL_INTERVAL_MS) {
    lastControlReadAt_ = now;

    ControlState newControl = control_;
    if (firebase_.readControl(newControl)) {
      const SystemMode oldMode = control_.mode;
      control_ = newControl;
      pump_.setMaxRunSeconds(control_.maxRunSeconds);

      if (oldMode != control_.mode) {
        if (control_.mode == SystemMode::AUTO_MODE &&
            pump_.isRunning()) {
          pump_.turnOff(PumpReason::MODE_CHANGED);
        }

        logActivity(
            "MODE_CHANGED",
            String("Chuyen che do sang ") +
                modeToString(control_.mode),
            "WEB");
      }
    }
  }

  if (lastSensorUploadAt_ == 0 ||
      now - lastSensorUploadAt_ >=
          Config::FIREBASE_SENSOR_UPLOAD_INTERVAL_MS) {
    lastSensorUploadAt_ = now;
    firebase_.writeSensors(sensors_.data());
  }

  if (lastStatusUploadAt_ == 0 ||
      now - lastStatusUploadAt_ >=
          Config::FIREBASE_STATUS_INTERVAL_MS) {
    lastStatusUploadAt_ = now;
    uploadStatusNow();
  }

  if (lastHistoryAt_ == 0 ||
      now - lastHistoryAt_ >=
          Config::FIREBASE_HISTORY_INTERVAL_MS) {
    lastHistoryAt_ = now;
    firebase_.writeHistory(
        sensors_.data(),
        control_,
        pump_.isRunning(),
        pump_.reason());
  }

  if (lastScheduleReadAt_ == 0 ||
      now - lastScheduleReadAt_ >=
          Config::FIREBASE_SCHEDULE_INTERVAL_MS) {
    lastScheduleReadAt_ = now;

    String json;
    if (firebase_.readSchedulesJson(json)) {
      schedules_.loadFromJson(json);
    }
  }
}

void AppController::processControl() {
  if (control_.mode == SystemMode::MANUAL_MODE) {
    if (control_.pumpCommandOn && !pump_.isRunning()) {
      pump_.turnOn(PumpReason::MANUAL_WEB);
    } else if (!control_.pumpCommandOn &&
               pump_.isRunning() &&
               (pump_.reason() == PumpReason::MANUAL_WEB ||
                pump_.reason() == PumpReason::MANUAL_TELEGRAM)) {
      pump_.turnOff(PumpReason::MANUAL_WEB);
    }
  }

  previousMode_ = control_.mode;
}

void AppController::processAutomaticMode() {
  if (control_.mode != SystemMode::AUTO_MODE) {
    return;
  }

  const SensorData& data = sensors_.data();

  if (!data.soilValid) {
    if (pump_.isRunning() &&
        (pump_.reason() == PumpReason::AUTO_SOIL ||
         pump_.reason() == PumpReason::AUTO_SCHEDULE)) {
      pump_.turnOff(PumpReason::SAFETY_SENSOR);
    }
    return;
  }

  if (pump_.isRunning()) {
    if (pump_.reason() == PumpReason::AUTO_SOIL &&
        data.soilMoisture >=
            Config::AUTO_STOP_SOIL_PERCENT) {
      pump_.turnOff(PumpReason::AUTO_SOIL);
    }
    return;
  }

  if (data.soilMoisture <
          Config::AUTO_START_SOIL_PERCENT &&
      pump_.canStartAutomatic()) {
    pump_.turnOn(PumpReason::AUTO_SOIL);
  }
}

void AppController::processSchedules() {
  if (control_.mode != SystemMode::AUTO_MODE ||
      pump_.isRunning() ||
      !timeService_.isSynchronized()) {
    return;
  }

  const ScheduleItem* due = schedules_.findDueSchedule();
  if (due == nullptr) {
    return;
  }

  const uint32_t dateKey = timeService_.currentDateKey();

  if (pump_.turnOn(
          PumpReason::AUTO_SCHEDULE,
          due->durationSeconds)) {
    schedules_.markExecuted(due->id, dateKey);

    firebase_.markScheduleExecuted(
        due->id,
        timeService_.epochMilliseconds(),
        dateKey);

    logActivity(
        "SCHEDULE_STARTED",
        "Bat bom theo lich: " + due->name,
        "SCHEDULE");
  }
}

void AppController::processPumpEvents() {
  const bool maxRuntime = pump_.consumeMaxRuntimeEvent();

  if (!pump_.consumeStateChanged()) {
    return;
  }

  control_.pumpCommandOn =
      control_.mode == SystemMode::MANUAL_MODE &&
      pump_.isRunning();

  if (!pump_.isRunning() && firebase_.isReady()) {
    firebase_.setPumpCommandOff();
  }

  uploadStatusNow();

  if (pump_.isRunning()) {
    const String message =
        String("May bom da BAT.\nLy do: ") +
        pumpReasonToString(pump_.reason()) +
        "\nGioi han: " +
        String(pump_.maxRunSeconds()) + " giay";

    telegram_.send(message);

    logActivity(
        "PUMP_ON",
        String("May bom bat: ") +
            pumpReasonToString(pump_.reason()),
        "ESP32");
  } else {
    String message =
        String("May bom da TAT.\nLy do: ") +
        pumpReasonToString(pump_.reason());

    if (maxRuntime ||
        pump_.reason() == PumpReason::MAX_RUNTIME) {
      message +=
          "\nHe thong da ngat do het thoi gian an toan.";
    }

    telegram_.send(message);

    logActivity(
        "PUMP_OFF",
        String("May bom tat: ") +
            pumpReasonToString(pump_.reason()),
        "ESP32");
  }

  firebase_.writeHistory(
      sensors_.data(),
      control_,
      pump_.isRunning(),
      pump_.reason());
}

void AppController::processAlerts() {
  const SensorData& data = sensors_.data();

  if (!data.dhtValid) {
    if (!dhtErrorAlertSent_) {
      dhtErrorAlertSent_ = true;
      telegram_.send(
          "CANH BAO: Khong doc duoc cam bien DHT11.");
      logActivity(
          "SENSOR_ERROR",
          "Khong doc duoc DHT11",
          "ESP32");
    }
  } else {
    dhtErrorAlertSent_ = false;

    if (data.temperature >=
            Config::HIGH_TEMPERATURE_C &&
        !highTemperatureAlertSent_) {
      highTemperatureAlertSent_ = true;
      telegram_.send(
          "CANH BAO: Nhiet do cao " +
          String(data.temperature, 1) + " C.");
    }

    if (data.temperature <=
        Config::HIGH_TEMPERATURE_RESET_C) {
      highTemperatureAlertSent_ = false;
    }
  }

  if (!data.soilValid) {
    if (!soilErrorAlertSent_) {
      soilErrorAlertSent_ = true;
      telegram_.send(
          "CANH BAO: Cam bien do am dat khong hop le.");
      logActivity(
          "SENSOR_ERROR",
          "Cam bien dat khong hop le",
          "ESP32");
    }
    return;
  }

  soilErrorAlertSent_ = false;

  if (data.soilMoisture <=
          Config::SOIL_DRY_ALERT_PERCENT &&
      !soilDryAlertSent_) {
    soilDryAlertSent_ = true;
    telegram_.send(
        "CANH BAO: Dat dang kho, do am " +
        String(data.soilMoisture, 1) + "%.");
  }

  if (data.soilMoisture >=
      Config::SOIL_ALERT_RESET_PERCENT) {
    soilDryAlertSent_ = false;
  }
}

void AppController::applyManualCommand(
    bool turnOn,
    PumpReason sourceReason,
    const String& sourceName) {
  control_.mode = SystemMode::MANUAL_MODE;
  control_.pumpCommandOn = turnOn;

  if (turnOn) {
    pump_.turnOn(sourceReason);
  } else {
    pump_.turnOff(sourceReason);
  }

  firebase_.setControl(
      SystemMode::MANUAL_MODE,
      turnOn);

  logActivity(
      turnOn ? "MANUAL_PUMP_ON" : "MANUAL_PUMP_OFF",
      turnOn ? "Bat bom thu cong" : "Tat bom thu cong",
      sourceName);
}

void AppController::switchMode(
    SystemMode mode,
    const String& sourceName) {
  control_.mode = mode;
  control_.pumpCommandOn = false;

  if (pump_.isRunning()) {
    pump_.turnOff(PumpReason::MODE_CHANGED);
  }

  firebase_.setControl(mode, false);

  logActivity(
      "MODE_CHANGED",
      String("Chuyen che do sang ") +
          modeToString(mode),
      sourceName);
}

void AppController::uploadStatusNow() {
  if (!firebase_.isReady()) {
    return;
  }

  firebase_.writeStatus(
      network_.isConnected(),
      sensors_.data(),
      control_,
      pump_.isRunning(),
      pump_.reason());
}

void AppController::logActivity(
    const String& type,
    const String& message,
    const String& source) {
  firebase_.writeActivity(
      type,
      message,
      source,
      timeService_.epochMilliseconds());
}

String AppController::buildStatusMessage() {
  String message = "TRANG THAI HE THONG\n\n";
  message += "Mode: ";
  message += modeToString(control_.mode);
  message += "\nPump: ";
  message += pump_.isRunning() ? "ON" : "OFF";
  message += "\nReason: ";
  message += pumpReasonToString(pump_.reason());
  message += "\nWi-Fi: ";
  message += network_.isConnected() ? "ONLINE" : "OFFLINE";
  message += "\nFirebase: ";
  message += firebase_.isReady() ? "READY" : "OFFLINE";
  message += "\nIP: ";
  message += network_.ipAddress();
  message += "\nTime: ";
  message += timeService_.formattedDateTime();

  if (pump_.isRunning()) {
    message += "\nRemaining: ";
    message += String(pump_.remainingSeconds());
    message += " s";
  }

  message += "\n\n";
  message += buildSensorMessage();

  return message;
}

String AppController::buildSensorMessage() {
  const SensorData& data = sensors_.data();

  String message = "CAM BIEN\n";
  message += "Nhiet do: ";
  message += data.dhtValid
                 ? String(data.temperature, 1) + " C"
                 : "--";
  message += "\nDo am KK: ";
  message += data.dhtValid
                 ? String(data.airHumidity, 1) + "%"
                 : "--";
  message += "\nDo am dat: ";
  message += data.soilValid
                 ? String(data.soilMoisture, 1) + "%"
                 : "--";
  message += "\nSoil RAW: ";
  message += String(data.soilRaw);

  return message;
}
