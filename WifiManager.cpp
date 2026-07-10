#include "WifiManager.h"

#include "Config.h"
#include "Secrets.h"

void WifiManager::begin() {
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.persistent(false);

  connect();

  const uint32_t startedAt = millis();
  while (!isConnected() && millis() - startedAt < 20000) {
    delay(250);
    Serial.print(".");
  }

  Serial.println();

  previousConnected_ = isConnected();
  if (previousConnected_) {
    connectedEvent_ = true;
    Serial.printf("[WIFI] Da ket noi. IP: %s\n", ipAddress().c_str());
  } else {
    Serial.println("[WIFI] Khoi dong khong co mang, AUTO cuc bo van hoat dong.");
  }
}

void WifiManager::connect() {
  Serial.printf("[WIFI] Dang ket noi den %s", Secrets::WIFI_SSID);
  WiFi.disconnect(false, false);
  WiFi.begin(Secrets::WIFI_SSID, Secrets::WIFI_PASSWORD);
  lastReconnectAttemptAt_ = millis();
}

void WifiManager::tick() {
  const bool connected = isConnected();

  if (connected != previousConnected_) {
    if (connected) {
      connectedEvent_ = true;
      Serial.printf("[WIFI] Da ket noi lai. IP: %s\n", ipAddress().c_str());
    } else {
      disconnectedEvent_ = true;
      Serial.println("[WIFI] Mat ket noi.");
    }
    previousConnected_ = connected;
  }

  if (!connected &&
      millis() - lastReconnectAttemptAt_ >= Config::WIFI_RECONNECT_INTERVAL_MS) {
    connect();
  }
}

bool WifiManager::isConnected() const {
  return WiFi.status() == WL_CONNECTED;
}

String WifiManager::ipAddress() const {
  return isConnected() ? WiFi.localIP().toString() : "OFFLINE";
}

bool WifiManager::consumeConnectedEvent() {
  const bool value = connectedEvent_;
  connectedEvent_ = false;
  return value;
}

bool WifiManager::consumeDisconnectedEvent() {
  const bool value = disconnectedEvent_;
  disconnectedEvent_ = false;
  return value;
}
