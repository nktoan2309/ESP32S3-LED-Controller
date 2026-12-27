# Danh mục lắp một bộ V6B

| Linh kiện | Số lượng | Vị trí và lý do |
|---|---:|---|
| ESP32-S3 N16R8 | 1 | Kit 44 chân, 2 cổng USB Type-C, logic 3,3 V |
| 74HC595 DIP-16 | 2 | U1 phát mask, U2 kéo cathode |
| LED đơn | 8 | L1…L8 |
| 5161BS anode chung | 2 | D1 trái, D2 phải, không dùng DP |
| BC557B PNP | 2 | T1, T2 đóng cắt phía nguồn |
| Nút nhấn thường hở | 4 | SW1…SW4 |
| 470 Ω | 15 | 8 nhánh L1…L8 và 7 nhánh bus a–g |
| 1 kΩ | 3 | RD1 dưới SW1, RB1 và RB2 hạn dòng base |
| 10 kΩ | 8 | 4 pull-up phím, 2 pull-up /OE, 2 kéo base về emitter |
| Tụ gốm 100 nF | 2 | Sát chân nguồn từng IC |
| Breadboard và dây | 3 bảng và dây đủ dùng | Kiểm tra chỗ ngắt thanh nguồn |

[Đấu chân](GPIO.md) · [Tính dòng và kiểm tra nguồn](../docs/02_Hardware.md). Giữ đủ RD1 và hai RB khi lắp thật.
