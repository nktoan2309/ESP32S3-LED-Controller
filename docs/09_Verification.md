# 09 · Kiểm chứng

## Kiểm tra lại bằng máy tính

Dùng Python ≥3.11 và GCC host hỗ trợ C17 (trên Windows có thể dùng MinGW-w64). Đứng ở gốc repo, build trước khi chạy static. Không dùng Python -O vì một số kiểm tra sử dụng assert.

```powershell
python -B tests/unit/run.py
python -B tests/unit/display.py
python -B tests/unit/regression.py
python -B tests/unit/analysis.py
python -B tests/unit/static.py
python -B tests/waveform/test_analyze.py
python -B tests/waveform/check_samples.py
```

| Test case | Expected | Actual | Evidence | Status |
|---|---|---|---|---|
| Logic host | Kiểm mode, phím, FSM, quét | 79.828 kiểm tra gồm 27 tổ hợp và 10.000 slot mô hình | [host.c](../tests/unit/host.c) | PASS |
| Regression | Trace 27 tổ hợp khớp mốc | 18.599 mẫu cùng SHA-256 | [regression.py](../tests/unit/regression.py) | PASS |
| Hiển thị | Mã đúng, START ngắn | 12 cặp và 3 lần bấm tổng hợp | [display.c](../tests/unit/display.c) | PASS |
| Bộ đọc VCD | Cạnh trùng, X/Z, biên | 6 kiểm tra giải mã và 12 kiểm tra timing | [analysis](../tests/unit/analysis.py), [timing](../tests/waveform/test_analyze.py) | PASS |
| Netlist và firmware sau build | C logic trực tiếp, 2 IC, 2 chip, ESP32-S3 | Kiểm cấu hình và các biến thể bằng script | [static.py](../tests/unit/static.py) | PASS |
| Wokwi mới | 4 phím phản hồi, hiển thị đúng | Chưa chạy tương tác sau clone | [Cách chạy](../README.md) | MANUAL TEST REQUIRED |
| SPI capture A | 1 µs mỗi chu kỳ | 749.925 khoảng trong burst đúng 1 µs, 49.999 burst đủ, một burst dở | [Bộ giải mã](../tests/waveform/measure.py), số liệu capture cũ | PASS riêng chu kỳ |
| SPI toàn giao thức | Mọi cửa sổ đúng thứ tự | Cờ chốt, biên và thứ tự còn tồn tại. Setup/hold chưa xác nhận | Capture A cũ | FAIL toàn file |
| C, logic chọn | Không chồng COM | 0 ns chồng, mỗi lần đổi có một chốt | [Mẫu cạnh](../tests/waveform/examples.csv) | PASS trong C |
| C, R0 | Mọi B trong 4–6 µs | 25.536/40.498 lần trượt | [Histogram](../tests/waveform/histogram_C.csv) | FAIL |
| C, R1 hồi cứu | B trong 4–10 µs | 0/40.498 lần trượt | [Kiểm lại](../tests/waveform/check_samples.py) | PASS riêng B |
| A, R1 | CTRL trong dải | 3/49.993 lần đổi bên trượt, thêm 1 lần L→L | [Mẫu A](../tests/waveform/examples.csv) | FAIL |
| PWM | 2 kHz ±1%, LOW ±1 điểm | C giữ /OE2 LOW trong các blank. Chưa có đủ chu kỳ mức trung gian cho cả hai kênh | [Hướng đo](06_PWM.md) | MANUAL TEST REQUIRED |
| Board đã lắp | Điều khiển và hiển thị | Người vận hành xác nhận phím phản hồi, 8 LED chạy, hai số đều, không thấy nháy hay bóng ma, chỉnh sáng LED đơn được | Quan sát trực tiếp đã báo, giới hạn ở các mục kể trên | PASS quan sát |
| Điện và timing board | Đo độ rộng, dòng và dự trữ | Chưa đo bằng dụng cụ | [Cần đo](04_Multiplexing.md) | NOT TESTED |

## Đọc dữ liệu đúng phạm vi

VCD lớn giữ ngoài repo. CSV ví dụ chỉ gồm một số chuyển đổi có thật, không phải chuỗi liên tục. Ô LATCH trống khi không có duy nhất một chốt hợp lệ. LL là lặp trái. Histogram lưu đủ phân bố độ rộng của C theo ns. Nguồn A SHA-256 `9c99d21643b6f86d464cf757528cfaacf0566fe3d312080934946f4f0c4758d5` và C `0c5ce6ef99eb0ee4544798d088bb788d168688dd975dbf5bc44401f0f0e2cf64`. Không dùng hai phiên để suy tương quan cùng thời điểm.

- C dài 40,948 s, bước 1 ns, 40.499 lượt. B min/trung bình/trung vị/max là 4,991 / 6,525 / 7,421 / 9,221 µs. Duty trung bình trái/phải 49,67366 / 49,67387%. Toàn file còn 21 slot ngoài 1.000 ± 2 µs, 10.361 active ngoài 995 ± 2 µs, 20 refresh ngoài 500 ± 1 Hz và 22 duty ngoài 49,75 ± 0,15 điểm. Tổng thể chưa đạt.
- A đo SPI và GPIO, thiếu COM. Lúc đầu hai chân cùng LOW 446,453 ms khi /OE2 HIGH. Hai slot dài khoảng 525 ms cần điều tra, file chạm 2 triệu mốc. Một lần L→R là 3,004 + 17,042 = 20,046 µs khi /OE2 LOW. Chưa quy nguyên nhân cho ISR hoặc reset.

## Lặp trên lần chạy mới

Profile C cài sẵn có D0…D7 lần lượt LEFT, RIGHT, LATCH, OE_SEG, OE_LED, COM_L, COM_R, START. Lint ngoại tuyến có cảnh báo thuộc tính channelNames và thông báo loại board chưa được mô tả đầy đủ trong CLI. Giữ cấu hình đã dùng. Sau khi dừng mô phỏng kiểm tên kênh và chạy với thư mục kết quả mới.

```powershell
python -B tests/waveform/analyze.py C_scan.vcd results/run01
```

Script đọc timescale, gộp timestamp, đánh dấu X/Z và gián đoạn. Xem summary.json, COM_transitions.csv, CTRL_events.csv, COM_frames.csv. Không lấy trung bình thay cho kiểm từng mẫu. Với file A tám kênh đúng profile, dùng `python -B tests/waveform/measure.py A --file A.vcd`. measure.py giữ tiêu chí cũ và có thể trả 1 nếu trượt, 2 nếu cần rà soát. C thiếu MOSI/SCLK. Không thể dùng C để kiểm lại SPI.

Lần kiểm chứng tới cần định trước cửa sổ ổn định, ghi riêng khởi động, chuyển mode, tải UART, ghi NVS và khoảng chủ ý tắt. Kiểm PWM mỗi mức ít nhất 10 chu kỳ. Trên board dùng đầu dò phù hợp, mass chỉ nối GND đã xác nhận. Không kẹp mass vào COM. Chưa có đo dòng thì giữ trạng thái chờ.

---

[Trang chính](../README.md)  ·  [← Hướng dẫn đọc mã](08_Source_Code_Guide.md)  ·  [Câu hỏi bảo vệ →](10_Defense_QA.md)
