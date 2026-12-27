# 10 · Câu hỏi bảo vệ

## Kiến trúc

**1. Vì sao cần hai nhịp thời gian?**

Nhịp logic 10 ms giúp xử lý phím và hiệu ứng theo elapsed. GPTimer tạo hai hạn trong mỗi slot 1 ms để quét, ngay cả khi ứng dụng tạm dừng. [Xem WF12](images/waveforms/12-system-timing.svg)

**2. Vì sao dùng hai IC 74HC595?**

Một IC giữ tám LED, IC kia giữ bảy thanh. Chốt chung cập nhật cả hai mẫu và hai chân /OE cho phép chỉnh sáng riêng. [Xem WF1](images/waveforms/01-spi-frame.svg)

**3. Sao không dùng GPIO trực tiếp?**

Cách trực tiếp cần 17 đường cho tám LED, bảy thanh và hai chọn. V6B dùng 7 đường kể cả hai /OE và cần quản lý SPI cùng LATCH. [Xem WF12](images/waveforms/12-system-timing.svg)

## Phần cứng và GPIO

**4. Vì sao cần transistor?**

COM gánh tổng dòng nhiều thanh. PNP cấp dòng từ 3V3 trong khi GPIO điều khiển base qua trở hạn dòng.

**5. GPIO4 LOW có ý nghĩa gì?**

T1 mở để chọn trái. Nếu /OE2 đang HIGH hoặc không thanh nào được kéo LOW, chữ số vẫn tối. [Xem WF5](images/waveforms/05-multiplexing.svg)

**6. Vì sao U1 và U2 trái cực tính?**

U1 cấp dòng cho anode LED đơn. U2 kéo cathode xuống LOW để dẫn dòng từ anode chung. [Xem WF1](images/waveforms/01-spi-frame.svg)

**7. Có thể dùng một trở cho toàn digit không?**

Dòng qua từng thanh sẽ phụ thuộc số thanh sáng. Dùng bảy trở riêng giúp các thanh ít ảnh hưởng nhau hơn.

**8. Có bỏ RB như Wokwi được không?**

Không. Nối tắt là giải pháp mô hình logic. Trên board phải giữ RB1, RB2 và RD1, mỗi con 1 kΩ.

**9. Tụ sát chân IC để làm gì?**

Cấp dòng chuyển mạch cục bộ và giảm ảnh hưởng dây nguồn. Mô hình logic chưa xác nhận chất lượng nguồn.

## SPI và 74HC595

**10. Vì sao không cần đủ bốn dây SPI?**

Chỉ gửi dữ liệu nên bỏ MISO. Hai IC luôn dịch theo SHCP và chốt qua STCP riêng. [Xem WF2](images/waveforms/02-spi-mode0.svg)

**11. LATCH khác CS ở đâu?**

CS thường chọn thiết bị. Cạnh lên LATCH chép thanh ghi dịch sang thanh ghi ngõ ra. Giữ STCP thấp không ngăn SHCP dịch bit. [Xem WF4](images/waveforms/04-shift-latch.svg)

**12. Vì sao gửi U2 trước?**

Tám xung tiếp đẩy byte đầu từ U1 qua Q7′ sang U2. Byte sau cùng nằm tại U1. [Xem WF3](images/waveforms/03-daisy-chain.svg)

**13. Mode 0 đọc ở cạnh nào?**

Clock nghỉ LOW, cạnh lên lấy mẫu. DS phải đủ setup và hold quanh cạnh đó. [Xem WF2](images/waveforms/02-spi-mode0.svg)

**14. Tại sao truyền mất 16 µs?**

Ở 1 MHz mỗi chu kỳ dài 1 µs. Hai IC tám bit cần 16 chu kỳ, chưa tính phần mềm. [Xem WF1](images/waveforms/01-spi-frame.svg)

**15. Tại sao A401 hiện số 2 và L1?**

A4 có bit a, b, d, e, g bằng 0. Byte 01 đặt Q0 U1 HIGH. Phải chọn anode và cho phép /OE tương ứng. [Xem WF1](images/waveforms/01-spi-frame.svg)

## Multiplexing

**16. Vì sao không sáng hai số cùng lúc?**

Chung bus cathode nên cả hai sẽ nhận cùng mẫu. Chọn lần lượt cho phép dùng hai mẫu độc lập. [Xem WF5](images/waveforms/05-multiplexing.svg)

**17. Vì sao cần blanking?**

Cần thời gian bỏ chọn cũ và ổn định mẫu mới. Nếu thay Q lúc dòng cũ còn, thanh sai có thể sáng. [Xem WF6](images/waveforms/06-blanking.svg)

**18. Tại sao 500 Hz mỗi bên?**

Một vòng gồm hai lượt 1 ms. Cùng bên lặp lại sau 2 ms nên tần số là 500 Hz. [Xem WF5](images/waveforms/05-multiplexing.svg)

**19. 5 µs có phải tiêu chuẩn bắt buộc?**

Đây là lựa chọn năm tick, dùng 0,5% slot. Giới hạn thực cần đo dòng và độ ổn định Q. [Xem WF6](images/waveforms/06-blanking.svg)

**20. SPI lâu hơn blank thì có kịp không?**

Worker dịch trước trong khi storage giữ mẫu cũ. Trong khoảng tối chỉ cần chốt từ đã sẵn sàng và chuyển bên. [Xem WF12B](images/waveforms/12-system-timing-zoom.svg)

## GPTimer và interrupt

**21. Vì sao chọn Up Counter?**

Mốc tăng biểu diễn trực tiếp các deadline và khoảng đã trôi. Hai khoảng 5 và 995 tick dùng chung trục. [Xem WF7](images/waveforms/07-gptimer.svg)

**22. Prescaler 80 từ đâu?**

APB 80 MHz chia 80 cho 1 MHz. Không lấy tần số CPU 240 MHz để tính. [Xem WF7](images/waveforms/07-gptimer.svg)

**23. Vì sao dùng absolute deadline?**

Cộng vào hạn cũ tránh cộng thêm độ trễ xử lý sau mỗi lần ngắt. Vẫn có jitter tức thời. [Xem WF7](images/waveforms/07-gptimer.svg)

**24. Vì sao đặt 5 µs vẫn dao động?**

Cạnh GPIO xảy ra khi ISR ghi chân. Hiệu trễ hai cạnh làm thay đổi B. Dữ liệu chỉ định vị phần biến thiên lớn sau chốt. [Xem WF6](images/waveforms/06-blanking.svg)

**25. Tại sao không truyền SPI trong ISR?**

Truyền polling giữ CPU và có chi phí driver. Tách worker để ISR chỉ xử lý thời điểm, GPIO và thông báo. [Xem WF12B](images/waveforms/12-system-timing-zoom.svg)

**26. Nếu ISR trễ hay preload chưa xong?**

Có thể dời hạn bật khi vừa lỡ. Thiếu từ hoặc trễ nhiều thì giữ tắt và bỏ lượt, không chốt dở. [Xem WF7](images/waveforms/07-gptimer.svg)

## PWM

**27. PWM khác multiplexing thế nào?**

PWM giới hạn thời gian cho phép xuất dữ liệu. Quét quyết định digit nào nhận mẫu. Chúng có thể hoạt động đồng thời. [Xem WF8](images/waveforms/08-pwm.svg)

**28. Sao đặt 20% mà HIGH gần 80%?**

/OE tích cực LOW. Một chu kỳ 500 µs cho phép khoảng 100 µs LOW, còn lại khóa ngõ ra. [Xem WF8](images/waveforms/08-pwm.svg)

**29. Vì sao 100% không thấy xung?**

ledc_stop giữ chân LOW liên tục. Để đo chu kỳ hãy chọn mức trung gian. [Xem WF8](images/waveforms/08-pwm.svg)

## Nút nhấn, thuật toán và mã nguồn

**30. Khi nào có nhấn ngắn?**

Sau khi xác nhận nhả ổn định, nếu trước đó đã nhận nhấn và chưa phát LONG. [Xem WF9](images/waveforms/09-debounce.svg)

**31. Giữ 2 s có đổi mode hai lần không?**

Bộ lọc đặt fired sau LONG nên không phát SHORT khi thả. Giữ MODE đổi AUTO. [Xem WF10](images/waveforms/10-button-press.svg)

**32. Một vòng hiệu ứng được tính thế nào?**

F1–F8 hoàn tất chuỗi pha rồi quay đầu chuỗi. F9 hoàn tất một đường bao sáng. Bộ đếm lấy modulo 100. [Xem WF11](images/waveforms/11-cycle-counter.svg)

**33. Vì sao F8 AUTO có thể không tăng số?**

F8 nhanh nhất cần 256 × 100 ms = 25,6 s, trong khi AUTO đổi mode sau 10 s chạy.

**34. Điều gì tránh ghép hai chữ số từ hai frame?**

pair_word chụp pending lúc chuẩn bị trái và dùng lại cho phải. publish và worker chia sẻ frame qua khóa. [Xem WF12](images/waveforms/12-system-timing.svg)

**35. Vì sao không lưu NVS mỗi 10 ms?**

Chỉ lưu cấu hình thay đổi sau khoảng 3 s yên để giảm ghi flash. Không lưu từng bước hiệu ứng.

## Kiểm thử, giới hạn và mở rộng

**36. Kiểm thử 27 tổ hợp chứng minh gì?**

So thuật toán ở 9 mode × 3 tốc độ trên host. Không kiểm chứng timing ngắt thật hoặc tải điện. [Xem WF11](images/waveforms/11-cycle-counter.svg)

**37. Không chồng GPIO có chứng minh hết ghosting?**

Không. Đuôi dòng transistor có thể kéo dài sau cạnh chân. Cần đo đồng thời dòng hai nhánh và Q. [Xem WF6](images/waveforms/06-blanking.svg)

**38. Dải 4–10 µs có đạt không?**

Riêng C đạt. A có khoảng 20,046 µs khi /OE2 LOW và thêm hai lần đổi bên dài. Vẫn giữ FAIL cũ. Cần thử độc lập. [Xem WF6](images/waveforms/06-blanking.svg)

**39. Mở rộng lên bốn digit cần gì?**

Thêm hai công tắc anode và đường chọn, mở rộng frame và FSM quét. Slot 1 ms cho 250 Hz, duty gần 25%. Muốn giữ 500 Hz cần xét slot 0,5 ms, ngân sách ISR và dòng đỉnh. [Xem WF5](images/waveforms/05-multiplexing.svg)

**40. Nếu được đo tiếp, ưu tiên gì?**

Đồng bộ GPIO, LATCH, Q và hai dòng collector. Tìm thời gian dòng cũ tắt trước Q đổi, Q ổn định trước dòng mới, kể cả khi đổi tải. [Xem WF12B](images/waveforms/12-system-timing-zoom.svg)

---

[Trang chính](../README.md)  ·  [← Kiểm chứng](09_Verification.md)
