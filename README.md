# ESP32 điều khiển van điều áp

Firmware cho ESP32 DevKit V1: kết nối hotspot WiFi, xuất 0-5V qua DAC MCP4725 để điều khiển van, đọc hồi tiếp
của van ở GPIO34 và quy đổi ra kPa. Có trang web điều khiển, theo dõi trực tiếp và lệnh qua Serial.

> **Đọc [docs/dau-day.md](docs/dau-day.md) trước khi cấp điện.** Bảng đấu dây ban đầu có vài điểm
> có thể làm hỏng mạch. Dải áp suất và dải FB trong `include/config.h` hiện là giá trị tạm.

## Bắt đầu

Cài [PlatformIO](https://platformio.org/) (tiện ích VS Code hoặc `pip install platformio`), rồi:

```bash
cp include/secrets.example.h include/secrets.h   # điền tên và mật khẩu hotspot
pio run -t upload
pio device monitor
```

Serial in ra địa chỉ IP; mở địa chỉ đó trên thiết bị cùng hotspot. ESP32 chỉ bắt được WiFi
2.4 GHz (iPhone: bật "Tối đa hóa khả năng tương thích").

## Sử dụng

| Cách | Lệnh |
|---|---|
| Web | `http://<ip>/`: thanh trượt 0-5V, áp suất và điện áp GPIO34 cập nhật liên tục |
| Serial | gõ số vôn (vd `2.5`) để đặt ngõ ra DAC, gõ `?` để xem trạng thái |
| `GET /api/status` | trạng thái dạng JSON |
| `POST /api/setpoint` | tham số form `volts` (0-5), ví dụ `curl -d volts=2.5 http://<ip>/api/setpoint` |

## Hành vi cần biết

- Khi khởi động, DAC về 0V. Lần đầu, firmware ghi EEPROM của MCP4725 về 0, vì mặc định nhà máy
  là nửa thang và van sẽ tự tăng áp ngay khi có điện.
- **Mất WiFi: DAC giữ nguyên điện áp đang đặt.** Cần nút dừng khẩn hoặc van xả cơ khí riêng.
- Mất MCP4725: điểm đặt về 0V và phải đặt lại bằng tay.
- API không có mật khẩu: ai vào được hotspot đều điều khiển được van.

## Cấu trúc

| Đường dẫn | Nội dung |
|---|---|
| `include/config.h` | chân, hiệu chuẩn |
| `src/main.cpp` | WiFi, web, Serial, vòng lặp chính |
| `lib/ValveMath` | công thức quy đổi, không phụ thuộc phần cứng |
| `lib/Mcp4725` | driver DAC |
| `test/` | unit test chạy trên PC: `pio test -e native` |
