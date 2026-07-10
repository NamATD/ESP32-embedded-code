#pragma once

#include <Arduino.h>
#include <DHT.h>

#include "Models.h"
#include "TimeService.h"

class SensorManager {
 public:
  explicit SensorManager(TimeService& timeService);

  void begin();
  void tick();

  const SensorData& data() const;
  bool hasFreshData() const;

 private:
  TimeService& timeService_;
  DHT dht_;
  SensorData data_;

  uint32_t lastReadAt_ = 0;
  bool freshData_ = false;

  int readSoilRawAverage() const;
  float soilRawToPercent(int raw) const;
};
