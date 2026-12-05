# TH4 – REST/MQTT, Node-RED và dashboard thời gian thực

- **Sinh viên:** Trần Quang Minh – MSSV 25119040 – BICA 2025, Trường Đại học Việt Nhật (ĐHQGHN)
- **Môn:** Thí nghiệm Khoa học Kỹ thuật 2 (AET2022) – Buổi thực hành 4
- **Phần cứng:** ESP32 DevKit, LED nối GPIO14 qua điện trở 220 Ω về GND
- **Mạng:** Wi-Fi chế độ STA, nối vào hotspot điện thoại (2.4 GHz)
- **IP ESP32 (Bài 1):** `172.20.10.2`
- **Broker MQTT:** `broker.hivemq.com:1883` (broker công cộng)
- **SV_ID:** `25119040` → namespace topic `aet2022/25119040/...`
- **Số đo nhiệt độ, độ ẩm:** giá trị mô phỏng (hàm sin theo `millis()`), không dùng cảm biến thật.

## Cấu trúc repo

| Thư mục / file | Nội dung |
|---|---|
| `bai1-rest/` | Code ESP32: web server, route `GET /api/sensor` trả JSON |
| `bai2-mqtt-pub/` | Code ESP32: publish telemetry mỗi 2 giây lên MQTT |
| `bai3-mqtt-sub-led/` | Code ESP32: publish telemetry và subscribe lệnh LED |
| `nodered-flow/` | `flow.json` – flow Node-RED đã export |
| `images/` | Ảnh và video minh chứng cho 4 bài |

Mỗi bài là một project PlatformIO riêng (có `platformio.ini`), khai `ArduinoJson` và `PubSubClient` qua `lib_deps`. Tên và mật khẩu Wi-Fi trong code đã để trống.

## Bài 1 – REST: GET /api/sensor trả JSON

ESP32 nối Wi-Fi, chạy `WebServer` cổng 80 và đăng ký route `GET /api/sensor`. Dữ liệu dựng bằng ArduinoJson và gửi với kiểu `application/json`.

Trường tự thêm: `id` (MSSV) và `rssi` (`WiFi.RSSI()`).

```json
{"id":"25119040","temp":27.9,"hum":56.2,"rssi":-45,"uptime":123}
```

Kiểm tra: mở `http://172.20.10.2/api/sensor` trên trình duyệt (máy tính nối cùng hotspot).

- Code: `bai1-rest/`
- Ảnh: `images/bai1_json.png`

## Bài 2 – MQTT: publish telemetry theo nhóm

ESP32 nối Wi-Fi rồi nối broker, mỗi 2 giây publish một gói JSON vào topic `aet2022/25119040/telemetry`. Client id ghép từ địa chỉ MAC (`esp32-<MAC>`) để không trùng giữa các kit, và `mqtt.loop()` được gọi liên tục trong `loop()`.

Trường tự thêm: `rssi`.

```json
{"temp":24.0,"hum":46.7,"uptime":550,"rssi":-45}
```

Kiểm tra bằng MQTTX: subscribe `aet2022/25119040/telemetry` và nhận gói JSON mỗi 2 giây.

- Code: `bai2-mqtt-pub/`
- Ảnh: `images/bai2_explorer.png`

## Bài 3 – Node-RED: dashboard realtime và chiều đi–về

- **Chiều đi (ESP32 → Node-RED):** node `mqtt in` nhận `aet2022/25119040/telemetry`, node `function` tách thành nhiệt độ, độ ẩm, uptime, rồi đưa vào gauge và chart.
- **Chiều về (Node-RED → ESP32):** hai nút BẬT LED / TẮT LED (`ui_button`) publish `1` / `0` qua node `mqtt out` vào `aet2022/25119040/cmd/led`. ESP32 subscribe topic này và bật/tắt LED GPIO14.
- **Tùy biến riêng:** thêm gauge **Uptime**. Firmware gửi thêm trường `led` (trạng thái LED hiện tại) trong telemetry.

Dashboard: `http://localhost:1880/ui`

- Code: `bai3-mqtt-sub-led/`
- Flow: `nodered-flow/flow.json`
- Ảnh/video: `images/bai3_dashboard.png`, `images/bai3_led.mp4`

## Bài 4 – Kiểm tra bằng MQTTX

Không nạp firmware mới (dùng lại firmware Bài 3). Dùng MQTTX nối `broker.hivemq.com` và subscribe `aet2022/25119040/#`.

1. Topic `aet2022/25119040/telemetry`: payload JSON đúng định dạng, có các trường `rssi` và `led`.
2. Bấm nút trên dashboard Node-RED: bản tin xuất hiện ở `aet2022/25119040/cmd/led` với giá trị `1` hoặc `0`, và trường `led` trong telemetry đổi theo.
3. Không lẫn namespace: do làm ở nhà một mình nên không có nhóm khác trên broker. Mình tự gửi thử một bản tin vào `aet2022/nhom-test/telemetry` để mô phỏng nhóm khác. Bản tin này nằm riêng namespace, không lẫn với `aet2022/25119040/...` của mình nhờ SV_ID riêng.

- Ảnh: `images/bai4_explorer_tree.png`

## So sánh REST và MQTT

| Tiêu chí | REST (Bài 1) | MQTT (Bài 2–4) |
|---|---|---|
| Bên khởi tạo | Client gọi, server trả | Thiết bị tự gửi khi có số liệu |
| Mô hình | Request/response 1–1 qua HTTP | Publish/subscribe qua broker |
| Thời gian thực | Phải hỏi lặp (polling) | Nhận ngay khi có bản tin mới |
| Phù hợp | Lấy dữ liệu theo yêu cầu | Telemetry liên tục, nhiều thiết bị |

## Trả lời câu hỏi ôn tập

1. **JSON khác HTML ở điểm nào?** HTML chứa thẻ trình bày để người đọc xem. JSON là các cặp khóa–giá trị có cấu trúc, máy đọc và tách từng trường trực tiếp, gọn và ổn định, không phải tách dữ liệu khỏi giao diện.
2. **Bên nào khởi tạo?** REST: client khởi tạo (gọi, server trả). MQTT: thiết bị tự publish khi có số liệu, qua broker.
3. **Namespace topic giải quyết vấn đề gì?** Nhiều nhóm dùng chung một broker nhưng dữ liệu và lệnh của mỗi nhóm nằm dưới tiền tố riêng, không lẫn nhau, và có thể kiểm riêng bằng `aet2022/<sv_id>/#`.
4. **Node nào lo chiều đi, chiều về?** Chiều đi: `mqtt in` → `function` → `ui_gauge`/`ui_chart`. Chiều về: `ui_button` → `mqtt out` (topic `cmd/led`).
5. **Vì sao phải gọi `mqtt.loop()` và client id khác nhau?** `mqtt.loop()` xử lý bản tin nhận về và giữ keep-alive để không mất kết nối. Client id trùng thì broker ngắt kết nối cũ, hai kit đá nhau liên tục.
6. **REST hay MQTT?** (a) Lấy số đo một lần khi bấm nút trên web: REST, vì là hỏi–đáp theo yêu cầu. (b) Vẽ biểu đồ nhiệt độ cập nhật liên tục cho nhiều phòng: MQTT, vì thiết bị tự đẩy dữ liệu và nhiều nguồn cùng gửi qua broker.
