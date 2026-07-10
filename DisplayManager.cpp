#include "DisplayManager.h"

#include "Config.h"

DisplayManager::DisplayManager()
    : display_(
          Config::OLED_WIDTH,
          Config::OLED_HEIGHT,
          &SPI,
          Config::OLED_DC_PIN,
          Config::OLED_RESET_PIN,
          Config::OLED_CS_PIN,
          8000000UL) {}

void DisplayManager::begin() {
  SPI.begin(
      Config::OLED_SCK_PIN,
      -1,
      Config::OLED_MOSI_PIN,
      Config::OLED_CS_PIN);

  ready_ = display_.begin(SSD1306_SWITCHCAPVCC);

  if (!ready_) {
    Serial.println("[OLED] Khoi tao that bai.");
    return;
  }

  display_.clearDisplay();
  display_.setTextColor(SSD1306_WHITE);
  display_.setTextSize(1);
  display_.setCursor(0, 0);
  display_.println("AUTOMATED TREE");
  display_.println("Starting...");
  display_.display();
}

void DisplayManager::tick(
    const SensorData& data,
    const ControlState& control,
    bool pumpRunning,
    PumpReason pumpReason,
    uint32_t remainingSeconds,
    bool wifiConnected,
    bool firebaseReady,
    const String& ipAddress) {
  if (!ready_) {
    return;
  }

  const uint32_t now = millis();

  if (lastPageChangedAt_ == 0 ||
      now - lastPageChangedAt_ >=
          Config::DISPLAY_PAGE_INTERVAL_MS) {
    lastPageChangedAt_ = now;
    page_ = (page_ + 1) % 3;
  }

  if (lastDrawAt_ != 0 &&
      now - lastDrawAt_ < Config::DISPLAY_INTERVAL_MS) {
    return;
  }

  lastDrawAt_ = now;

  display_.clearDisplay();
  display_.setTextColor(SSD1306_WHITE);
  display_.setTextSize(1);
  display_.setCursor(0, 0);

  if (page_ == 0) {
    drawSensorPage(data);
  } else if (page_ == 1) {
    drawSystemPage(
        control,
        pumpRunning,
        pumpReason,
        wifiConnected,
        firebaseReady);
  } else {
    drawPumpPage(
        pumpRunning,
        pumpReason,
        remainingSeconds,
        ipAddress);
  }

  display_.display();
}

void DisplayManager::drawSensorPage(
    const SensorData& data) {
  display_.println("SENSORS");
  display_.drawLine(0, 10, 127, 10, SSD1306_WHITE);

  display_.setCursor(0, 16);
  display_.print("Temp: ");
  if (data.dhtValid) {
    display_.print(data.temperature, 1);
    display_.println(" C");
  } else {
    display_.println("--");
  }

  display_.print("Air : ");
  if (data.dhtValid) {
    display_.print(data.airHumidity, 1);
    display_.println(" %");
  } else {
    display_.println("--");
  }

  display_.print("Soil: ");
  if (data.soilValid) {
    display_.print(data.soilMoisture, 1);
    display_.println(" %");
  } else {
    display_.println("--");
  }

  display_.print("RAW : ");
  display_.println(data.soilRaw);
}

void DisplayManager::drawSystemPage(
    const ControlState& control,
    bool pumpRunning,
    PumpReason pumpReason,
    bool wifiConnected,
    bool firebaseReady) {
  display_.println("SYSTEM");
  display_.drawLine(0, 10, 127, 10, SSD1306_WHITE);

  display_.setCursor(0, 16);
  display_.print("Mode: ");
  display_.println(modeToString(control.mode));

  display_.print("Pump: ");
  display_.println(pumpRunning ? "ON" : "OFF");

  display_.print("WiFi: ");
  display_.println(wifiConnected ? "OK" : "OFF");

  display_.print("Cloud:");
  display_.println(firebaseReady ? " OK" : " OFF");

  display_.print("Why : ");
  display_.println(pumpReasonToString(pumpReason));
}

void DisplayManager::drawPumpPage(
    bool pumpRunning,
    PumpReason pumpReason,
    uint32_t remainingSeconds,
    const String& ipAddress) {
  display_.println("PUMP / NETWORK");
  display_.drawLine(0, 10, 127, 10, SSD1306_WHITE);

  display_.setCursor(0, 16);

  if (pumpRunning) {
    display_.setTextSize(2);
    display_.println("RUNNING");
    display_.setTextSize(1);
    display_.print("Remain: ");
    display_.print(remainingSeconds);
    display_.println(" s");
  } else {
    display_.setTextSize(2);
    display_.println("STOPPED");
    display_.setTextSize(1);
  }

  display_.print("Reason: ");
  display_.println(pumpReasonToString(pumpReason));

  display_.print("IP: ");
  display_.println(ipAddress);
}
