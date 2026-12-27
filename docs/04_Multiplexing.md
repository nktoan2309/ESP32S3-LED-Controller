# 04 · Quét hai chữ số

## WF05 · Chia một bus cho hai anode

Hai chữ số cần hai mẫu khác nhau. Nối chung các cathode cùng tên, cấp anode D1 qua T1 và D2 qua T2. GPIO4 hoặc GPIO5 LOW mở PNP tương ứng. Lặp đủ nhanh để mắt thường thấy cả hai số.

![WF5 · multiplexing](images/waveforms/05-multiplexing.svg)

| Mốc danh định | Chọn | Dữ liệu sau chốt |
|---|---|---|
| 0–5 µs | Tắt cả hai | A4 cho số 2 |
| 5–1.000 µs | Trái | Trong lúc hiện, dịch 92 01 |
| 1.000–1.005 µs | Tắt cả hai | Chốt 92 |
| 1.005–2.000 µs | Phải | Dịch A4 01 cho lần tới |

Một slot 1.000 µs gồm 5 µs mục tiêu tắt và 995 µs chọn. Hai slot tạo frame 2 ms. Mỗi digit được làm tươi 1/0,002 = 500 Hz, duty chọn 995/2.000 = 49,75%. [pair_word](../main/scan.h) chụp dữ liệu khi chuẩn bị bên trái và tái dùng lúc chuẩn bị bên phải, tránh ghép hai nửa khác thời điểm.

## WF06 · Khoảng tối ngăn sáng sai thanh như thế nào?

![WF6 · blanking](images/waveforms/06-blanking.svg)

| Giai đoạn | Hành động của [scanner.c](../main/scanner.c) |
|---|---|
| Preload | Worker hạ STCP và dịch SPI trong khi số cũ hiện. Chưa thay Q |
| Blank | ISR đưa cả GPIO4/5 HIGH bằng W1TS, kiểm ready |
| Latch | Lập alarm rồi nâng STCP nếu hợp lệ |
| Show | Ngắt tiếp theo dùng W1TC kéo một chân LOW nếu được phép |

Trong lần C dài nhất, COM cũ tắt tại 6.310.750,309 µs, chốt tại 6.310.753,376 và COM mới lên tại 6.310.759,530. Hiệu hai đoạn là 3,067 và 6,154 µs, tổng 9,221 µs. [Mẫu gốc rút gọn](../tests/waveform/examples.csv) giữ nguyên timestamp. SPI cần 16 µs nên được chuẩn bị trước pha tắt.

### Giới hạn của việc chấm đạt

Mục tiêu vẫn 5 µs. Trên C, 25.536 lần trượt dải cũ 4–6. Nếu dành tối đa 1% slot cho blank thì trần là 10 µs. Với slot và frame lý tưởng, dải đề xuất 4–10 cho active 990–996 µs và duty 49,5–49,8%. Từ 50% xuống 49,5% là giảm 0,5 điểm phần trăm, tức 1% tương đối. Khi đo phải dùng active thực chia frame thực.

Dải này được đề xuất sau khi đã xem dữ liệu. Mốc 4 là biên cũ, chưa có đo dòng chứng minh. Giữ cả active 995 ± 2 và duty 49,75 ± 0,15 điểm thì ở lịch lý tưởng chỉ còn giao 4–7 µs. A có một lần 20,046 µs khi /OE2 LOW và hai lần đổi bên dài khác. Không kết luận đạt toàn bộ.

**Câu hỏi bảo vệ** Có thể ghosting dù GPIO không chồng không? Có. Khi Q đã đổi mà dòng cũ còn do BJT bão hòa, số cũ có thể hiện nhầm vài thanh. Cần đo cả hai dòng cùng Q và LATCH. Dòng cũ phải tắt trước Q đầu tiên đổi, Q cuối phải ổn định trước dòng mới bật, với dự trữ vượt bất định đo.

---

[Trang chính](../README.md)  ·  [← SPI và 74HC595](03_SPI_74HC595.md)  ·  [GPTimer và ngắt →](05_Timer_Interrupt.md)
