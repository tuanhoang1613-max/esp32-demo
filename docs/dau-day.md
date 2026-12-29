# Đấu dây và kiểm tra trước khi cấp điện

## Phải xử lý trước khi cấp điện

1. **Không đưa 24V vào VIN của ESP32 hay VCC của MCP4725.** Trong bảng gốc, `24VDC`,
   `5V / VIN` và `VCC` nằm cùng một hàng. Nếu hiểu là nối chung thì 24V sẽ làm hỏng cả hai mạch.
   Datasheet DOIT DevKit V1 cho phép VIN tối đa 20V (khuyến nghị 7-12V).
   Nguồn 24V chỉ cấp cho van và module; ESP32 dùng USB. Chân VIN chỉ có khoảng 5V để cấp cho
   MCP4725 khi board chạy bằng USB. Nếu cấp 7-12V vào VIN thì **không** được lấy VIN nuôi MCP4725
   (tối đa 5.5V), phải có nguồn 5V riêng.
2. **Không nối `AVO` của module với `VOUT` của MCP4725.** Đó là hai ngõ ra; 10V từ AVO vượt giới
   hạn chân VOUT của MCP4725 (VCC + 0.3V). Mỗi lúc chỉ một nguồn được nối vào ngõ vào của van.
3. **Kiểm tra lại dây đen và dây trắng.** Bảng gốc ghi đen = ngõ vào 0-10V, trắng = FB. Hướng dẫn
   CKD dòng EVR (SM-606132-A) ghi ngược lại: nâu = +24V, **đen = ngõ ra analog 1-5V**,
   xanh = 0V, **trắng = ngõ vào**. Chưa tìm được tài liệu nào của đúng mã EVR-2600, nên phải
   đối chiếu nhãn/datasheet của van. Không được suy ra từ màu dây.
4. **Không nối thẳng FB vào GPIO34.** Chân ESP32 chỉ chịu khoảng 3.3V. Phải có cầu phân áp.
5. **I2C ở 5V.** Khi MCP4725 dùng VCC = 5V, điện trở kéo lên trên module thường kéo SDA/SCL lên 5V,
   trong khi ESP32 không chịu được 5V. Dùng mạch chuyển mức 3.3V↔5V.
   (Cấp MCP4725 bằng 3.3V cũng tránh được, nhưng khi đó ngõ ra chỉ còn 0-3.3V.)

## Sơ đồ đề xuất

Tên dây van ghi theo chức năng; xác định màu bằng datasheet.

| Từ | Đến |
|---|---|
| Nguồn 24V + | Van: +24V |
| Nguồn 24V GND | Van: GND, ESP32 GND, MCP4725 GND (chung mass) |
| ESP32 VIN (ESP32 cấp nguồn qua USB) | MCP4725 VCC, phía 5V của mạch chuyển mức |
| ESP32 GPIO21 / GPIO22 | Mạch chuyển mức → SDA / SCL |
| MCP4725 VOUT (0-5V) | Van: ngõ vào điều khiển |
| Van: FB | 33 kΩ → GPIO34; từ GPIO34 có 10 kΩ và 100 nF xuống GND |

**Cầu phân áp 33k/10k** chia 4.3 lần: 5V → 1.16V, 10V → 2.33V, nên an toàn cho cả FB 1-5V
lẫn 0-10V. ADC của ESP32 kém chính xác khi chân dưới khoảng 0.15V (FB dưới khoảng 0.65V).

**Ngõ ra 0-5V:** MCP4725 xuất tối đa bằng VCC của nó. Nếu ngõ vào van là loại 0-10V như trong
bảng gốc thì 5V chỉ ứng với khoảng 50% dải áp suất, và firmware không nhận ngưỡng max cao hơn mức đó.

## Hiệu chuẩn (`include/config.h`)

1. Đo VCC thật của MCP4725, điền `vref`.
2. Điền dải áp suất và dải điện áp ngõ vào (`signalMin/Max`), FB (`vMin/vMax`) theo datasheet.
3. Điền giá trị điện trở đo được vào `rTop`, `rBottom`.
4. Chưa nối van: Start, đặt vài mức, đo VOUT và so với "Điện áp DAC" trên web.
5. Nối van ở áp thấp, so áp suất với đồng hồ cơ ở ít nhất 3 điểm.
6. Khớp rồi mới đổi `CALIBRATED` thành `true`.
