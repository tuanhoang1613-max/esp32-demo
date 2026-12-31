# ESP32 điều khiển van điều áp

Firmware cho ESP32 DevKit V1: kết nối hotspot WiFi, đặt áp suất van bằng 0-3.3V qua DAC MCP4725, đọc hồi tiếp
của van ở GPIO34 và quy đổi ra kPa. Có trang web điều khiển, theo dõi trực tiếp và lệnh qua Serial.

> **Đọc [docs/dau-day.md](docs/dau-day.md) trước khi cấp điện**, rồi làm theo
> [docs/van-hanh.md](docs/van-hanh.md). Bảng đấu dây ban đầu có vài điểm
> có thể làm hỏng mạch.

## Bắt đầu

Cài [PlatformIO](https://platformio.org/) (tiện ích VS Code hoặc `pip install platformio`), rồi:

```bash
cp include/secrets.example.h include/secrets.h   # điền tên và mật khẩu hotspot
pio run -t upload
pio device monitor
```

Cách nhanh nhất: nối điện thoại vào WiFi `VAN-ESP32` do ESP32 phát (mật khẩu `AP_PASSWORD` trong
`secrets.h`) rồi mở `http://192.168.4.1`; địa chỉ này không đổi.

Hoặc dùng hotspot: mở `http://van.local` (một số máy Android không hỗ trợ). Serial cũng in ra địa chỉ IP; mở địa chỉ đó trên thiết bị cùng hotspot. ESP32 chỉ bắt được WiFi
2.4 GHz (iPhone: bật "Tối đa hóa khả năng tương thích").

## Sử dụng

| Cách | Lệnh |
|---|---|
| Web | `http://<ip>/`: nhập áp an toàn → Start → đặt áp bằng thanh trượt, ô số hoặc nút −/+; đồ thị áp thực/áp đặt theo thời gian (tối đa 10 phút, tính từ lúc mở trang), tải CSV |
| Serial | `start 200` (áp an toàn kPa), số kPa để đặt áp, `stop`, `?` xem trạng thái |
| `GET /api/status` | trạng thái dạng JSON |
| `POST /api/start` | tham số form `max_kpa` |
| `POST /api/setpoint` | tham số form `kpa`, ví dụ `curl -d kpa=100 http://<ip>/api/setpoint` |
| `POST /api/stop` | ngõ ra về 0V |

## Hành vi cần biết

- Khi khởi động, DAC về 0V. Lần đầu, firmware ghi EEPROM của MCP4725 về 0, vì mặc định nhà máy
  là nửa thang và van sẽ tự tăng áp ngay khi có điện.
- **Mất WiFi: van giữ nguyên áp suất đang đặt.** Cần nút dừng khẩn hoặc van xả cơ khí riêng.
- Firmware từ chối mọi áp đặt vượt áp an toàn. Mức này chặn **lệnh đặt**, không phải van an toàn:
  áp hồi tiếp vượt ngưỡng chỉ hiện cảnh báo. Mức này chỉ đúng khi đã hiệu chuẩn.
- Đổi áp an toàn phải Stop trước; khởi động lại ESP32 phải nhập lại áp an toàn.
- Mất MCP4725: **nếu chỉ đứt dây I2C, DAC vẫn giữ điện áp cũ và van vẫn giữ áp**; phải khóa
  nguồn khí. Khi nối lại, firmware đưa DAC về 0V và phải Start lại.
- API không có mật khẩu: ai vào được hotspot hoặc WiFi `VAN-ESP32` đều điều khiển được van.

## Cấu trúc

| Đường dẫn | Nội dung |
|---|---|
| `include/config.h` | chân, hiệu chuẩn |
| `src/main.cpp` | WiFi, web, Serial, vòng lặp chính |
| `lib/ValveMath` | công thức quy đổi, không phụ thuộc phần cứng |
| `lib/Mcp4725` | driver DAC |
| `test/` | unit test chạy trên PC: `pio test -e native` |
