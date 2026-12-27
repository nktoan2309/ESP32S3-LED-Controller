# 05 · GPTimer và ngắt

## WF07 · Vì sao phần mềm không cần chờ bận 5 µs?

[scanner_start](../main/scanner.c) chọn GPTimer đếm lên, clock APB, resolution 1 MHz, ưu tiên ngắt 3, không auto-reload. APB danh định 80 MHz chia 80 cho một tick mỗi µs. CPU chạy 240 MHz, là miền clock khác. Counter chạy tự do, phần cứng so giá trị đang đếm với thanh ghi alarm. Khi bằng nhau, sự kiện compare match tạo yêu cầu ngắt. CPU vào ISR sau một khoảng latency.

![WF7 · gptimer](images/waveforms/07-gptimer.svg)

| Alarm lý tưởng µs | Nhánh [alarm_cb](../main/scanner.c) | Hạn kế |
|---:|---|---:|
| 1.000 | OFF, kiểm preload trái, lập alarm rồi chốt | 1.005 |
| 1.005 | Show trái, yêu cầu dịch phải | 2.000 |
| 2.000 | OFF, kiểm preload phải và chốt | 2.005 |
| 2.005 | Show phải, tăng số cặp quét | 3.000 |

## Lịch tuyệt đối và độ trễ

Trong [scan.h](../main/scan.h), `advance_us` cộng BLANK hoặc ON_TIME vào `due`. Gọi D là hạn trước và Δ là 5 hoặc 995. Với D mới = D + Δ, hạn vẫn theo lưới cũ. Nếu dùng now + Δ và luôn đọc now trễ 1 tick, sau ba lần hạn 2.005 thành 2.008. Up Counter giúp biểu diễn trực tiếp các mốc tăng và lấy hiệu thời gian trên cùng một trục.

Gọi eOFF, eON là sai lệch hai cạnh GPIO với hạn chuẩn. B = 5 + eON − eOFF (µs). Trễ giống nhau ở cả hai cạnh sẽ triệt tiêu. C có độ lệch chuẩn trước LATCH 0,002265 µs và sau LATCH 1,172765 µs. Hai cụm quanh 5 và 7,42 µs chưa xác định nguyên nhân. VCD thiếu mốc compare, vào/ra ISR và ready. Không thể gán từng cụm cho Wokwi hay CPU.

Jitter = slot thực − 1.000 µs. C từ −16,633 đến +15,734 µs. Độ trôi đầu–cuối trung bình khoảng +0,000030 µs/lượt. Sai số từng lượt có thể lớn dù trung bình nhỏ.

## Nếu trễ hoặc thiếu dữ liệu

- ISR ghi tắt hai chân trước khi xét dữ liệu. `blank_edge` thiếu ready hoặc trễ từ 1.000 − 32 = 968 µs thì bỏ lượt qua `skip_slot`. Không chốt từ dịch dở.
- Nếu tại lần đọc sau OFF hạn bật đã qua, tăng late và missed, đặt alarm tạm từ off + 5, vẫn giữ lưới hạn OFF. Nếu tới `show_edge` trễ ≥995 − 32 = 963 µs thì không bật muộn. Lỗi đặt alarm buộc tắt và có thể dừng quét.
- Bộ đếm 54 bit quay vòng sau 2⁵⁴ µs, xấp xỉ 571 năm. `COUNTER_MASK` giữ 54 bit, `age_us` lấy hiệu modulo, `wrap_bridge` nhận diện hạn ở phía sau điểm tràn. Kiểm thử bằng giá trị giả lập sát biên.
- `scan-stats` là số đo nội bộ sau thao tác ghi chân. Cần đầu dò để kiểm tra cạnh điện thật.

**Ôn nhanh** Vì sao không gọi SPI blocking trong ISR? Riêng thời gian dây đã 16 µs, chưa tính thời gian driver, làm chậm lần phục vụ kế tiếp. Đọc thêm [GPTimer ESP-IDF](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/api-reference/peripherals/gptimer.html).

---

[Trang chính](../README.md)  ·  [← Quét hai chữ số](04_Multiplexing.md)  ·  [PWM và độ sáng →](06_PWM.md)
