// Sao chép file này thành include/secrets.h rồi điền thông tin hotspot.
// secrets.h đã nằm trong .gitignore.
#pragma once

#define WIFI_SSID "ten-hotspot"
#define WIFI_PASSWORD "mat-khau"

// WiFi do ESP32 tự phát, mở http://192.168.4.1. Mật khẩu từ 8 ký tự.
#define AP_SSID "VAN-ESP32"
#define AP_PASSWORD "doi-mat-khau"
