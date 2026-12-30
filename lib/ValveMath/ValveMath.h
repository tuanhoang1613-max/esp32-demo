// Quy đổi áp suất -> điện áp -> mã DAC và điện áp hồi tiếp -> áp suất. Không phụ thuộc Arduino để test được trên PC.
#pragma once

#include <math.h>
#include <stdint.h>
#include <stdlib.h>

namespace valve {

constexpr uint16_t DAC_MAX = 4095;
constexpr float DAC_STEPS = 4096.0f;  // MCP4725: Vout = VCC * code / 4096

struct OutputConfig {
  float vref;       // VCC của MCP4725 (V)
  float limit;      // V
  float signalMin;  // V
  float signalMax;  // V
  float pMin;       // kPa
  float pMax;       // kPa
};

struct FeedbackConfig {
  float rTop;     // kOhm
  float rBottom;  // kOhm
  float vMin;     // V
  float vMax;     // V
  float pMin;     // kPa
  float pMax;     // kPa
};

inline float mapLinear(float x, float x0, float x1, float y0, float y1) {
  return y0 + (x - x0) * (y1 - y0) / (x1 - x0);
}

// Điện áp ngõ ra ứng với một mã DAC.
inline float codeToVolts(uint16_t code, float vref) { return vref * code / DAC_STEPS; }

// Áp suất lớn nhất đặt được với điện áp DAC hiện có (không vượt pMax của van).
inline float reachablePressure(const OutputConfig& c) {
  const float volts = c.vref < c.limit ? c.vref : c.limit;
  const float p = mapLinear(volts, c.signalMin, c.signalMax, c.pMin, c.pMax);
  return p < c.pMax ? p : c.pMax;
}

// Ngưỡng max người dùng nhập có hợp lệ không.
inline bool validMaxPressure(float kpa, const OutputConfig& c) {
  return isfinite(kpa) && kpa > c.pMin && kpa <= reachablePressure(c);
}

// Trả về false (không đổi code) nếu áp suất nằm ngoài pMin..maxKpa hoặc khả năng phần cứng.
// Mã lớn nhất là 4095 nên mức cao nhất thực tế là VCC * 4095/4096.
inline bool pressureToCode(float kpa, float maxKpa, const OutputConfig& c, uint16_t& code) {
  if (!isfinite(kpa) || kpa < c.pMin || kpa > maxKpa || kpa > reachablePressure(c)) {
    return false;
  }
  const float volts = mapLinear(kpa, c.pMin, c.pMax, c.signalMin, c.signalMax);
  const long raw = lroundf(volts / c.vref * DAC_STEPS);
  code = static_cast<uint16_t>(raw > DAC_MAX ? DAC_MAX : raw);
  return true;
}

// Điện áp thật trên dây FB, tính ngược từ điện áp sau cầu phân áp.
inline float pinToFeedback(float pinVolts, const FeedbackConfig& c) {
  return pinVolts * (c.rTop + c.rBottom) / c.rBottom;
}

inline float feedbackToPressure(float fbVolts, const FeedbackConfig& c) {
  return mapLinear(fbVolts, c.vMin, c.vMax, c.pMin, c.pMax);
}

// Dải có "live zero" (vd 1-5V): điện áp thấp hẳn dưới vMin nghĩa là đứt dây/mất nguồn.
// Dải bắt đầu từ 0V không phân biệt được đứt dây với áp suất 0.
// Ngưỡng 80% nằm trên mức ADC ESP32 vẫn báo khi chân thực tế là 0V: ~0.14V nếu nối
// không chia áp, ~0.6V nếu qua cầu phân áp 33k/10k.
inline bool feedbackOk(float fbVolts, const FeedbackConfig& c) {
  return c.vMin < 1.0f || fbVolts >= 0.8f * c.vMin;
}

// Phân tích số thực, từ chối chuỗi rỗng, ký tự thừa, nan, inf.
inline bool parseNumber(const char* text, float& value) {
  char* end = nullptr;
  const float v = strtof(text, &end);
  if (end == text || *end != '\0' || !isfinite(v)) return false;
  value = v;
  return true;
}

}  // namespace valve
