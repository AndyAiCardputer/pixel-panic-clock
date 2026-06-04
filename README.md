# PIXEL PANIC - Desktop Status Indicator & Clock

A custom desktop device built with M5Stamp S3 and two MAX7219 8x8 LED matrices. It displays time, scrolling text, pixel art faces, and animations — all controlled from your phone via WiFi.

![Device](https://img.shields.io/badge/Status-Working-brightgreen) ![Platform](https://img.shields.io/badge/Platform-ESP32--S3-blue) ![Framework](https://img.shields.io/badge/Framework-Arduino-teal)

## Photos

| Front (display) | Clock mode | Top (button) |
|:---:|:---:|:---:|
| ![Front](images/pixel_panic_front.png) | ![Clock](images/pixel_panic_clock.png) | ![Top](images/pixel_panic_top.png) |

| Side view | USB-C & back | Bottom (mounting) |
|:---:|:---:|:---:|
| ![Side](images/pixel_panic_side.png) | ![USB-C](images/pixel_panic_usbc.png) | ![Bottom](images/pixel_panic_bottom.png) |

## Features

- **Clock mode** — displays current time (HH:MM) with blinking colon, powered by DS1307 RTC module with CR2032 battery backup
- **Scrolling text** — send any message from your phone, it scrolls across the display
- **Static text** — short words displayed centered on the matrix
- **Presets** — quick buttons: LOL, WTF, ERROR, SUS, BRUH, GG, NICE, RIP
- **Pixel art faces** — happy :) sad :( angry >:( skull, blinking eyes, loading animation
- **PANIC mode** — scrolling "!!! PANIC !!!" alert
- **Scroll speed control** — 5 levels from fast to slow
- **Scroll repeat** — 1x, 3x, 5x, or infinite loop
- **Brightness control** — 0-6 levels (capped for USB power safety)
- **Russian language** — Cyrillic text is automatically transliterated to Latin
- **Physical button** — G0 button with multi-click actions
- **Web UI** — retro hacker-style green-on-black interface

## How to Use

### Connecting to the Device

1. Power the device via USB-C
2. On your phone, connect to WiFi network **PIXEL_PANIC** (password: `12345678`)
3. Open browser and go to **http://192.168.4.1**
4. Use the web interface to control the display

### Physical Button (G0 - top of enclosure)

| Action | Function |
|--------|----------|
| 1 click | Switch mode: Clock ↔ Text |
| 2 clicks | Turn display ON/OFF (sleep mode) |
| 3 clicks | Trigger PANIC animation |

### Setting Time

1. Connect to the web interface (192.168.4.1)
2. Scroll to the **CLOCK** section
3. Enter hours and minutes in the fields
4. Press **SET** button

### Reset Button (side of enclosure)

Press to reboot the device. Hold G0 + press Reset to enter firmware upload (boot) mode.

## Hardware

### Components

| Component | Model | Notes |
|-----------|-------|-------|
| Microcontroller | [M5Stamp S3](https://docs.m5stack.com/en/core/StampS3) | ESP32-S3, WiFi, 8MB Flash |
| LED Matrix (x2) | MAX7219 8x8 | Daisy-chained, 16x8 total |
| Real-Time Clock | DS1307 (Tiny RTC I2C Module) | With CR2032 battery |
| Buttons | Tactile push buttons (x2) | G0/Action + Reset |
| Enclosure | 3D printed (orange PLA) | Custom design |
| Power | USB-C cable | 5V from any USB port/charger |

### Pinout (M5Stamp S3)

| Function | GPIO | Notes |
|----------|------|-------|
| MAX7219 DIN (data) | G7 | SPI MOSI |
| MAX7219 CLK (clock) | G5 | SPI CLK |
| MAX7219 CS (chip select) | G6 | SPI CS |
| RTC SDA (I2C data) | G42 | |
| RTC SCL (I2C clock) | G43 | |
| Action Button | G0 | Active LOW, internal pull-up |
| Reset Button | EN | Hardware reset |

### Wiring Diagram

```
M5Stamp S3          MAX7219 #1          MAX7219 #2
-----------         ----------          ----------
G7  (DIN) --------> DIN
G5  (CLK) --------> CLK  ------------> CLK
G6  (CS)  --------> CS   ------------> CS
3V3       --------> VCC  ------------> VCC
GND       --------> GND  ------------> GND
                    DOUT  ------------> DIN

M5Stamp S3          DS1307 RTC
-----------         ----------
G42 (SDA) --------> SDA
G43 (SCL) --------> SCL
3V3       --------> VCC
GND       --------> GND

M5Stamp S3          Buttons
-----------         -------
G0  ----[BTN]-----> GND    (Action button)
EN  ----[BTN]-----> GND    (Reset button)
```

## Firmware

### Requirements

- [PlatformIO](https://platformio.org/) (recommended) or Arduino IDE
- USB-C cable for programming

### Libraries (auto-installed by PlatformIO)

| Library | Version | Purpose |
|---------|---------|---------|
| MD_MAX72XX | ^3.5.1 | Low-level MAX7219 driver |
| MD_Parola | ^3.7.3 | Scrolling text & effects |
| RTClib | ^2.1.4 | DS1307 RTC interface |

### Building & Uploading

1. Install [PlatformIO CLI](https://docs.platformio.org/en/latest/core/installation.html) or [VS Code + PlatformIO extension](https://platformio.org/install/ide?install=vscode)

2. Clone this repository:
   ```bash
   git clone https://github.com/AndyAiCardputer/pixel-panic-clock.git
   cd pixel-panic-clock
   ```

3. Build the firmware:
   ```bash
   pio run
   ```

4. Upload to device:
   - Hold **G0** button
   - Press **Reset** button (or plug USB while holding G0)
   - Release G0
   - Run:
   ```bash
   pio run -t upload
   ```
   
   If auto-detect fails, specify the port:
   ```bash
   pio run -t upload --upload-port /dev/cu.usbmodemXXXXX
   ```

5. Open Serial Monitor to verify:
   ```bash
   pio device monitor --baud 115200
   ```

### Modifying the Firmware

The entire firmware is in a single file: `src/main.cpp`

Key sections:
- **Lines 10-20** — Pin definitions (change if using different GPIOs)
- **Lines 26-28** — WiFi AP name and password
- **Lines 214-320** — Web UI HTML (modify the interface)
- **Lines 507-540** — Clock digit bitmaps (customize font)
- **Lines 470-505** — Button actions (add your own multi-click functions)

### Project Structure

```
pixel-panic-clock/
├── src/
│   └── main.cpp          # All firmware code
├── platformio.ini        # Build configuration
├── README.md             # This file
└── PIXEL_PANIC_IDEAS.md  # Future development roadmap
```

## Datasheets & References

- [ESP32-S3 Datasheet (PDF)](https://m5stack-doc.oss-cn-shenzhen.aliyuncs.com/472/esp32-s3_datasheet_en.pdf)
- [M5Stamp S3 Documentation](https://docs.m5stack.com/en/core/StampS3)
- [MAX7219 Datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/MAX7219-MAX7221.pdf)
- [DS1307 Datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/DS1307.pdf)
- [MD_Parola Library](https://github.com/MajicDesigns/MD_Parola)
- [RTClib Library](https://github.com/adafruit/RTClib)

## Web Interface

The device serves a retro-styled web page at `192.168.4.1`:

- **SEND TEXT** — type message + SCROLL or STATIC button
- **REPEAT** — how many times to scroll (1x, 3x, 5x, LOOP)
- **PRESETS** — quick text presets
- **FACES & ANIMATIONS** — pixel art and animations
- **PANIC MODE** — emergency alert
- **SPEED** — scroll speed slider (fast ↔ slow)
- **BRIGHTNESS** — display brightness slider (0-6)
- **CLOCK** — show clock mode + set time

## Troubleshooting

| Problem | Solution |
|---------|----------|
| Can't upload firmware | Hold G0 + press Reset, then upload |
| Device reboots randomly | Reduce brightness (max 6 for USB power) |
| RTC not found | Check I2C wiring (SDA=G42, SCL=G43), verify CR2032 battery |
| WiFi not visible | Wait 5 seconds after power-on |
| Serial Monitor disconnects | Normal during WiFi startup on ESP32-S3 native USB |
| Clock shows wrong time | Set time via web UI (CLOCK section → SET) |
| Upload targets wrong port | Specify port: `--upload-port /dev/cu.usbmodemXXXXX` |

## Power Notes

- Powered via USB-C (5V, ~300mA with WiFi active)
- Brightness is software-capped at level 6 out of 15 to prevent brownouts on USB power
- If using with external 5V power supply (>1A), brightness cap can be increased in code
- RTC battery (CR2032) keeps time when device is unpowered

## Credits

- Hardware design & assembly: Andy
- Firmware: Andy + AI (Cursor IDE)
- 3D printed enclosure: Andy
- Libraries: MajicDesigns (MD_Parola, MD_MAX72XX), Adafruit (RTClib)

## License

MIT License - feel free to modify and share.
