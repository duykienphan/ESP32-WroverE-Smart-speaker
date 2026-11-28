# Smart Speaker - Schematic Review (lần 3)

Ngày: 28/11/2026. Phạm vi: toàn bộ schematic `Smart_Speaker_0312` (6 sheet: root, POWER, USB_TO_UART, MCU, MICRO_SD_CARD, AUDIO), bản chưa commit trên nhánh `fix/schematic-review-round2`. Không bao gồm PCB layout.

## 1. Kết luận

**Chưa sẵn sàng để cập nhật PCB / đặt mạch.** Còn 4 lỗi chặn (blocker) làm ESP32 không khởi động đúng hoặc thẻ SD không hoạt động; 3 trong số đó đã được nêu trong review 26/11 và chưa sửa.

| Mục | Vấn đề | Mức độ | Trạng thái |
|---|---|---|---|
| B1 | Q8 (P-MOS, S = GND) ghim IO2/DAT0 ~0,6 V, kéo IO0 qua D10 | Blocker | Còn mở (mục 09 cũ) |
| B2 | IO12 bị kéo lên qua R109 khi boot (sai điện áp flash) | Blocker | Còn mở (mục 08 cũ) |
| B3 | Q7 lắp ngược S/D, R96 0R nối tắt, gate lấy từ IO13 (DAT3) | Blocker | Còn mở (mục 05/07/10 cũ) |
| B4 | VP809 (U7) không kéo được EN xuống dưới VIL; J4 chưa có vị trí mặc định | Blocker | Một phần mới |
| H1 | IO0 (MCLK) và IO2 (DAT0) ghép qua D10 khi đang chạy | High | Mới |
| H2 | RT9043 EN chia 1/2 nên audio rail tắt khi VBAT < 3,2 V | High | Mới |
| M1 | ES8311 AVDD chỉ có C31 = 20 pF, CODEC_3V3 không có tụ bulk | Medium | Mới |
| M2 | Ngõ vào TPS76833 (VBAT_LDO) chỉ có 0,1 µF | Medium | Mới |
| M3 | C55 = 100 µF trên IO39 (nút ADC), hằng số thời gian 0,4-1 s | Medium | Mới |
| M4 | IO21 có cả R40 10K kéo lên và R41 10K kéo xuống, NS4150 CTRL = 1,65 V lúc boot | Medium | Mới |
| M5 | Phân cực micro MK1: bias vào chân "-" | Medium (cần xác nhận) | Mới |
| L1-L5 | LED, đặt tên net, ERC, NTC sạc, file thừa | Low | Mới |
| P1 | BOM 0 % MPN, không có datasheet | Process blocker | Còn mở |

Đã xử lý so với review 26/11: mục 04 và 06 (hai cổng USB nối chung, J5 mất nguồn sạc). Schematic hiện chỉ còn một cổng USB-C (J1), VBUS cấp thẳng cho U1 và gate Q1; J5 nay là jack audio.

## 2. Cơ sở kiểm tra

- Kết nối: netlist xuất bằng `kicad-cli 10.0.8 sch export netlist` (ground truth), 213 linh kiện.
- ERC: `kicad-cli sch erc`, 3 lỗi, 103 cảnh báo (chi tiết mục L3).
- Datasheet: dự án không có thư mục `datasheets/` và không có MPN. Mọi kết luận là **kiểm tra nhất quán + hiểu biết về linh kiện thông dụng**, trừ các điểm sau đã đối chiếu tài liệu trên web:
  - TPS768xx: pin 7 = FB/NC (NC cho bản fixed), ổn định với tụ ra 10 µF low-ESR. Symbol thiếu pin 7 và C8 = 10 µF là hợp lệ.
  - RT9043: VFB = 1,2 V, EN VIH min 1,6 V, VIL max 0,6 V. DigiKey ghi trạng thái Last Time Buy.
  - Espressif "SD Pull-up Requirements": xung đột IO12/DAT2 và IO2 trong chế độ download.
- Pinout giả định theo quy ước phổ biến, chưa đối chiếu datasheet lô hàng: AO3401 (1 G, 2 S, 3 D), BAT54C (1 A1, 2 A2, 3 K chung), BAT54A (3 A chung), FS8205A TSSOP-8 (1/8 D, 2/3 S1, 4 G1, 5 G2, 6/7 S2), AP5056 theo pinout TP4056, VP809 ngõ ra push-pull tích cực mức thấp.

## 3. Blocker

### B1 - Q8 ghim IO2/DAT0 và kéo IO0

- Bằng chứng: Q8 (AO3401, P-MOS): G = cầu chia R111/R113 (10K/10K từ SDIO_3V3), S = D_GND, D = IO2 (DAT0).
- Vấn đề: P-MOS có source ở GND không bao giờ dẫn kênh. Diode thân (drain sang source) ghim IO2 ở ~0,6 V. Qua D10 (anode ở IO0 qua R51 0R, cathode ở IO2), IO0 bị kéo xuống ~0,9 V.
- Hậu quả: ESP32 vào download mode mỗi lần reset; thẻ SD không truyền được mức cao trên DAT0.
- Đề xuất: xác nhận mục đích của Q8. Nếu không có mục đích rõ ràng thì xóa Q8, R111, R113.

### B2 - IO12 bị kéo lên lúc boot

- Bằng chứng: IO12 - J6.1 (DAT2) - R109 10K - SDIO_3V3. SDIO_3V3 luôn có điện vì R96 = 0R nối thẳng VDD_3V3 (và diode thân Q7, xem B3).
- Vấn đề: IO12 (MTDI) mức cao khi reset chọn VDD_SDIO = 1,8 V. ESP32-WROVER-E dùng flash/PSRAM 3,3 V nên boot lỗi.
- Đề xuất (chọn một):
  - Burn eFuse `espefuse.py set_flash_voltage 3.3V` (không đảo ngược được, chỉ làm khi chắc chắn module dùng flash 3,3 V). Đây là cách Espressif khuyến nghị.
  - Cắt nguồn thẻ SD trong lúc boot (sau khi sửa B3).
  - Bỏ R109 nếu chỉ dùng SD 1-bit.

### B3 - Công tắc nguồn thẻ SD (Q7) không hoạt động

- Bằng chứng: Q7 (AO3401): S = SDIO_3V3 (phía tải), D = VDD_3V3 (phía nguồn), G = R112 - IO13. R96 = 0R song song Q7.
- Vấn đề:
  - Source nằm phía tải nên diode thân luôn dẫn, SDIO_3V3 ~2,7 V kể cả khi Q7 tắt.
  - R96 nối tắt Q7.
  - IO13 đồng thời là DAT3/CS của thẻ, dữ liệu trên DAT3 sẽ bật/tắt nguồn thẻ.
- Ràng buộc: WROVER-E đã dùng hết GPIO khả dụng (IO16/IO17 dành cho PSRAM; IO34-39 chỉ là input), nên không còn chân trống cho gate Q7.
- Đề xuất (chọn một):
  - Đơn giản nhất: xóa Q7/R112, giữ R96, burn eFuse (B2).
  - Nếu cần power-cycle thẻ: đảo S/D (S = VDD_3V3, D = SDIO_3V3), R96 DNP, thêm kéo lên gate để Q7 tắt mặc định, và giải phóng một GPIO (ví dụ gộp hai LED D8/D9 về một chân hoặc chuyển LED sang I/O expander).

### B4 - Mạch supervisor VP809 (U7) không reset được ESP32

- Bằng chứng: U7.RESET - R39 10K - EN. EN đồng thời có R34 10K (ESP_3V3) và R48 47K (VDD_3V3) kéo lên, C14 1 µF.
- Vấn đề:
  - Khi U7 kéo RESET = 0 V: EN = 3,3 × 10K / (10K + 8,25K) = 1,81 V. VIL của ESP32 là 0,25 × VDD = 0,83 V, nên mức này không xác định, reset không đảm bảo.
  - U7 chỉ có nguồn qua jumper J4. Không cắm jumper thì trạng thái ngõ ra không xác định. Jumper ở 2-3 (+BATT): ngõ ra push-pull đẩy EN lên ~3,7 V (vượt VDD + 0,3 V), và ngưỡng 2,63 V không còn bảo vệ rail 3,3 V.
  - R36 100K kéo xuống không có tác dụng với ngõ ra push-pull.
- Đề xuất: dùng supervisor ngõ ra open-drain (họ 803 thay vì 809) nối thẳng EN, bỏ R39 hoặc để 0R; thay J4 bằng 0R cố định ở vị trí ESP_3V3. Nếu giữ VP809 push-pull thì không được nối thẳng (xung đột với Q5/SW2).

## 4. High

### H1 - IO0 (MCLK) ghép với IO2 (DAT0) khi chạy

- Bằng chứng: IO0 xuất MCLK cho ES8311/ES7243 (qua R76, R59). D10 nối IO0 (anode, qua R51 0R) tới IO2 (cathode).
- Vấn đề: mỗi khi DAT0 ở mức thấp (thẻ SD hoặc ESP32 đang truyền), D10 dẫn và kéo MCLK xuống; hai driver push-pull tranh chấp. Phát nhạc từ thẻ SD là use case chính nên có nguy cơ méo tiếng, codec mất đồng bộ và lỗi đọc SD.
- Ghi chú: ESP32 chỉ xuất được I2S MCLK trên GPIO0/1/3, nên giữ MCLK ở IO0 là hợp lý.
- Đề xuất: bỏ D10; thêm một NPN thứ ba (collector nối IO0) có base nối song song với base Q6. Như vậy IO0 và IO2 cùng bị kéo thấp chỉ trong chu trình auto-download, không ghép nhau lúc chạy. Có thể dùng dual NPN để tiết kiệm diện tích.

### H2 - RT9043 (U2) tắt khi pin yếu

- Bằng chứng: EN = cầu chia R14/R15 100K/100K từ VBAT_AUDIO.
- Vấn đề: EN = VBAT_AUDIO / 2. VIH min = 1,6 V nên cần VBAT_AUDIO >= 3,2 V; vùng 1,2-3,2 V là không xác định. Khi chạy bằng pin (3,0-4,2 V), audio rail có thể tắt/bật chập chờn. Khi CODEC_3V3 mất, R55/R56 (I2C pull-up về CODEC_3V3) và IO18/IO23 cấp ngược vào codec qua diode ESD.
- Đề xuất: nối EN thẳng VIN (R14 = 0R, R15 DNP), hoặc điều khiển EN bằng GPIO có kéo xuống. Lưu ý RT9043 đang Last Time Buy, nên chọn LDO thay thế.

## 5. Medium

- M1 - Nguồn analog ES8311: C31 trên AVDD = 20 pF (cùng giá trị với các tụ EMI trên đường tín hiệu, nhiều khả năng nhầm giá trị). DVDD (qua R64 0R) không có tụ riêng. Toàn bộ CODEC_3V3 chỉ có 2 × 100 nF. Đề xuất: AVDD 1 µF + 100 nF, DVDD 100 nF, thêm 10 µF bulk trên CODEC_3V3.
- M2 - Tụ ngõ vào LDO ESP32: VBAT_LDO chỉ có C6 0,1 µF; net VCC và VCC_5V không có tụ nào. Dòng Wi-Fi TX ~500 mA dạng xung đi qua Q1, J2 và dây dẫn từ pin. Đề xuất: thêm 10-22 µF tại U4.IN.
- M3 - Nút bấm ADC trên IO39: C55 = 100 µF với R45 10K. Hằng số thời gian khi nhấn 0,36-0,73 s, khi nhả 1 s. Nhấn nhanh sẽ bị mất hoặc đọc sai mức. Cần xác nhận ý đồ; giá trị thường dùng là 100 nF.
- M4 - NS4150 CTRL: IO21 có cả R40 (10K lên VDD_3V3) và R41 (10K xuống D_GND), CTRL nhận 1,65 V khi ESP32 chưa cấu hình chân, trạng thái ampli không xác định, có thể gây tiếng "bụp" khi bật nguồn. Đề xuất: chỉ giữ R41 (kéo xuống) để ampli tắt mặc định.
- M5 - Phân cực micro: MK1 chân 1 (tên "-") nhận bias qua R74 2K, chân 2 (tên "+") xuống GND qua R75. Electret yêu cầu bias vào cực "+" (drain FET). Cần xác nhận tên chân symbol và chiều dây cáp JST.

## 6. Low

- L1 - LED: D9 (xanh dương) và D8 (xanh lá) nối VDD_3V3 qua 1K. Vf LED InGaN ~2,8-3,2 V nên dòng chỉ 0,1-0,5 mA, có thể gần như không sáng. Đề xuất: giảm R35/R42 xuống 100-220R hoặc cấp từ nguồn hệ thống.
- L2 - Đặt tên net: `VCC_5V` thực tế là nguồn hệ thống 3,0-4,6 V (pin hoặc VBUS - 0,4 V), đề nghị đổi thành `VSYS`. ERC báo 6 net có hai tên (TXD/RX_DO, RXD/TX_DO, EN/EN_AUTO, IO2/IO_IO2_AUTO, DAT0/IO2, SDIO_3V3/VDD_SD), nên thống nhất một tên.
- L3 - ERC: 3 lỗi `power_pin_not_driven` (#PWR01 ở POWER, J6 VDD, J6 VSS) do D_GND và SDIO_3V3 tách khỏi GND/VDD_3V3 bằng 0R mà không có PWR_FLAG; 34 điểm lệch lưới; 59 symbol khác thư viện; 4 lỗi thư viện symbol (SS24, TPS76833QDR, 54-00176 chưa khai báo trong `sym-lib-table`).
- L4 - Sạc: AP5056 TEMP nối GND qua R6 0R nên tắt bảo vệ nhiệt độ pin. Chấp nhận cho prototype; nên có NTC nếu pin đặt trong vỏ kín cạnh loa.
- L5 - File `USB_UART.kicad_sch` không còn được tham chiếu trong hierarchy (sheet thừa). Đề nghị xóa để tránh nhầm.

## 7. Các điểm đã kiểm tra và đạt

- Nguồn vào: USB-C CC1/CC2 5,1K; TVS SMAJ5.0A trên VBUS; ESD LESD5D5 trên D+/D-; power-path Q1 (P-MOS, D = +BATT, S = VCC, gate từ VBUS) đúng hướng.
- Sạc: AP5056 PROG 2K (~600 mA), LED CHRG/STDBY đúng cực.
- Bảo vệ pin: DW01A VCC qua R13 100R + C5 0,1 µF, CS qua R17 1K, OD nối G2 (FET phía B-), OC nối G1 (FET phía P-), TD bỏ trống. Khớp mạch ứng dụng chuẩn (pinout FS8205A chưa đối chiếu datasheet).
- TPS76833: EN (active low) nối GND, IN/OUT đúng pin, C8 10 µF.
- RT9043: Vout = 1,2 × (1 + 47K/27K) = 3,29 V.
- CP2102N: REGIN + VDD nối 3,3 V (chế độ tự cấp nguồn), cầu chia VBUS 22,1K/47,5K = 3,41 V, RST kéo lên 1K.
- ESP32-WROVER-E: pinout chân 1-39 khớp, TXD0/RXD0 đúng chiều, EN RC 10K/1 µF, IO34 (CD) dùng chân input-only.
- Audio: I2C dùng chung, pull-up 2K; địa chỉ ES8311 (CE = 0) và ES7243 (AD0/AD1 = 0) không trùng; ngõ vào I2S về IO35/IO36 (input-only) hợp lý; NS4150 có tụ 220 µF + 1 µF và FB5.

## 8. Phân tích không thực hiện / giới hạn

- Không thực hiện (ngoài phạm vi PCB): `analyze_pcb.py`, `cross_analysis.py`, `analyze_emc.py`, `analyze_thermal.py`, `analyze_gerbers.py`.
- SPICE: máy không có simulator (ngspice/LTspice/Xyce).
- Lifecycle audit: không có MPN và API key; chỉ biết RT9043 đang Last Time Buy qua tìm kiếm web.
- Datasheet: các điểm sau **chưa kiểm tra được, cần đọc lại datasheet**: NS4150 (ngưỡng CTRL, gain với R80/R81 33K, có cần tụ chặn DC ở ngõ vào không); khả năng ES8311 OUTP kéo tai nghe 32 ohm qua C25/C26; pinout ES7243.
- Analyzer kicad-happy báo sai kết nối trên định dạng KiCad 10 (ví dụ U3.OD/OC, C4, C8, C51 bị báo "single-pin"; U3.VCC báo "không có đường DC"). Các finding NT-001, PP-001 và PU-001 đã bị loại sau khi đối chiếu netlist `kicad-cli`.

## 9. Câu hỏi cần xác nhận

1. Q8 được đặt với mục đích gì?
2. C55 100 µF trên IO39 là chủ ý (chống rung mạnh) hay nhầm với 100 nF?
3. R40 và R41 trên IO21 có một cái là DNP không?
4. Chân 1/2 của MK1 tương ứng với dây nào của micro?
5. Muốn giữ khả năng tắt nguồn thẻ SD (sửa Q7, cần giải phóng GPIO) hay bỏ Q7 và burn eFuse?

## 10. Thứ tự sửa đề xuất

1. B1: xóa Q8/R111/R113.
2. B3 + B2: quyết định theo câu hỏi 5 (khuyến nghị: xóa Q7/R112, giữ R96, burn eFuse).
3. H1: thay D10 bằng NPN auto-download cho IO0.
4. B4: supervisor open-drain nối thẳng EN, thay J4 bằng 0R.
5. H2, M1-M5.
6. Thêm MPN cho toàn bộ BOM, tải datasheet, chạy lại ERC, rồi mới Update PCB from Schematic (F8).
