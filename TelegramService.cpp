#include "TelegramService.h"

#include "Config.h"
#include "Secrets.h"

TelegramService::TelegramService(
    ITelegramCommandHandler& handler)
    : handler_(handler),
      bot_(Secrets::TELEGRAM_BOT_TOKEN, client_) {}

void TelegramService::begin() {
  client_.setCACert(TELEGRAM_CERTIFICATE_ROOT);
  initialized_ = true;
}

void TelegramService::tick(
    bool wifiConnected,
    bool timeSynchronized) {
  if (!initialized_ ||
      !wifiConnected ||
      !timeSynchronized) {
    return;
  }

  const uint32_t now = millis();
  if (lastPollAt_ != 0 &&
      now - lastPollAt_ < Config::TELEGRAM_POLL_INTERVAL_MS) {
    return;
  }

  lastPollAt_ = now;

  int messageCount =
      bot_.getUpdates(bot_.last_message_received + 1);

  while (messageCount > 0) {
    processMessages(messageCount);
    messageCount =
        bot_.getUpdates(bot_.last_message_received + 1);
  }
}

bool TelegramService::send(const String& message) {
  if (!initialized_ ||
      WiFi.status() != WL_CONNECTED ||
      String(Secrets::TELEGRAM_CHAT_ID).length() == 0) {
    return false;
  }

  return bot_.sendMessage(
      Secrets::TELEGRAM_CHAT_ID,
      message,
      "");
}

void TelegramService::processMessages(int messageCount) {
  for (int i = 0; i < messageCount; ++i) {
    const String chatId = bot_.messages[i].chat_id;
    String command = bot_.messages[i].text;
    command.trim();
    command.toLowerCase();

    if (!isAuthorized(chatId)) {
      bot_.sendMessage(
          chatId,
          "Ban khong co quyen dieu khien thiet bi nay.",
          "");
      continue;
    }

    if (command == "/start" || command == "/help") {
      bot_.sendMessage(chatId, helpText(), "");
      continue;
    }

    String response;
    if (!handler_.handleTelegramCommand(command, response)) {
      response =
          "Lenh khong hop le.\n\n" +
          helpText();
    }

    bot_.sendMessage(chatId, response, "");
  }
}

bool TelegramService::isAuthorized(
    const String& chatId) const {
  return chatId == Secrets::TELEGRAM_CHAT_ID;
}

String TelegramService::helpText() const {
  String text = "AUTOMATED TREE BOT\n\n";
  text += "/status - Trang thai he thong\n";
  text += "/ip - Dia chi IP\n";
  text += "/pump_on - Bat bom thu cong\n";
  text += "/pump_off - Tat bom\n";
  text += "/auto - Chuyen sang tu dong\n";
  text += "/manual - Chuyen sang thu cong\n";
  text += "/sensors - Xem cam bien\n";
  return text;
}
