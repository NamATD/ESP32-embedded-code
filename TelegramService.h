#pragma once

#include <Arduino.h>
#include <UniversalTelegramBot.h>
#include <WiFiClientSecure.h>
#include <WiFi.h>

class ITelegramCommandHandler {
 public:
  virtual ~ITelegramCommandHandler() = default;

  virtual bool handleTelegramCommand(
      const String& command,
      String& response) = 0;
};

class TelegramService {
 public:
  explicit TelegramService(ITelegramCommandHandler& handler);

  void begin();
  void tick(bool wifiConnected, bool timeSynchronized);

  bool send(const String& message);

 private:
  ITelegramCommandHandler& handler_;
  WiFiClientSecure client_;
  UniversalTelegramBot bot_;

  uint32_t lastPollAt_ = 0;
  bool initialized_ = false;

  void processMessages(int messageCount);
  bool isAuthorized(const String& chatId) const;
  String helpText() const;
};
