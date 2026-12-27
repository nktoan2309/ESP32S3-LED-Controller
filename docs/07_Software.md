# 07 · Phần mềm và 9 hiệu ứng

## Ai quyết định trạng thái?

[control_worker](../main/main.c) trên CPU0 là nơi thay đổi app_t. Task nhận notification khi có cạnh phím, nhịp logic 10 ms hoặc lệnh. Đọc snapshot dưới khóa rồi chạy app_advance theo thời gian thực đã trôi trước khi xử lý lệnh. esp_timer đánh thức xử lý logic. GPTimer riêng điều khiển thời điểm chọn digit.

```mermaid
stateDiagram-v2
    [*] --> IDLE
    IDLE --> RUNNING: START
    RUNNING --> PAUSED: PAUSE
    PAUSED --> RUNNING: RESUME
    RUNNING --> IDLE: RESET
    PAUSED --> IDLE: RESET
    IDLE --> IDLE: RESET
```

BOOT và LOAD về IDLE. RESET đưa mode và speed về 1, tắt AUTO, bật display, giữ hai mức sáng, hủy lưu đang chờ, không xóa khóa. FACTORY_RESET khôi phục mặc định và xóa khóa. PAUSED giữ mask và pha. Thông báo mode, tốc độ, độ sáng hoặc AUTO có thể che PA trong 2 giây.

## WF09 · Một nút, nhiều cạnh

![WF9 · debounce](images/waveforms/09-debounce.svg)

| Mốc ví dụ | [Bộ lọc](../components/btl_button_core/button_core.c) |
|---|---|
| 10–20 ms | Cạnh dội cập nhật mốc mới |
| 50 ms | LOW đủ 30 ms, ghi nhận nhấn |
| 120–150 ms | Nhả ổn định, gửi đúng một SHORT |

[on_edge](../main/app_timer.c) lưu trạng thái down khi GPIO LOW và mốc ms. `btl_button_update` còn xét đoạn trước đến đúng thời điểm cạnh mới. Nếu chỉ xét mẫu định kỳ có thể mất đoạn LOW 31 ms nằm giữa hai lần xử lý. Bỏ debounce có thể làm một lần nhấn đổi nhiều mode.

## WF10 · Quyết định ngắn và dài

![WF10 · button press](images/waveforms/10-button-press.svg)

| Khoảng giữ từ cạnh nhấn cuối | Khi sinh lệnh |
|---|---|
| Dưới 30 ms | Chưa đủ ổn định |
| 400 ms | SHORT sau khi nhả ổn định, ví dụ mốc 430 ms |
| 1.999 ms | Vẫn SHORT dù xử lý sau mốc 2.000 |
| Từ 2.000 ms | LONG khi còn giữ hoặc khi xác nhận nhả nếu task chưa kịp xử lý |

`fired` ngăn phát thêm SHORT. [button_events](../main/button.c) chặn các phím khác đang giữ cùng RESET cho đến khi nhả. Xem [bảng phím](../README.md).

## WF11 · Chín quy luật và một bộ đếm

![WF11 · cycle counter](images/waveforms/11-cycle-counter.svg)

| Thời gian S1 | LED | Số vòng |
|---|---|---|
| 0 | L1 | 00 |
| 0,5 s | L2 | 00 |
| 3,5 s | L8 | 00 |
| 4 s | L1 | 01 |

Đọc mask hex theo L8…L1. Ví dụ 18 = 00011000 bật L4 và L5. Với **mỗi mode F1–F8**, một bước S1/S2/S3 dài 500/250/100 ms. Hết thời lượng của mẫu cuối và quay lại mẫu đầu mới cộng một. Thời gian vòng = số bước × thời gian bước. Bảng tính khi AUTO tắt và liên tục RUNNING.

| Mode | Quy luật | Chuỗi mask một vòng | Bước | Giây/vòng S1 / S2 / S3 |
|---|---|---|---:|---|
| F1 | Dịch từ L1 tới L8 | 01 02 04 08 10 20 40 80 | 8 | 4 / 2 / 0,8 |
| F2 | Dịch từ L8 tới L1 | 80 40 20 10 08 04 02 01 | 8 | 4 / 2 / 0,8 |
| F3 | Qua lại, không lặp hai đầu | 01 02 04 08 10 20 40 80 40 20 10 08 04 02 | 14 | 7 / 3,5 / 1,4 |
| F4 | Lấp đầy dần từ L1 | 01 03 07 0F 1F 3F 7F FF | 8 | 4 / 2 / 0,8 |
| F5 | Từ giữa mở ra hai đầu | 18 3C 7E FF | 4 | 2 / 1 / 0,4 |
| F6 | Từ hai đầu vào giữa | 81 C3 E7 FF | 4 | 2 / 1 / 0,4 |
| F7 | So le chẵn và lẻ | AA 55 | 2 | 1 / 0,5 / 0,2 |
| F8 | Đếm nhị phân tăng từng đơn vị | 00 01 02 … FD FE FF | 256 | 128 / 64 / 25,6 |
| F9 | Thở, sáng nhất → tối → sáng nhất | FF cố định, thay PWM | 1 đường bao | 4 / 2 / 1 |

F3 từ L8 quay về L2 rồi mới bắt đầu vòng tiếp ở L1. F8 phải qua hết FF rồi về 00. F9 không có bước dịch. [btl_breath](../components/btl_effect_core/include/btl_effect_core.h) dùng x là khoảng cách đến giữa chu kỳ đã chuẩn hóa, tính x²(3 − 2x) theo số nguyên. S1 đi từ đỉnh xuống đáy trong 2 s rồi trở lại đỉnh sau 2 s nữa. S2 và S3 có nửa vòng 1 s và 0,5 s. Đếm tại cuối mỗi đường bao.

[effect_advance](../main/effect_engine.c) giữ dư thời gian và cộng cả số vòng bị vượt khi task thức muộn, lấy modulo 100. Đổi speed co giãn phần dư theo tỷ lệ hai chu kỳ. START từ IDLE hoặc chuyển sang mode khác khởi tạo lại pha và số vòng. RESUME giữ pha. AUTO dùng 10 s chạy cho mỗi mode, tạm dừng không tích lũy. F8 vì thế không kịp hoàn thành một vòng trong AUTO. Khi tắt AUTO quay lại mode đã chọn thủ công.

## Lệnh và lưu cấu hình

- UART 115200 8N1. Thử `status`, `mode 3`, `speed 2`, `auto on`, `display off`, `display on`, `test 25`, `test-end`. Dùng `help` xem đầy đủ. UART task phân tích lệnh rồi gửi qua FIFO 16 ô có khóa. Khi đầy tăng drops. Reset loại lệnh cũ, ưu tiên factory reset.
- [storage](../main/storage.c) so cấu hình với bản lưu. Đợi khoảng 3 s sau lần thay đổi cuối trước khi ghi nếu còn dirty và không bấm reset. `save` ghi chủ động, `load` nạp lại. NVS lưu cấu hình phiên bản 2, không lưu pha hoặc bộ đếm. Bản trống hoặc sai định dạng dùng mặc định. Lỗi đọc được báo riêng.
- Khi render, task publish frame dưới khóa. Worker chụp cặp, dịch và báo ready bằng thao tác nguyên tử. ISR đọc ready, chốt khi hợp lệ rồi đánh thức worker cho lượt kế. Tách giao tiếp chậm ra khỏi ISR.

**Ôn bảo vệ** Vì sao giữ MODE không đổi thêm một mode khi nhả? Đổi tốc độ giữa pha có tăng số vòng không? Đối chiếu [bộ lọc](../components/btl_button_core/button_core.c) và [FSM](../main/app_fsm.c).

---

[Trang chính](../README.md)  ·  [← PWM và độ sáng](06_PWM.md)  ·  [Hướng dẫn đọc mã →](08_Source_Code_Guide.md)
