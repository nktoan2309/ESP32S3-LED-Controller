# 02 · Phần cứng

## Đọc theo đường dòng điện

Kit ESP32-S3 N16R8 có flash 16 MB và PSRAM 8 MB. Bản này không bật PSRAM. Dùng đường 3,3 V chung cho logic và hai IC. Kiểm tra hai hàng chân theo [GPIO và pinout](../hardware/GPIO.md), số lượng theo [BOM](../hardware/BOM.md).

![PNP và tải](../hardware/schematic.svg)
![Sơ đồ đấu dây](../hardware/wiring.svg)

**U1 cấp dòng**. Q HIGH → 470 Ω → LED đơn → GND. Khi chọn một thanh, dòng đi từ 3V3 qua E–C của PNP tới anode chung, qua thanh LED, qua 470 Ω tới Q LOW của U2. Vì thế mã 1 bật LED đơn còn mã 0 bật thanh. Chân /MR được giữ HIGH. Tụ 100 nF đặt sát từng IC cho dòng chuyển mạch cục bộ. Dùng chung GND, tránh dây hồi dài.

### Vì sao có BC557B?

Cực chung mang tổng dòng nhiều thanh. GPIO4 và GPIO5 chỉ cấp tín hiệu điều khiển base qua 1 kΩ. PNP cấp dòng từ phía 3V3. Kéo base xuống để mở, đưa HIGH để tắt. Điện trở 10 kΩ B–E đưa base về emitter khi chân MCU chưa lái. Tra đúng hình chiếu vỏ, ví dụ [onsemi BC557B](https://www.onsemi.com/pdf/datasheet/bc556b-d.pdf) có 1 C, 2 B, 3 E. Đối chiếu cả loại anode chung và chân COM với LED thực tế trước khi nối.

### Tính nhẩm dòng

Giả sử Vf đỏ 1,7 V, VCE khi dẫn 0,2 V, bỏ qua sụt áp ngõ ra IC. Ước tính mỗi LED đơn (3,3 − 1,7)/470 = 3,40 mA, cả tám khoảng 27,2 mA. Mỗi thanh khoảng (3,3 − 0,2 − 1,7)/470 = 2,98 mA, số 8 khoảng 20,85 mA tức thời. Điện trở nhánh LED đơn tiêu tán xấp xỉ I²R = 5,45 mW.

Với VBE = 0,75 V và GPIO LOW = 0,10 V, IB ≈ (3,3 − 0,75 − 0,10)/1.000 − 0,75/10.000 = 2,375 mA. IC/IB ≈ 8,8 có thể đưa transistor vào bão hòa. Trễ thoát bão hòa ảnh hưởng khoảng tối. Xem [đánh giá quét](04_Multiplexing.md). Đây là ước tính tải đỉnh. Cần đo VOH, VOL, dòng từng chân và tổng dòng, đối chiếu [TI SN74HC595](https://www.ti.com/lit/ds/symlink/sn74hc595.pdf) ở điều kiện phù hợp. Không dùng dòng giới hạn tuyệt đối làm dòng thiết kế.

### Mạch phím và Wokwi

Bốn phím thường hở nối qua hai nhóm tiếp điểm. Mỗi chân vào có 10 kΩ kéo lên. SW1 nhấn tạo điện áp lý tưởng 3,3 × 1/(10 + 1) = 0,30 V. Ba nút kia kéo trực tiếp xuống GND. Debounce do phần mềm xử lý.

| Điểm | Mạch thật | Mô hình logic Wokwi |
|---|---|---|
| START | Giữ RD1 1 kΩ | Dây song song nối tắt RD1 |
| T1/T2 | Giữ RB1/RB2 1 kΩ và kéo B–E | Dây song song qua hai RB, chip PNP đảo logic |
| Tụ | Hai tụ 100 nF tại nguồn IC | Chip c100n phục vụ sơ đồ, không kiểm chứng nhiễu nguồn |

**Trước cấp nguồn** Ngắt nguồn và USB trước khi đi dây. Kiểm tra chập giữa 3V3 và GND, thanh nguồn bị chia đoạn, chiều IC, LED và transistor. Kiểm tra đủ điện trở, tụ và COM độc lập. Không sao chép dây nối tắt của simulator lên board. Ngắt nguồn nếu có bất thường về dòng, nguồn hoặc nhiệt.

---

[Trang chính](../README.md)  ·  [← Tổng quan](01_Overview.md)  ·  [SPI và 74HC595 →](03_SPI_74HC595.md)
