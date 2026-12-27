# 01 · Tổng quan

## Từ một chấm sáng đến một vòng

Bài toán có hai nhịp. Người xem cần nhận ra chuyển động mỗi 100–500 ms, trong khi từng chữ số phải được quét đủ nhanh để trông liên tục. Nếu chờ bằng vòng lặp trong hiệu ứng, thao tác phím và chuyển số đều có thể bị trễ. V6B tách xử lý lệnh, thời gian hiệu ứng và lịch quét.

![Kiến trúc](images/architecture.svg)

- Nút và UART gửi yêu cầu tới tác vụ điều khiển. FSM giữ trạng thái, cấu hình và mode thực thi. NVS chỉ lưu cấu hình.
- Effect Engine tính mask và đếm vòng. Màn hình ưu tiên ẩn, thử cặp, thông báo rồi trạng thái hoặc số vòng.
- SPI dịch dữ liệu kế tiếp khi số hiện tại còn sáng. Timer điều phối tắt, chốt và chọn. Hai kênh PWM quyết định khi nào đầu ra được phép lái tải.

| Phiên bản | Nền tảng | Phần hiển thị |
|---|---|---|
| V5 Original | Arduino | Một 595, một digit dùng GPIO riêng |
| V6A | ESP-IDF | Giữ mạch V5, cập nhật nhóm GPIO bằng ghi thanh ghi |
| V6B | ESP-IDF | Hai 595, hai digit quét qua PNP, hiển thị 00–99 |

## WF12 · Đọc cả hệ thống trên một trục

Lấy ví dụ hiển thị 25 với L1 sáng. Trạng thái `test 25` chỉ thay cặp glyph. Để thấy L1 ở pha đầu hãy chọn F1, S1 khi chạy. Trong hình giữ mask 01 và độ sáng 100% suốt một khung.

![WF12 · system timing](images/waveforms/12-system-timing.svg)

![WF12B · system timing zoom](images/waveforms/12-system-timing-zoom.svg)

| Counter µs | Sự kiện minh họa |
|---:|---|
| 1.000 / 1.005 | So khớp tắt rồi hiện trái. Đầu ra A4 và 01 |
| 1.977–1.993 | SPI dịch 92 rồi 01 cho số phải. U2 vẫn giữ A4 |
| 2.000 / 2.001 | IRQ tới, giả sử OFF muộn 1 µs |
| 2.002 / 2.003 | Lập alarm 2.005 rồi đưa LATCH lên, U2 thành 92 |
| 2.005 / 2.006 | IRQ tiếp theo, bật phải sau cùng độ trễ ví dụ |
| 2.977–2.993 | Dịch lại A4 01 cho lượt trái kế |

Đây là ví dụ bám thứ tự trong [preload_worker và alarm_cb](../main/scanner.c). Worker chạy khi được đánh thức và có thể dịch rất sớm trong lượt. Hình chủ ý đặt burst gần cuối để phóng to dễ đọc. Thời điểm 1.977 µs không phải deadline firmware. Dữ liệu đo được tách ở [bài 09](09_Verification.md).

**Tự kiểm** Vì sao L1 giữ sáng ở cả hai lượt? Hai từ đều có byte thấp 01, U1 chốt lại đúng mask. Thử lần theo [pack](../main/outputs.h) và [quá trình ghép cặp](08_Source_Code_Guide.md).

---

[Trang chính](../README.md)  ·  [Phần cứng →](02_Hardware.md)
