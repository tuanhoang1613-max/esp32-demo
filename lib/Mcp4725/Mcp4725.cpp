#include "Mcp4725.h"

#include <Arduino.h>

bool Mcp4725::begin() {
  address_ = 0;
  for (uint8_t a = 0x60; a <= 0x67; ++a) {
    wire_.beginTransmission(a);
    if (wire_.endTransmission() == 0) {
      address_ = a;
      break;
    }
  }
  return address_ != 0 && write(0) && ensureEepromZero();
}

bool Mcp4725::write(uint16_t code) {
  if (address_ == 0) return false;
  if (code > 4095) code = 4095;
  // Fast mode: 0 0 PD1 PD0 D11..D8 | D7..D0 (không ghi EEPROM)
  wire_.beginTransmission(address_);
  wire_.write(static_cast<uint8_t>(code >> 8));
  wire_.write(static_cast<uint8_t>(code & 0xFF));
  return wire_.endTransmission() == 0;
}

bool Mcp4725::readRegisters(uint8_t (&data)[5]) {
  if (wire_.requestFrom(address_, static_cast<uint8_t>(5)) != 5) return false;
  for (uint8_t& b : data) b = static_cast<uint8_t>(wire_.read());
  return true;
}

// MCP4725 xuất giá trị EEPROM ngay khi có điện, trước khi ESP32 chạy. Mặc định nhà máy
// là nửa thang, đủ để van tự tăng áp. Chỉ ghi khi khác 0 để không hao EEPROM.
bool Mcp4725::ensureEepromZero() {
  uint8_t r[5];
  if (!readRegisters(r)) return false;
  // r[3] = x PD1 PD0 x D11..D8, r[4] = D7..D0
  if ((r[3] & 0x6F) == 0 && r[4] == 0) return true;

  wire_.beginTransmission(address_);
  wire_.write(static_cast<uint8_t>(0x60));  // ghi DAC + EEPROM
  wire_.write(static_cast<uint8_t>(0));
  wire_.write(static_cast<uint8_t>(0));
  if (wire_.endTransmission() != 0) return false;

  for (int i = 0; i < 10; ++i) {  // ghi EEPROM mất tối đa 50ms
    delay(10);
    if (readRegisters(r) && (r[0] & 0x80)) return (r[3] & 0x6F) == 0 && r[4] == 0;
  }
  return false;
}
