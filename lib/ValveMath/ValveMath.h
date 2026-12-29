// Quy đổi điện áp -> mã DAC và điện áp hồi tiếp -> áp suất. Không phụ thuộc Arduino để test được trên PC.
#pragma once

#include <math.h>
#include <stdint.h>
#include <stdlib.h>

namespace valve {

constexpr uint16_t DAC_MAX = 4095;
constexpr float DAC_STEPS = 4096.0f;  // MCP4725: Vout = VCC * code / 4096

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

// Điện áp lớn nhất đặt được: DAC không thể vượt VCC của chính nó.
inline float maxOutput(float vref, float limit) { return vref < limit ? vref : limit; }

// Trả về false (không đổi code) nếu điện áp nằm ngoài 0..maxOutput.
// Mã lớn nhất là 4095 nên "5V" thực tế là VCC * 4095/4096.
inline bool voltsToCode(float volts, float vref, float limit, uint16_t& code) {
  if (!isfinite(volts) || volts < 0.0f || volts > maxOutput(vref, limit)) return false;
  const long raw = lroundf(volts / vref * DAC_STEPS);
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
// Ngưỡng 80% nằm trên mức ~0.6V mà ADC ESP32 vẫn báo khi chân thực tế là 0V
// (offset ~142mV sau cầu phân áp 33k/10k).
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
