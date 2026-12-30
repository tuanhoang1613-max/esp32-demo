# Hướng dẫn vận hành

Làm theo thứ tự. Bước sau chỉ an toàn khi bước trước đã đạt.

## A. Lần đầu: kiểm tra khi CHƯA nối van và 24V

1. Xác định chức năng 4 dây của van theo nhãn/datasheet, đặc biệt dây đen và trắng
   (xem [dau-day.md](dau-day.md)). Ghi lại dải áp suất, dải điện áp ngõ vào và dải FB.
2. Điền các giá trị đó vào `include/config.h`; điền hotspot vào `include/secrets.h`.
3. Nối ESP32 với MCP4725 theo [dau-day.md](dau-day.md), VCC lấy từ **3V3**. Chưa nối OUT và D34.
4. Cắm USB, nạp code và mở Serial:
   ```bash
   pio run -t upload
   ```
   ```bash
   pio device monitor
   ```
   Nếu nạp bị kẹt ở "Connecting...", giữ nút BOOT trên board.
5. Serial phải báo `MCP4725 tai 0x6...`. Nếu báo lỗi, kiểm tra SDA/SCL, GND, nguồn của MCP4725.
6. Bật hotspot 2.4 GHz trên điện thoại, nối laptop vào cùng hotspot. Serial in `WiFi OK, mo http://...`;
   mở địa chỉ đó trên laptop. Nếu không mở được dù Serial báo OK, có thể điện thoại chặn các thiết bị
   nhìn thấy nhau: thử điện thoại khác.
7. Đo VCC của MCP4725, điền vào `vref`, nạp lại.
8. Đo OUT-GND: lúc chưa Start phải ~0V. Nhập ngưỡng max, Start, đặt vài mức; OUT phải khớp
   "Điện áp DAC" trên web. Bấm STOP, OUT phải về ~0V.
   (Web báo mất hồi tiếp ở bước này là đúng, vì chưa nối FB.)
9. Rút USB rồi cắm lại, đo OUT ngay khi có điện: phải ~0V.
10. Thử ADC (chỉ khi VCC là 3.3V): nối tạm OUT → D34, đặt 100 kPa. "Điện áp GPIO34" phải xấp xỉ
    "Điện áp DAC". Bỏ qua số kPa hồi tiếp và cảnh báo vượt ngưỡng. **Tháo dây này trước khi nối van.**

## B. Lần đầu: nối van

1. Ngắt hết nguồn. **Khóa khí.** Nối chung GND, nối OUT vào ngõ vào van, để hở dây FB
   (chưa cắm vào D34).
2. Đo điện trở: +24V không được thông với VIN, VCC, GPIO34 hay OUT.
3. Cấp USB trước, rồi cấp 24V.
4. Mở khí. Đo FB so với GND lúc chưa Start, rồi Start và tăng dần tới mức cao nhất định dùng:
   FB phải luôn dưới 2.5V. Đạt thì STOP, tắt nguồn, nối FB qua điện trở 10k vào D34, bật lại.
5. Đặt ngưỡng max thấp, Start, tăng từng nấc nhỏ và so web với đồng hồ cơ.
6. Lấy ít nhất 3 điểm. Nếu lệch, sửa dải trong `config.h`. Khớp thì đổi `CALIBRATED` thành `true`.

## C. Vận hành hằng ngày

| Bước | Thao tác |
|---|---|
| 1 | Bật hotspot, cấp USB cho ESP32, rồi cấp 24V |
| 2 | Mở trang web, kiểm tra không có cảnh báo màu đỏ |
| 3 | Mở nguồn khí |
| 4 | Nhập ngưỡng áp max → **Start** (áp đặt bắt đầu từ mức thấp nhất) |
| 5 | Chỉnh áp bằng thanh trượt, ô số + Đặt, hoặc nút −10 / −1 / +1 / +10 |
| 6 | Xong việc: **STOP**, chờ áp hồi tiếp về mức thấp nhất |
| 7 | Khóa khí, tắt 24V, rồi rút USB |

Muốn đổi ngưỡng max: STOP → nhập ngưỡng mới → Start.

## D. Sự cố

| Hiện tượng | Xử lý |
|---|---|
| Web báo "Mất kết nối tới ESP32" | Van **vẫn giữ áp**. Gõ `stop` qua Serial hoặc khóa khí. ESP32 tự kết nối lại |
| "Không giao tiếp được với MCP4725" | Van có thể còn giữ áp: **khóa khí trước**, rồi kiểm tra dây I2C |
| "Mất tín hiệu hồi tiếp" | STOP, kiểm tra dây FB, điện trở 10k, nguồn 24V của van |
| Áp hồi tiếp vượt ngưỡng max | STOP. Firmware không tự ngắt trong trường hợp này |
| Áp thực chỉ bằng một nửa áp đặt | Kiểm tra dải ngõ vào van (`signalMax`) |

Phần mềm không thay thế van an toàn cơ khí và nút ngắt khí bằng tay.
