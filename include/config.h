// Toàn bộ thông số phần cứng và hiệu chuẩn nằm ở đây.
#pragma once

#include <Arduino.h>
#include <ValveMath.h>

// ---- Chân (theo bảng đấu dây) ----
constexpr uint8_t PIN_FEEDBACK = 34;  // D34: đọc dây feedback của van. ADC1, dùng được khi có WiFi
constexpr uint8_t PIN_SDA = 21;
constexpr uint8_t PIN_SCL = 22;

// Đổi thành true SAU KHI đã xác nhận mọi giá trị bên dưới bằng datasheet/đồng hồ đo.
// Khi còn false, web và Serial luôn cảnh báo số áp suất chưa đáng tin.
constexpr bool CALIBRATED = false;

// ---- Ngõ ra: ESP32 -> MCP4725 (chân OUT, 0-3.3V) -> ngõ vào điều khiển của van ----
constexpr valve::OutputConfig OUTPUT_CFG = {
    3.3f,    // vref: VCC THỰC ĐO của MCP4725 (V), cấp từ chân 3V3 của ESP32
    3.3f,    // limit: điện áp lớn nhất cho phép xuất ra (V)
    0.0f,    // signalMin: điện áp điều khiển ứng với pMin (V)
    10.0f,   // signalMax: điện áp điều khiển ứng với pMax (V). Van loại 0-5V thì đổi thành 5
    0.0f,    // pMin (kPa)
    600.0f,  // pMax (kPa) - GIÁ TRỊ TẠM, lấy theo nhãn van
};

// ---- Hồi tiếp: van -> điện trở nối tiếp 10k -> GPIO34 (không chia áp) ----
constexpr valve::FeedbackConfig FEEDBACK_CFG = {
    // Không có cầu phân áp: rTop = 0 nên tỉ số là 1. Điện trở nối tiếp 10k không làm sụt áp
    // đáng kể vì ADC gần như không lấy dòng. Nếu lắp cầu phân áp 33k/10k: đổi thành 33 và 10.
    0.0f,    // rTop (kOhm)
    10.0f,   // rBottom (kOhm)
    1.0f,    // vMin: điện áp FB tại pMin (V) - GIẢ ĐỊNH, kiểm tra datasheet
    5.0f,    // vMax: điện áp FB tại pMax (V) - GIẢ ĐỊNH, kiểm tra datasheet
    0.0f,    // pMin (kPa)
    600.0f,  // pMax (kPa) - GIÁ TRỊ TẠM, lấy theo nhãn van
};

constexpr uint32_t SAMPLE_INTERVAL_MS = 100;
constexpr int ADC_SAMPLES = 64;
constexpr uint32_t DAC_REFRESH_MS = 1000;
constexpr uint32_t WIFI_RETRY_MS = 15000;
