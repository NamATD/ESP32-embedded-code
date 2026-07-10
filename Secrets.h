#pragma once

namespace Secrets {

// ========================
// Wi-Fi
// ========================
inline constexpr char WIFI_SSID[] = "iPhone";
inline constexpr char WIFI_PASSWORD[] = "11111111";

// ========================
// Firebase Authentication
// Dùng tài khoản riêng dành cho ESP32.
// ========================
inline constexpr char FIREBASE_API_KEY[] =  "AIzaSyAxBS9sd44AKXqYfbPL1d3Icw9_gmQwG4s";
inline constexpr char FIREBASE_USER_EMAIL[] = "esp32-01@automated-tree.com";
inline constexpr char FIREBASE_USER_PASSWORD[] = "nam12345";
inline constexpr char FIREBASE_DATABASE_URL[] =
    "https://automated-tree-system-default-rtdb.asia-southeast1.firebasedatabase.app";

// ========================
// Telegram
// ========================
inline constexpr char TELEGRAM_BOT_TOKEN[] = "8880256193:AAEr4ETyws5P3JhEb8ta6mKHFu_ToufgDKk";
inline constexpr char TELEGRAM_CHAT_ID[] = "8030312821";

}  // namespace Secrets
