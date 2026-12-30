# Đấu dây và kiểm tra trước khi cấp điện

## Phải xử lý trước khi cấp điện

1. **Không đưa 24V vào VIN của ESP32 hay VCC của MCP4725.** Trong bảng gốc, `24VDC`,
   `5V / VIN` và `VCC` nằm cùng một hàng. Nếu hiểu là nối chung thì 24V sẽ làm hỏng cả hai mạch.
   Datasheet DOIT DevKit V1 cho phép VIN tối đa 20V (khuyến nghị 7-12V).
   Nguồn 24V chỉ cấp cho van và module. ESP32 dùng USB; MCP4725 lấy nguồn từ chân 3V3 của ESP32.
2. **Không nối `AVO` của module với `OUT` của MCP4725.** Đó là hai ngõ ra; 10V từ AVO vượt giới
   hạn chân OUT của MCP4725 (VCC + 0.3V). Mỗi lúc chỉ một nguồn được nối vào ngõ vào của van.
3. **Kiểm tra lại dây đen và dây trắng.** Bảng gốc ghi đen = ngõ vào 0-10V, trắng = FB. Hướng dẫn
   CKD dòng EVR (SM-606132-A) ghi ngược lại: nâu = +24V, **đen = ngõ ra analog 1-5V**,
   xanh = 0V, **trắng = ngõ vào**. Chưa tìm được tài liệu nào của đúng mã EVR-2600, nên phải
   đối chiếu nhãn/datasheet của van. Không được suy ra từ màu dây.
4. **Đo điện áp FB trước khi cắm vào D34** (xem mục "Feedback" bên dưới). Chân ESP32 chỉ chịu
   khoảng 3.3V.
5. **Cấp MCP4725 bằng 3V3, không dùng VIN (5V).** Module có điện trở kéo SDA/SCL lên VCC; VCC = 5V
   sẽ đưa 5V vào chân ESP32. Ở 3.3V thì nối thẳng, không cần mạch chuyển mức.

## Sơ đồ nối dây

- **OUT** của MCP4725: ngõ **ra**, điều khiển van.
- **D34** của ESP32: ngõ **vào** ADC, đọc dây feedback (FB) của van.

ESP32 ↔ MCP4725 (vị trí chân khi cổng USB hướng xuống):

| MCP4725 | ESP32 | Vị trí trên ESP32 |
|---|---|---|
| VCC | 3V3 | cạnh phải, chân dưới cùng |
| GND | GND | cạnh phải, ngay trên 3V3 |
| SDA | D21 | cạnh phải, thứ 5 từ trên |
| SCL | D22 | cạnh phải, thứ 2 từ trên |

Van (ghi theo chức năng; xác định màu dây bằng datasheet):

| Van | Nối tới |
|---|---|
| +24V | Nguồn 24V + |
| GND | Nguồn 24V GND, ESP32 GND, MCP4725 GND (chung mass) |
| Ngõ vào điều khiển | MCP4725 OUT |
| Feedback (FB) | điện trở nối tiếp 10 kΩ → D34 (cạnh trái, thứ 4 từ trên) |

## Feedback

```
FB của van ──[ 10k ]──── D34
```

Không dùng cầu phân áp, vì điều khiển tối đa 3.3V trên thang 10V (33%) nên bình thường FB cũng thấp:

| Loại FB | FB khi điều khiển 3.3V | Nối không chia áp |
|---|---|---|
| 1-5V | 2.32V | được, nằm trong vùng ADC chính xác (0.15-2.45V) |
| 0-10V | 3.3V | **không nên**: ADC bão hòa ở khoảng 3.1V, cần cầu phân áp |

FB do mạch của van (nguồn 24V) tạo ra, nên vẫn có thể cao hơn khi van lỗi, kẹt, áp vọt hoặc đấu
nhầm dây. Điện trở 10k nối tiếp giới hạn dòng vào chân (khoảng 0.15 mA ở 5V, 0.65 mA ở 10V); nó giảm
rủi ro chứ không bảo vệ hoàn toàn. Trước khi cắm, đo FB ở áp thấp nhất và ở mức điều khiển
cao nhất định dùng: phải dưới 2.5V.

**Ngõ ra 0-3.3V:** MCP4725 xuất tối đa bằng VCC của nó. Van có ngõ vào 0-10V thì chỉ đạt khoảng
33% dải áp suất, loại 0-5V thì khoảng 66%. Firmware không nhận ngưỡng max cao hơn mức đó.

## Hiệu chuẩn (`include/config.h`)

1. Đo VCC thật của MCP4725, điền `vref`.
2. Điền dải áp suất và dải điện áp ngõ vào (`signalMin/Max`), FB (`vMin/vMax`) theo datasheet.
3. Không có cầu phân áp thì giữ `rTop` = 0. Nếu lắp cầu, điền giá trị đo được vào `rTop`, `rBottom`.
4. Chưa nối van: Start, đặt vài mức, đo OUT và so với "Điện áp DAC" trên web.
5. Nối van ở áp thấp, so áp suất với đồng hồ cơ ở ít nhất 3 điểm.
6. Khớp rồi mới đổi `CALIBRATED` thành `true`.
