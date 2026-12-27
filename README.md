# ESP32S3-LED-Controller

**Bài tập lớn Vi xử lý · HUST · V6B-DUAL-7SEG**

Bốn nút điều khiển tám LED chạy theo chín hiệu ứng. Hai LED 7 thanh đếm **số vòng hiệu ứng đã hoàn thành** từ 00 đến 99. Thử F1 ở S1, khi chấm sáng quay từ L8 về L1 sau 4 giây, bộ đếm chuyển từ 00 sang 01.

[Đọc nguyên lý](docs/01_Overview.md) · [Đấu dây](hardware/GPIO.md) · [Đọc mã](docs/08_Source_Code_Guide.md) · [Kiểm chứng](docs/09_Verification.md) · [Ôn bảo vệ](docs/10_Defense_QA.md)

![Toàn mạch V6B theo các nhánh đấu nối](hardware/wiring.svg)

## Hệ thống làm gì?

- Chạy, tạm dừng, tiếp tục, đổi tốc độ và tự chuyển hiệu ứng mỗi 10 giây chạy ở AUTO.
- Điều chỉnh sáng riêng hai nhóm tải, tắt hiển thị mà vẫn đếm, lưu cấu hình trong NVS.
- Điều khiển bằng phím hoặc lệnh UART. Có chế độ thử một cặp chữ số và đọc thống kê timer.

![Luồng dữ liệu và điều khiển](docs/images/architecture.svg)

| Khối | Cấu hình |
|---|---|
| ESP32-S3 N16R8 | 44 chân, hai USB Type-C, logic 3,3 V, CPU 240 MHz, flash 16 MB DIO 80 MHz, không sử dụng PSRAM |
| Hai 74HC595 | SPI2 Mode 0, 1 MHz, MSB trước, 16 bit. U1 cho LED đơn, U2 cho a–g |
| Hai 5161BS | Anode chung, mỗi COM do một BC557B điều khiển |
| Quét | GPTimer 1 MHz, slot 1 ms, mục tiêu blank 5 µs, danh định 500 Hz mỗi digit |
| Độ sáng | LEDC 2 kHz, 10 bit, /OE1 và /OE2 độc lập |
| UART | 115200 baud, 8N1 |

## Chạy nhanh

1. Cài Git và VS Code. Cài [ESP-IDF 6.1.1 và môi trường trên Windows](https://docs.espressif.com/projects/esp-idf/en/stable/esp32s3/get-started/windows-start-project.html) bằng ESP-IDF Installation Manager, chọn ESP32-S3. Mở terminal ESP-IDF đã kích hoạt. Sao chép URL HTTPS của repo sau khi nhóm đưa lên GitHub.
2. Trong PowerShell chạy từng dòng. Nếu dùng ZIP, giải nén rồi mở thư mục có cả `CMakeLists.txt` và `diagram.json`, bỏ qua hai dòng clone.

```powershell
$url = Read-Host "URL HTTPS của repository"
git clone $url ESP32S3-LED-Controller
Set-Location ESP32S3-LED-Controller
idf.py --version
idf.py build
```

3. Chọn **File → Open Folder** trong VS Code tại thư mục trên. Target đã đặt trong CMake, giữ `sdkconfig` đi kèm. Kiểm tra `build/flasher_args.json` và `build/v6b_dual.elf`.
4. Cài [Wokwi for VS Code](https://docs.wokwi.com/vscode/getting-started), kích hoạt quyền sử dụng theo hướng dẫn của extension. Mở Command Palette → **Wokwi: Start Simulator**. Khi boot xong, bấm và thả START, thử MODE, SPEED rồi RESET. Mô phỏng dùng bản vừa build. Khi dừng, kiểm tra `C_scan.vcd` ở gốc và lưu riêng nếu cần trước lần chạy tiếp.
5. Chỉ với board thật đã kiểm tra [nguồn và dây](docs/02_Hardware.md), dừng simulator và đóng chương trình giữ cổng. Dùng cổng USB–UART và thay giá trị nhập bằng cổng của board. **Lệnh flash ghi ảnh vừa build lên board**. Nếu cần đúng ảnh đã thử trước đây, dùng hướng dẫn riêng trong gói Firmware.

```powershell
$port = Read-Host "Cổng USB-UART của board"
idf.py -p $port -b 460800 flash
idf.py -p $port monitor
```

Monitor dùng 115200 theo cấu hình. Gõ `help`, `status`, `cycles` hoặc `scan-stats` rồi Enter. Thoát bằng Ctrl + ]. Không nhập mật khẩu, token hoặc dữ liệu cá nhân vào project. Nếu chưa có board, chỉ thực hiện đến bước 4.

## Bốn nút

| Nút | Nhấn ngắn rồi nhả | Giữ từ 2 giây |
|---|---|---|
| START · GPIO8 | IDLE → RUNNING → PAUSED → RUNNING | Bật/tắt hai chữ số |
| MODE · GPIO2 | F1 → … → F9 → F1 | Bật/tắt AUTO |
| SPEED · GPIO10 | S1 → S2 → S3 → S1 | Sáng **LED đơn** 20 → 40 → 60 → 80 → 100 → 20% |
| RESET · GPIO18 | Về IDLE, F1, S1, 00, giữ hai mức sáng | Khôi phục mặc định và xóa khóa cấu hình V6B |

Nhấn ổn định ≥30 ms. Giữ đủ lâu chỉ sinh một lệnh dài. MODE và SPEED hiện thông báo khoảng 2 giây. `PA` là tạm dừng, `AU` là bật tự động, `HI` là 100%. `20/40/60/80` là mức sáng trong lúc thông báo. `00` cũng có thể là 0% khi điều chỉnh bằng lệnh. Ngoài lúc báo, `00–99` là số vòng hoặc cặp đang thử. `S` giống 5 và `I` giống 1 trên bảy thanh. Dùng `display-brightness 60` để chỉnh riêng hai chữ số qua UART.

## Đọc theo mục tiêu

| Bài | Nội dung |
|---|---|
| 1 | [Tổng quan](docs/01_Overview.md) |
| 2 | [Phần cứng](docs/02_Hardware.md) |
| 3 | [SPI và 74HC595](docs/03_SPI_74HC595.md) |
| 4 | [Quét hai chữ số](docs/04_Multiplexing.md) |
| 5 | [GPTimer và ngắt](docs/05_Timer_Interrupt.md) |
| 6 | [PWM và độ sáng](docs/06_PWM.md) |
| 7 | [Phần mềm và 9 hiệu ứng](docs/07_Software.md) |
| 8 | [Hướng dẫn đọc mã](docs/08_Source_Code_Guide.md) |
| 9 | [Kiểm chứng](docs/09_Verification.md) |
| 10 | [Câu hỏi bảo vệ](docs/10_Defense_QA.md) |

Người mới đọc 01 → 02 → 03 → 04, sau đó đối chiếu bài 08 với mã. Khi ôn timing, đọc 05–07 rồi thử tự trả lời bài 10 và kiểm số liệu ở bài 09. Sau khi tải về, mở [demo.html](docs/demo.html) trực tiếp bằng trình duyệt để xem minh họa ngoại tuyến.

**Giản đồ nên xem** · [SPI 16 bit](docs/images/waveforms/01-spi-frame.svg) · [Quét 25](docs/images/waveforms/05-multiplexing.svg) · [Blanking](docs/images/waveforms/06-blanking.svg) · [GPTimer](docs/images/waveforms/07-gptimer.svg) · [Toàn hệ thống](docs/images/waveforms/12-system-timing.svg)

## Giới hạn kiểm chứng

Host đạt 79.828 kiểm tra và đối chiếu 18.599 mẫu ở 27 tổ hợp. Wokwi C cũ không chồng COM, nhưng 25.536/40.498 khoảng vượt 6 µs. Dải đề xuất 4–10 µs đạt riêng trên C, A còn ngoại lệ. Người vận hành thấy đèn hoạt động, hai số sáng đều. Chưa đo dòng hoặc timing vật lý. Cần tự chạy lại Wokwi sau khi clone. Xem [phương pháp và dữ liệu](docs/09_Verification.md).
