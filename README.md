# Automated Tree Firmware — ESP32 OOP

Firmware OOP cho hệ thống tưới cây IoT:

- ESP32 DevKit V1 / ESP32 Dev Module
- DHT11
- Cảm biến độ ẩm đất analog
- Relay và máy bơm
- OLED SSD1306 SPI
- Firebase Authentication + Realtime Database
- Website điều khiển
- Telegram Bot
- AUTO / MANUAL
- Lịch tưới
- History và activity logs
- Giới hạn thời gian chạy bơm
- AUTO cục bộ khi mất Internet

## 1. Chân mạch

| Linh kiện | Chân ESP32 |
|---|---:|
| DHT11 DATA | GPIO4 |
| Cảm biến đất AO | GPIO34 |
| Relay IN | GPIO32 |
| OLED D0 / SCK | GPIO18 |
| OLED D1 / MOSI | GPIO23 |
| OLED DC | GPIO25 |
| OLED CS | GPIO26 |
| OLED RES | GPIO27 |

## 2. Các thư viện cần cài

Mở **Arduino IDE → Library Manager** và cài:

1. FirebaseClient by Mobizt
2. UniversalTelegramBot
3. ArduinoJson
4. DHT sensor library by Adafruit
5. Adafruit Unified Sensor
6. Adafruit GFX Library
7. Adafruit SSD1306

`FirebaseClient` cần `app.loop()` để duy trì xác thực và tác vụ bất đồng bộ. UniversalTelegramBot dùng `getUpdates()` để nhận lệnh. OLED dùng constructor hardware SPI.

## 3. Những chỗ phải thay

Mở `Secrets.h` và thay:

```cpp
WIFI_SSID
WIFI_PASSWORD
FIREBASE_API_KEY
FIREBASE_USER_EMAIL
FIREBASE_USER_PASSWORD
FIREBASE_DATABASE_URL
TELEGRAM_BOT_TOKEN
TELEGRAM_CHAT_ID
```

Không gửi file `Secrets.h` thật lên GitHub công khai.

## 4. Hai cấu hình phần cứng phải kiểm tra

Trong `Config.h`:

```cpp
inline constexpr bool RELAY_ACTIVE_LOW = true;
```

- Relay bật khi GPIO32 = LOW: giữ `true`.
- Relay bật khi GPIO32 = HIGH: đổi thành `false`.

Hiệu chuẩn đất:

```cpp
SOIL_DRY_RAW
SOIL_WET_RAW
```

- Đọc RAW khi cảm biến ở đất khô.
- Đọc RAW khi cảm biến ở đất ướt.
- Điền hai giá trị thực tế.

## 5. Cấu trúc Firebase

```text
devices
└── esp32_01
    ├── control
    │   ├── mode: "AUTO" | "MANUAL"
    │   ├── pumpCommand: "ON" | "OFF"
    │   └── maxRunSeconds: 5..300
    ├── sensors
    ├── status
    ├── schedules
    ├── history
    └── activityLogs
```

Ví dụ lịch tưới:

```json
{
  "name": "Tưới buổi sáng",
  "time": "06:30",
  "duration": 20,
  "enabled": true,
  "days": [1, 2, 3, 4, 5, 6, 7]
}
```

Quy ước ngày:

- 1: thứ Hai
- 2: thứ Ba
- ...
- 7: Chủ nhật

## 6. Telegram commands

```text
/start
/help
/status
/ip
/sensors
/pump_on
/pump_off
/auto
/manual
```

Chỉ `TELEGRAM_CHAT_ID` trong `Secrets.h` được phép điều khiển.

## 7. Logic an toàn

- Relay OFF ngay khi khởi động.
- Chỉ `PumpController` được ghi chân relay.
- MANUAL ON vẫn bị giới hạn bởi `maxRunSeconds`.
- Khi hết thời gian, ESP32 tự tắt và đặt `pumpCommand = OFF`.
- AUTO dùng hysteresis: dưới 30% bật, đạt 45% tắt.
- AUTO có cooldown 60 giây giữa hai lần tưới.
- Cảm biến đất lỗi thì ngắt bơm AUTO.
- Mất Internet không làm mất bộ đếm an toàn.
- Dữ liệu cảm biến gửi mỗi 5 giây.
- History lưu mỗi 1 phút và khi bơm đổi trạng thái.
- Không in Firebase token ra Serial.

## 8. Lưu ý trạng thái Online

Firebase REST không có `onDisconnect` giống SDK web đầy đủ. ESP32 cập nhật `lastSeen` mỗi 10 giây. Website nên xem thiết bị là Offline nếu `lastSeen` cũ hơn khoảng 30 giây, thay vì chỉ tin tuyệt đối vào `status/online`.

## 9. Nạp code

- Board: ESP32 Dev Module
- Upload Speed: 115200
- Flash Mode: DIO
- Flash Frequency: 40 MHz
- Port: COM tương ứng, trước đây là COM5

Mở file `AutomatedTreeFirmware.ino`, Verify rồi Upload.

## 10. Thứ tự kiểm thử

1. Tháo nguồn máy bơm, chỉ để relay.
2. Nạp code và kiểm tra OLED/Serial.
3. Xác nhận Firebase nhận sensors và status.
4. Kiểm tra `/status`, `/pump_on`, `/pump_off`, `/auto`.
5. Xác định relay active LOW/HIGH.
6. Sau khi relay chạy đúng mới cấp nguồn máy bơm.
