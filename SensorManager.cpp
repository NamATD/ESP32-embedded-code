#include "SensorManager.h"

#include <math.h>

#include "Config.h"

SensorManager::SensorManager(TimeService& timeService)
    : timeService_(timeService),
      dht_(Config::DHT_PIN, DHT11) {}

void SensorManager::begin() {
  pinMode(Config::SOIL_PIN, INPUT);
  analogReadResolution(12);
  dht_.begin();
}

void SensorManager::tick() {
  const uint32_t now = millis();
  if (lastReadAt_ != 0 &&
      now - lastReadAt_ < Config::SENSOR_READ_INTERVAL_MS) {
    return;
  }

  lastReadAt_ = now;

  const float temperature = dht_.readTemperature();
  const float humidity = dht_.readHumidity();
  const int soilRaw = readSoilRawAverage();

  data_.dhtValid = !isnan(temperature) && !isnan(humidity);
  data_.soilValid =
      soilRaw >= Config::SOIL_VALID_MIN_RAW &&
      soilRaw <= Config::SOIL_VALID_MAX_RAW;

  if (data_.dhtValid) {
    data_.temperature = temperature;
    data_.airHumidity = humidity;
  }

  data_.soilRaw = soilRaw;
  data_.soilMoisture =
      data_.soilValid ? soilRawToPercent(soilRaw) : NAN;
  data_.timestampMs = timeService_.epochMilliseconds();

  freshData_ = true;

  Serial.printf(
      "[SENSOR] T=%.1fC H=%.1f%% Soil=%.1f%% RAW=%d DHT=%s SOIL=%s\n",
      data_.temperature,
      data_.airHumidity,
      data_.soilMoisture,
      data_.soilRaw,
      data_.dhtValid ? "OK" : "ERR",
      data_.soilValid ? "OK" : "ERR");
}

const SensorData& SensorManager::data() const {
  return data_;
}

bool SensorManager::hasFreshData() const {
  return freshData_;
}

int SensorManager::readSoilRawAverage() const {
  constexpr uint8_t sampleCount = 12;
  uint32_t total = 0;

  for (uint8_t i = 0; i < sampleCount; ++i) {
    total += analogRead(Config::SOIL_PIN);
    delay(3);
  }

  return static_cast<int>(total / sampleCount);
}

float SensorManager::soilRawToPercent(int raw) const {
  const float denominator =
      static_cast<float>(Config::SOIL_DRY_RAW - Config::SOIL_WET_RAW);

  if (fabsf(denominator) < 1.0F) {
    return 0.0F;
  }

  const float percent =
      100.0F *
      static_cast<float>(Config::SOIL_DRY_RAW - raw) /
      denominator;

  return constrain(percent, 0.0F, 100.0F);
}
