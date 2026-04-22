# TTGO T-Audio Bluetooth Speaker

ESP32 Bluetooth Speaker พร้อม LED Reactive + Web UI บนบอร์ด TTGO T-Audio (T9)

## Features

- **Bluetooth A2DP Sink** — Pair ชื่อ `TTGO-Speaker` แล้วเปิดเพลงได้เลย
- **WM8978 Audio Codec** — DAC output ทั้งหูฟังและลำโพง, 5-band EQ
- **NeoPixel LED Reactive** — 60 LED WS2812B เปลี่ยนสีตามจังหวะเพลง (GPIO 22)
- **Web UI** — ควบคุมผ่านเบราว์เซอร์ (Volume, LED Mode, Mute)
- **WiFi AP+STA** — ต่อ WiFi บ้านได้ + fallback hotspot

## Hardware

| Component | Detail |
|-----------|--------|
| Board | TTGO T-Audio (T9) ESP32 |
| Audio Codec | WM8978 (I2C addr 0x1A) |
| LED | WS2812B NeoPixel x60 (GPIO 22) |
| I2C | SDA=19, SCL=18 |
| I2S | BCLK=33, LRCK=25, DOUT=26, DIN=27 |
| MCLK | GPIO 0 |
| PA Enable | GPIO 5 (active LOW) |

## Installation

### 1. ติดตั้ง PlatformIO

```bash
pip3 install platformio
```

### 2. Clone โปรเจค

```bash
git clone https://github.com/worawut111ball/ttgo-bt-speaker.git
cd ttgo-bt-speaker
```

### 3. ตั้งค่า WiFi

แก้ไฟล์ `src/main.cpp` บรรทัด:

```cpp
#define WIFI_SSID   "ชื่อ WiFi ของคุณ"
#define WIFI_PASS   "รหัส WiFi"
```

> ESP32 รองรับเฉพาะ **2.4GHz** (ไม่รองรับ 5GHz)

### 4. Build

```bash
pio run
```

### 5. Upload

```bash
pio run -t upload
```

### 6. Monitor

```bash
pio device monitor
```

## Usage

### Bluetooth

1. เปิด Bluetooth บนมือถือ/คอม
2. Pair กับ `TTGO-Speaker`
3. เปิดเพลง — เสียงจะออกลำโพง/หูฟังบนบอร์ด

### Web UI

1. ESP32 จะต่อ WiFi ที่ตั้งไว้อัตโนมัติ
2. ดู IP จาก Serial Monitor: `[OK] WiFi STA: ... → http://x.x.x.x`
3. เปิดเบราว์เซอร์ไปที่ IP นั้น
4. ถ้าต่อ WiFi ไม่ได้ → ต่อ hotspot `TTGO-Speaker` (รหัส `12345678`) → `http://192.168.4.1`

### Web UI Controls

| Control | Function |
|---------|----------|
| Volume Slider | ปรับเสียง 0-63 |
| LED Brightness | ปรับความสว่าง LED 0-255 |
| MUTE | ปิด/เปิดเสียง |
| LED Mode | Rainbow VU / Classic VU / Beat Pulse / Off |

### Serial Control

| Key | Function |
|-----|----------|
| `+` | เพิ่มเสียง |
| `-` | ลดเสียง |
| `m` | Mute/Unmute |

## LED Modes

| Mode | Description |
|------|-------------|
| Rainbow VU | ไฟ VU meter สี rainbow ไล่ตามเสียง + flash ขาวตอน beat |
| Classic VU | ไฟเขียว→ส้ม→แดง ตามระดับเสียง |
| Beat Pulse | กระพริบตามจังหวะเบสเท่านั้น |
| Off | ปิด LED |

## Project Structure

```
ttgo-bt-speaker/
├── platformio.ini          # PlatformIO config (ESP32 + huge_app partition)
├── include/
│   ├── wm8978.h            # WM8978 codec driver header
│   └── web_ui.h            # Embedded HTML/CSS/JS for Web UI
├── src/
│   ├── main.cpp            # Main firmware (BT + LED + WiFi + WebSocket)
│   └── wm8978.cpp          # WM8978 I2C codec driver
```

## Memory Usage

| | Used | Total | % |
|---|---|---|---|
| RAM | 60,888 B | 327,680 B | 18.6% |
| Flash | 1,631,553 B | 3,145,728 B | 51.9% |

## Dependencies

- [ESP32-A2DP](https://github.com/pschatzmann/ESP32-A2DP) — Bluetooth A2DP Sink
- [Adafruit NeoPixel](https://github.com/adafruit/Adafruit_NeoPixel) — WS2812B LED control
- [WebSockets](https://github.com/Links2004/arduinoWebSockets) — WebSocket server

## License

MIT
