# PIXEL PANIC - Project Ideas & Roadmap

**Device:** M5Stamp S3 + 2x MAX7219 8x8 LED Matrix (16x8 display)
**Status:** MVP working (scroll text, presets, faces, web UI)
**Date:** May 2026

---

## Current Features (DONE)

- [x] WiFi AP "PIXEL_PANIC" + Web UI on 192.168.4.1
- [x] Scrolling text from phone
- [x] Static text display
- [x] Presets: LOL, WTF, ERROR, SUS, BRUH, GG, NICE, RIP
- [x] Faces & animations: :) :( >:( SKULL EYES LOADING
- [x] PANIC mode (flashing)
- [x] Brightness control (capped at 6 for USB power)
- [x] Scroll repeat (1x, 3x, 5x, LOOP)
- [x] Scroll speed control (5 levels)
- [x] Russian language support (transliteration)

---

## Phase 2: Hardware Buttons + RTC Clock

### Buttons (3 physical buttons on enclosure)

| Button | Connection | Function |
|--------|-----------|----------|
| **G0** | GPIO0 to GND | Boot mode (hold during reset) + Action button in normal operation |
| **Reset** | EN to GND | Hardware reset (reboot device) |

**G0 Multi-click actions (like audio player pattern):**
- 1 click = Switch mode (Clock -> Text -> Info -> Clock)
- 2 clicks = Turn display ON/OFF (sleep mode)
- 3 clicks = Trigger PANIC animation (without phone)

**Implementation pattern:**
```cpp
unsigned long lastClickTime = 0;
int clickCount = 0;
const unsigned long clickTimeout = 500; // 500ms between clicks

// In loop():
// Count clicks, wait for timeout, then executeAction(clickCount)
```

### RTC Clock (DS1307 module)

- **Connection:** I2C (SDA = G42, SCL = G43)
- **Battery:** CR2032 (keeps time when powered off)
- **Display:** Static "HH:MM" on matrix
- **Time setting:** Via web interface (hour/minute input fields)
- **Library:** RTClib by Adafruit

---

## Phase 3: Internet Data (AP+STA mode)

### WiFi Dual Mode
ESP32 can work as AP + STA simultaneously:
- AP mode: "PIXEL_PANIC" stays active for phone control
- STA mode: Connects to home WiFi for internet access

### Web UI Addition
- SSID input field
- Password input field  
- "Connect" button
- Save credentials to NVS/EEPROM (remember after reboot)

### Info Mode (3rd display mode)
- Weather (OpenWeatherMap API, free tier)
- Currency rates (exchange rate API)
- Any other API data
- Update every 5-10 minutes (don't spam API)

### How it works:
```
Phone --> PIXEL_PANIC AP --> 192.168.4.1 (control)
ESP32 --> Home WiFi --> Internet --> API data
```

No conflicts - ESP32 handles both easily.

---

## Display Modes (Action button cycles through)

| # | Mode | Source | Description |
|---|------|--------|-------------|
| 1 | Clock | RTC DS1307 | Static HH:MM |
| 2 | Text | Phone/Web UI | Scrolling or static text |
| 3 | Info | Internet APIs | Weather, currency, etc. |

---

## Future Ideas (brainstorm)

- [ ] Notification mode (phone sends alert -> flash + text)
- [ ] Timer/countdown mode
- [ ] Pomodoro timer (25min work / 5min break)
- [ ] Game score display
- [ ] Music visualizer (if microphone added)
- [ ] Temperature sensor (internal ESP32 or external)
- [ ] Custom pixel art editor in web UI
- [ ] OTA firmware update via web interface
- [ ] Multiple saved text messages (queue)
- [ ] Auto-scroll through presets (slideshow mode)

---

## Hardware Summary

| Component | Connection | Notes |
|-----------|-----------|-------|
| MAX7219 #1 DIN | G7 | SPI data |
| MAX7219 CLK | G5 | SPI clock |
| MAX7219 CS | G6 | SPI chip select |
| MAX7219 #1 DOUT -> #2 DIN | daisy-chain | |
| RTC DS1307 SDA | G42 | I2C |
| RTC DS1307 SCL | G43 | I2C |
| G0 Button | GPIO0 to GND | Boot + Action |
| Reset Button | EN to GND | Hardware reset |
| Power | USB-C | Max brightness 6! |

---

## Power Notes

- USB power only (~500mA max)
- Brightness capped at 6/15 to prevent brownouts
- PANIC mode uses current brightness (no boost)
- RTC: ~1.5mA (negligible)
- Total: well within USB limits at brightness <=6

---

## Libraries

- `MD_Parola` - scrolling text, effects
- `MD_MAX72XX` - low-level matrix control
- `WiFi.h` - AP and STA modes
- `WebServer.h` - HTTP server
- `RTClib` - DS1307 clock (Phase 2)
- `HTTPClient.h` - API requests (Phase 3)
- `ArduinoJson` - JSON parsing (Phase 3)
- `Preferences.h` - NVS storage for WiFi credentials (Phase 3)
