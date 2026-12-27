# Tra dây theo tín hiệu

Dùng tên GPIO in trên board, đối chiếu [board_config.h](../main/board_config.h). J1/J3 chỉ vị trí hàng chân của kit tham chiếu. Xác nhận chữ in trên đúng board trước khi cắm.

![Pinout tham chiếu](pinout.svg)

| GPIO | Tín hiệu | Đầu kia |
|---:|---|---|
| 11 | MOSI | DS U1 chân 14 |
| 12 | SCLK | SHCP chân 11 cả hai IC |
| 13 | LATCH | STCP chân 12 cả hai IC |
| 14 | /OE1 | U1 chân 13, 10 kΩ lên 3V3 |
| 15 | /OE2 | U2 chân 13, 10 kΩ lên 3V3 |
| 4 | LEFT | RB1 1 kΩ → B T1, C cấp D1 |
| 5 | RIGHT | RB2 1 kΩ → B T2, C cấp D2 |
| 8 | START | SW1 → RD1 1 kΩ → GND |
| 2 | MODE | SW2 → GND |
| 10 | SPEED | SW3 → GND |
| 18 | RESET | SW4 → GND, reset ứng dụng |

Mỗi phím có 10 kΩ lên 3V3. Mỗi transistor có 10 kΩ giữa B và E, E lên 3V3. Nối C tới cả chân 3 và 8 của riêng một digit. U1 chân 9 Q7′ → U2 chân 14. U2 chân 9 để hở. Mỗi IC chân 16 và 10 lên 3V3, chân 8 xuống GND, tụ 100 nF giữa 16 và 8.

| Q | Chân 595 | U1 → 470 Ω → anode LED | U2 → 470 Ω → cathode chung của thanh trên D1 và D2 |
|---|---:|---|---|
| Q0 | 15 | L1 | a · 7 |
| Q1 | 1 | L2 | b · 6 |
| Q2 | 2 | L3 | c · 4 |
| Q3 | 3 | L4 | d · 2 |
| Q4 | 4 | L5 | e · 1 |
| Q5 | 5 | L6 | f · 9 |
| Q6 | 6 | L7 | g · 10 |
| Q7 | 7 | L8 | Để hở, DP chân 5 không dùng |

Cathode L1…L8 về GND. Mỗi Q0…Q6 của U2 có một điện trở riêng trên đường đến hai cathode tương ứng. Hai COM tuyệt đối tách biệt. [Sơ đồ dây](wiring.svg) · [Linh kiện](BOM.md).
