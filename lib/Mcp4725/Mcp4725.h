// Driver tối giản cho DAC 12-bit MCP4725 (I2C).
#pragma once

#include <Wire.h>
#include <stdint.h>

class Mcp4725 {
 public:
  explicit Mcp4725(TwoWire& wire) : wire_(wire) {}

  // Dò địa chỉ 0x60-0x67, đưa ngõ ra về 0 và bảo đảm giá trị khởi động trong EEPROM là 0.
  bool begin();
  bool write(uint16_t code);
  uint8_t address() const { return address_; }

 private:
  bool readRegisters(uint8_t (&data)[5]);
  bool ensureEepromZero();

  TwoWire& wire_;
  uint8_t address_ = 0;
};
