# 08 · Hướng dẫn đọc mã

## Ba lượt đọc

1. Đọc kiểu dữ liệu, GPIO rồi xem `app_main` và `control_worker` để nhận diện nơi sở hữu trạng thái.
2. Đặt ngón tay vào đường START ở bảng dưới. Theo chiều từ phím qua FSM, hiệu ứng, screen và pack.
3. Tách nhánh tốc độ cao (scanner và scan) khỏi PWM, UART và NVS. Xem [WF12](01_Overview.md) rồi kiểm bằng [host.c](../tests/unit/host.c).

| Tệp | Chức năng và điểm đọc | Đầu vào | Đầu ra và nơi dùng |
|---|---|---|---|
| [app_types.h](../main/app_types.h) | Kiểu chung, app_t, command_t | settings_t, action_t | Hợp đồng dữ liệu của FSM |
| [board_config.h](../main/board_config.h) | Chân, tần số, BUTTON_PINS | Net thật | Hằng số cho timer, SPI, PWM |
| [main.c](../main/main.c) | app_main, control_worker, dispatch, render | Phím, lệnh, thời gian | app_t → frame và hai mức sáng |
| [app_timer.c](../main/app_timer.c) · [app_timer.h](../main/app_timer.h) | events_init, on_edge, on_beat, events_snapshot | GPIO, esp_timer | Mốc cạnh và notification cho control |
| [button.c](../main/button.c) · [button.h](../main/button.h) | button_events, update | Mảng cạnh và thời điểm | Lệnh phím, ưu tiên RESET |
| [app_fsm.c](../main/app_fsm.c) · [app_fsm.h](../main/app_fsm.h) | app_init, app_advance, app_command | Cấu hình, elapsed, command_t | Trạng thái và thông báo |
| [effect_engine.c](../main/effect_engine.c) · [effect_engine.h](../main/effect_engine.h) | effect_begin, effect_speed, effect_advance, effect_light | Mode, pha, số ms | Mask, số vòng và sáng LED |
| [screen.c](../main/screen.c) | screen, glyph | app_t | Text, mã trái/phải qua frame_t |
| [outputs.h](../main/outputs.h) | frame_t, pack, high_ticks | Frame, side hoặc phần nghìn | Hai byte SPI hoặc số tick HIGH |
| [scan.h](../main/scan.h) | pair_word, blank_edge, show_edge, skip_slot | Ready, trễ, cặp pending | Cặp giữ cố định, chân chọn, due |
| [scanner.c](../main/scanner.c) | scanner_start, publish, preload_worker, preload, alarm_cb | Frame và alarm | SPI2, GPIO chọn, LATCH |
| [led_pwm.c](../main/led_pwm.c) | pwm_init, pwm_write, level | Hai giá trị phần nghìn | LEDC trên GPIO14 và 15 |
| [console.c](../main/console.c) · [console.h](../main/console.h) | console_init, uart_worker, console_next | Byte UART, reset | Lệnh và bản tin trạng thái |
| [uart_cmd.c](../main/uart_cmd.c) · [uart_cmd.h](../main/uart_cmd.h) | parse_command, command_help | Chuỗi lệnh | command_t cho console |
| [command_queue.c](../main/command_queue.c) · [command_queue.h](../main/command_queue.h) | inbox_push, inbox_pop | Lệnh, inbox_t | FIFO và số lệnh bị bỏ |
| [storage.c](../main/storage.c) · [storage.h](../main/storage.h) | store_load, store_changed, store_due, store_save, store_factory | settings_t và now | Cờ dirty và thao tác lưu |
| [storage_nvs.c](../main/storage_nvs.c) | blob_read, blob_write | Bản ghi hoặc NULL | NVS và mã kết quả |
| [button_core.c](../components/btl_button_core/button_core.c) · [btl_button_core.h](../components/btl_button_core/include/btl_button_core.h) | btl_button_update, settle | Mức, mốc, trạng thái phím | BTL_NONE, BTL_SHORT, BTL_LONG |
| [btl_effect_core.h](../components/btl_effect_core/include/btl_effect_core.h) | btl_pattern, btl_breath | Mode, pha hoặc thời gian | Mask, hướng và độ sáng |

[CMake gốc](../CMakeLists.txt) chọn target và phiên bản. [CMake main](../main/CMakeLists.txt) liệt kê các .c và PRIV_REQUIRES. ESP-IDF phát hiện [component phím](../components/btl_button_core/CMakeLists.txt) và [component hiệu ứng](../components/btl_effect_core/CMakeLists.txt) dưới components. Các hàm inline nằm trong header vẫn được biên dịch ở nơi gọi.

## Từ app_main tới LED

`app_main` tạo task điều khiển. `app_init` đặt mặc định, `load_settings` đọc NVS. `scanner_start` thiết lập chân chọn, SPI, mẫu an toàn FF00, PWM, task preload và GPTimer. `render` gửi frame và sáng. `events_init` cài cạnh GPIO và nhịp logic. `console_init` cài UART. Sau đó task đợi notification.

### Ví dụ hoàn chỉnh với mặc định F1/S1

1. SW1 kéo GPIO8 LOW. `on_edge` ghi trạng thái và thời điểm, đánh thức task bằng xTaskNotifyFromISR. `events_snapshot` sao chép dữ liệu dưới khóa.
2. Sau khi nhấn đủ 30 ms và nhả ổn định trước ngưỡng giữ, `btl_button_update` trả BTL_SHORT. `button_events` tạo TOGGLE_RUN. Sự kiện phím đi thẳng tới dispatch, chỉ lệnh UART dùng inbox.
3. `app_command` đổi TOGGLE_RUN thành START khi IDLE. Chuyển RUNNING rồi `effect_begin` đưa phase và cycles về 0. `btl_pattern(1, 0, …)` tạo mask 01.
4. `screen` tạo hai mã C0 cho 00. `render` phát frame rồi đặt sáng. [main.c](../main/main.c) có hai thao tác tách biệt.

```c
publish(screen(&app, text));
pwm_write(effect_light(&app), app.cfg.display ? app.cfg.screen * 10u : 0);
```

5. `preload_worker` lấy pending, `pair_word` giữ nguyên mẫu cho hai bên. `pack` trong [outputs.h](../main/outputs.h) xác định chính xác thứ tự.

```c
tx[0] = f->glyph[side] | 0x80u;
tx[1] = f->mask;
```

6. `preload` hạ LATCH và gọi spi_device_polling_transmit. Hai byte C0 01 dịch xong, ready mới được công bố. `alarm_cb` tắt hai chân chọn bằng W1TS, kiểm `blank_edge` rồi chốt. ISR sau dùng `show_edge` và W1TC để bật một bên. Q0 U1 HIGH cấp dòng L1 khi /OE1 LOW. Q0…Q5 U2 LOW kéo dòng qua a–f khi /OE2 LOW và anode được chọn.
7. Sau 500 ms mask thành 02. Khi qua 8 bước, [effect_engine.c](../main/effect_engine.c) tính số vòng và pha mới.

```c
completed = position / cycle;
a->phase = position % cycle;
```

Đến 4 s, `position = 8`, `cycle = 8`, nên pha mới là 0 và màn hình đếm 01. Hãy thử suy ra hai từ tiếp theo. Kết quả trái C001 và phải F901. Frame có thể xuất hiện muộn tới lúc cặp kế được nhận, vì task và ISR chạy độc lập.

**Khi đọc lỗi** Nếu mode đổi mà đèn không sáng, kiểm state, mask và mức sáng trước. Sau đó xem `scan-stats`, ready, LATCH và /OE. Nếu sai chữ số nhưng L1 đúng, kiểm byte đầu cùng cực tính anode trước khi thay đổi thuật toán.

---

[Trang chính](../README.md)  ·  [← Phần mềm và 9 hiệu ứng](07_Software.md)  ·  [Kiểm chứng →](09_Verification.md)
