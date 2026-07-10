#pragma once

#include <Arduino.h>
#include <WiFi.h>

class WifiManager {
 public:
  void begin();
  void tick();

  bool isConnected() const;
  String ipAddress() const;

  bool consumeConnectedEvent();
  bool consumeDisconnectedEvent();

 private:
  bool previousConnected_ = false;
  bool connectedEvent_ = false;
  bool disconnectedEvent_ = false;
  uint32_t lastReconnectAttemptAt_ = 0;

  void connect();
};
