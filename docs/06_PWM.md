# 06 · PWM và độ sáng

## WF08 · Chân LOW mới cho phép phát sáng

PWM thay đổi tỷ lệ bật trong một chu kỳ. Hai chân /OE của 595 tích cực LOW. Khi HIGH ngõ ra ở trở kháng cao, thanh ghi vẫn nhớ dữ liệu. [pwm_init](../main/led_pwm.c) dùng LEDC low-speed timer 0, APB, 2 kHz và 10 bit. Kênh 0 → GPIO14 U1, kênh 1 → GPIO15 U2. Chung tần số, đặt duty độc lập.

![WF8 · pwm](images/waveforms/08-pwm.svg)

T = 1/2.000 s = 500 µs. [high_ticks](../main/outputs.h) nhận p phần nghìn. Số tick cho phép gần nhất là floor((p × 1.024 + 500)/1.000). Phần HIGH bằng phần còn lại. Một tick PWM bằng 500/1.024 ≈ 0,4883 µs.

| Mức | LOW lý tưởng µs | HIGH lý tưởng µs | Tick LOW / HIGH |
|---:|---:|---:|---|
| 0% | 0 | 500 | 0 / 1024 |
| 20% | 100 | 400 | 205 / 819 |
| 40% | 200 | 300 | 410 / 614 |
| 60% | 300 | 200 | 614 / 410 |
| 80% | 400 | 100 | 819 / 205 |
| 100% | 500 | 0 | 1024 / 0 |

`level` dùng ledc_stop để giữ HIGH ở 0% và LOW ở 100%. Khi thay đổi ở giữa, ghi duty rồi update. Vì vậy không thấy xung ở 100% là bình thường.

**Nút và UART** Giữ SPEED đổi độ sáng LED đơn qua năm mức khác 0. `brightness 0` tắt nhóm này. Giữ START bật/tắt hiển thị. Đặt riêng độ sáng 7 thanh bằng `display-brightness 40` qua UART. F9 còn điều biến độ sáng nhóm LED theo đường bao.

**Khi quét** Ở hàng dưới, chọn trái từ 5 đến 1.000 µs, Q cần LOW. /OE2 cho phép trong 200–500 và 700–1.000 µs. Tổng lý tưởng 600 µs trong frame 2.000 µs cho thanh này. Nếu đổi pha, phải lấy giao ba điều kiện. Không thể luôn nhân duty một cách chính xác. Độ sáng cảm nhận còn phụ thuộc dòng và mắt người.

**Ôn nhanh** Vì sao thay /OE1 không đổi tần số chọn số? LEDC chỉ thay cửa sổ cho phép ngõ ra U1. GPTimer vẫn quyết định nhịp chọn.

---

[Trang chính](../README.md)  ·  [← GPTimer và ngắt](05_Timer_Interrupt.md)  ·  [Phần mềm và 9 hiệu ứng →](07_Software.md)
