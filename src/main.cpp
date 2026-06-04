#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <WebServer.h>
#include <MD_Parola.h>
#include <MD_MAX72xx.h>
#include <SPI.h>
#include <RTClib.h>

// --- Pin Configuration for M5Stamp S3 ---
#define DATA_PIN  7
#define CLK_PIN   5
#define CS_PIN    6

// --- I2C for RTC ---
#define I2C_SDA   42
#define I2C_SCL   43

// --- Action Button (G0) ---
#define BTN_PIN   0

// --- Display Configuration ---
#define HARDWARE_TYPE MD_MAX72XX::FC16_HW
#define MAX_DEVICES   2

// --- WiFi AP Configuration ---
const char* AP_SSID = "PIXEL_PANIC";
const char* AP_PASS = "12345678";

// --- Objects ---
MD_Parola display = MD_Parola(HARDWARE_TYPE, DATA_PIN, CLK_PIN, CS_PIN, MAX_DEVICES);
WebServer server(80);
RTC_DS1307 rtc;

// --- RTC state ---
bool rtcFound = false;
unsigned long lastClockUpdate = 0;
char clockText[8] = "00:00";
bool colonVisible = true;

// --- Button multi-click ---
unsigned long lastClickTime = 0;
int clickCount = 0;
const unsigned long clickTimeout = 500;
bool lastBtnState = HIGH;
bool displayOff = false;

// --- Scroll speed ---
uint16_t scrollSpeed = 50;  // ms per frame (lower = faster)

// --- Cyrillic to Latin transliteration ---
// UTF-8 Cyrillic: 0xD0 0x90-0xBF = А-Я,а-п  0xD1 0x80-0x8F = р-я
void transliterate(const char* src, char* dst, size_t maxLen) {
    size_t j = 0;
    for (size_t i = 0; src[i] && j < maxLen - 1; ) {
        uint8_t c = (uint8_t)src[i];
        if (c == 0xD0 && src[i+1]) {
            uint8_t c2 = (uint8_t)src[i+1];
            const char* lat = NULL;
            // А-Я (0x90-0xAF), а-п (0xB0-0xBF)
            switch(c2) {
                case 0x90: lat="A"; break;  // А
                case 0x91: lat="B"; break;  // Б
                case 0x92: lat="V"; break;  // В
                case 0x93: lat="G"; break;  // Г
                case 0x94: lat="D"; break;  // Д
                case 0x95: lat="E"; break;  // Е
                case 0x96: lat="Zh"; break; // Ж
                case 0x97: lat="Z"; break;  // З
                case 0x98: lat="I"; break;  // И
                case 0x99: lat="J"; break;  // Й
                case 0x9A: lat="K"; break;  // К
                case 0x9B: lat="L"; break;  // Л
                case 0x9C: lat="M"; break;  // М
                case 0x9D: lat="N"; break;  // Н
                case 0x9E: lat="O"; break;  // О
                case 0x9F: lat="P"; break;  // П
                case 0xA0: lat="R"; break;  // Р
                case 0xA1: lat="S"; break;  // С
                case 0xA2: lat="T"; break;  // Т
                case 0xA3: lat="U"; break;  // У
                case 0xA4: lat="F"; break;  // Ф
                case 0xA5: lat="H"; break;  // Х
                case 0xA6: lat="C"; break;  // Ц
                case 0xA7: lat="Ch"; break; // Ч
                case 0xA8: lat="Sh"; break; // Ш
                case 0xA9: lat="Sh"; break; // Щ
                case 0xAA: lat=""; break;   // Ъ
                case 0xAB: lat="Y"; break;  // Ы
                case 0xAC: lat=""; break;   // Ь
                case 0xAD: lat="E"; break;  // Э
                case 0xAE: lat="Yu"; break; // Ю
                case 0xAF: lat="Ya"; break; // Я
                // а-п (lowercase)
                case 0xB0: lat="a"; break;  // а
                case 0xB1: lat="b"; break;  // б
                case 0xB2: lat="v"; break;  // в
                case 0xB3: lat="g"; break;  // г
                case 0xB4: lat="d"; break;  // д
                case 0xB5: lat="e"; break;  // е
                case 0xB6: lat="zh"; break; // ж
                case 0xB7: lat="z"; break;  // з
                case 0xB8: lat="i"; break;  // и
                case 0xB9: lat="j"; break;  // й
                case 0xBA: lat="k"; break;  // к
                case 0xBB: lat="l"; break;  // л
                case 0xBC: lat="m"; break;  // м
                case 0xBD: lat="n"; break;  // н
                case 0xBE: lat="o"; break;  // о
                case 0xBF: lat="p"; break;  // п
                default: lat="?"; break;
            }
            if (lat) { while (*lat && j < maxLen-1) dst[j++] = *lat++; }
            i += 2;
        } else if (c == 0xD1 && src[i+1]) {
            uint8_t c2 = (uint8_t)src[i+1];
            const char* lat = NULL;
            // р-я (0x80-0x8F)
            switch(c2) {
                case 0x80: lat="r"; break;  // р
                case 0x81: lat="s"; break;  // с
                case 0x82: lat="t"; break;  // т
                case 0x83: lat="u"; break;  // у
                case 0x84: lat="f"; break;  // ф
                case 0x85: lat="h"; break;  // х
                case 0x86: lat="c"; break;  // ц
                case 0x87: lat="ch"; break; // ч
                case 0x88: lat="sh"; break; // ш
                case 0x89: lat="sh"; break; // щ
                case 0x8A: lat=""; break;   // ъ
                case 0x8B: lat="y"; break;  // ы
                case 0x8C: lat=""; break;   // ь
                case 0x8D: lat="e"; break;  // э
                case 0x8E: lat="yu"; break; // ю
                case 0x8F: lat="ya"; break; // я
                case 0x91: lat="yo"; break; // ё
                default: lat="?"; break;
            }
            if (lat) { while (*lat && j < maxLen-1) dst[j++] = *lat++; }
            i += 2;
        } else if (c >= 0x80) {
            // other multi-byte UTF-8 - skip
            i += (c >= 0xF0) ? 4 : (c >= 0xE0) ? 3 : 2;
        } else {
            dst[j++] = src[i++];
        }
    }
    dst[j] = '\0';
}

// --- Display State ---
enum DisplayMode {
    MODE_CLOCK,
    MODE_SCROLL,
    MODE_STATIC,
    MODE_PRESET_ANIM,
    MODE_BLINK_EYES,
    MODE_LOADING
};

DisplayMode currentMode = MODE_CLOCK;
char displayText[256] = "PIXEL PANIC";
uint8_t brightness = 4;
bool newTextReady = false;
unsigned long animTimer = 0;
int animFrame = 0;
int scrollRepeat = 0;    // 0 = infinite loop, >0 = number of times
int scrollCount = 0;     // current scroll count

// --- Preset Pixel Art (8x16 = two 8x8 matrices) ---
// Each array is 16 bytes: columns left to right, bits = rows top to bottom

const uint8_t FACE_HAPPY[] = {
    0x00, 0x00, 0x24, 0x24, 0x00, 0x00, 0x42, 0x3C,
    0x3C, 0x42, 0x00, 0x00, 0x24, 0x24, 0x00, 0x00
};

const uint8_t FACE_SAD[] = {
    0x00, 0x00, 0x24, 0x24, 0x00, 0x00, 0x3C, 0x42,
    0x42, 0x3C, 0x00, 0x00, 0x24, 0x24, 0x00, 0x00
};

const uint8_t FACE_ANGRY[] = {
    0x00, 0x42, 0x24, 0x24, 0x00, 0x00, 0x3C, 0x42,
    0x42, 0x3C, 0x00, 0x00, 0x24, 0x24, 0x42, 0x00
};

const uint8_t SKULL[] = {
    0x00, 0x3C, 0x42, 0x5A, 0x42, 0x5A, 0x42, 0x3C,
    0x3C, 0x42, 0x5A, 0x42, 0x5A, 0x42, 0x3C, 0x00
};

// Blinking eyes frames
const uint8_t EYES_OPEN[] = {
    0x00, 0x00, 0x3C, 0x42, 0x42, 0x3C, 0x00, 0x00,
    0x00, 0x00, 0x3C, 0x42, 0x42, 0x3C, 0x00, 0x00
};

const uint8_t EYES_CLOSED[] = {
    0x00, 0x00, 0x00, 0x00, 0x7E, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x7E, 0x00, 0x00, 0x00
};

// --- Helper: draw raw pixel art ---
void drawPixelArt(const uint8_t* data) {
    MD_MAX72XX *mx = display.getGraphicObject();
    display.displayClear();
    for (int col = 0; col < MAX_DEVICES * 8; col++) {
        mx->setColumn(col, data[col]);
    }
    mx->update();
}

// --- Web Page HTML ---
const char HTML_PAGE[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>PIXEL PANIC</title>
<style>
*{box-sizing:border-box;margin:0;padding:0}
body{font-family:monospace;background:#111;color:#0f0;padding:16px;max-width:480px;margin:0 auto}
h1{text-align:center;font-size:24px;margin-bottom:16px;text-shadow:0 0 10px #0f0}
.section{background:#1a1a1a;border:1px solid #333;border-radius:8px;padding:12px;margin-bottom:12px}
.section h2{font-size:14px;margin-bottom:8px;color:#0a0}
input[type=text]{width:100%;padding:10px;font-size:16px;background:#000;color:#0f0;border:1px solid #0f0;border-radius:4px;font-family:monospace}
button{padding:10px 16px;font-size:14px;background:#0f0;color:#000;border:none;border-radius:4px;cursor:pointer;font-family:monospace;font-weight:bold;margin:4px}
button:active{background:#0a0}
.btn-row{display:flex;flex-wrap:wrap;gap:4px}
.preset{background:#333;color:#0f0;border:1px solid #0f0}
.preset:active{background:#0f0;color:#000}
.danger{background:#f00;color:#fff}
.danger:active{background:#a00}
input[type=range]{width:100%;margin:8px 0;accent-color:#0f0}
.status{text-align:center;font-size:12px;color:#555;margin-top:12px}
</style>
</head>
<body>
<h1>[ PIXEL PANIC ]</h1>

<div class="section">
<h2>SEND TEXT</h2>
<input type="text" id="txt" placeholder="Type message..." maxlength="200">
<div style="margin-top:8px">
<button onclick="sendText()">SCROLL</button>
<button onclick="sendStatic()">STATIC</button>
</div>
<div style="margin-top:8px">
<span style="color:#0a0;font-size:12px">REPEAT:</span>
<button class="preset" onclick="setRepeat(1)" id="r1">1x</button>
<button class="preset" onclick="setRepeat(3)" id="r3">3x</button>
<button class="preset" onclick="setRepeat(5)" id="r5">5x</button>
<button class="preset" onclick="setRepeat(0)" id="r0" style="background:#0f0;color:#000">LOOP</button>
</div>
</div>

<div class="section">
<h2>PRESETS</h2>
<div class="btn-row">
<button class="preset" onclick="preset('LOL')">LOL</button>
<button class="preset" onclick="preset('WTF')">WTF</button>
<button class="preset" onclick="preset('ERROR')">ERROR</button>
<button class="preset" onclick="preset('SUS')">SUS</button>
<button class="preset" onclick="preset('BRUH')">BRUH</button>
<button class="preset" onclick="preset('GG')">GG</button>
<button class="preset" onclick="preset('NICE')">NICE</button>
<button class="preset" onclick="preset('RIP')">RIP</button>
</div>
</div>

<div class="section">
<h2>FACES & ANIMATIONS</h2>
<div class="btn-row">
<button class="preset" onclick="face('happy')">:)</button>
<button class="preset" onclick="face('sad')">:(</button>
<button class="preset" onclick="face('angry')">&gt;:(</button>
<button class="preset" onclick="face('skull')">SKULL</button>
<button class="preset" onclick="face('eyes')">EYES</button>
<button class="preset" onclick="face('loading')">LOADING</button>
</div>
</div>

<div class="section">
<h2>PANIC MODE</h2>
<div class="btn-row">
<button class="danger" onclick="panic()">!!! PANIC !!!</button>
</div>
</div>

<div class="section">
<h2>SPEED</h2>
<input type="range" min="1" max="5" value="3" id="spd" oninput="setSpeed(this.value)">
<div style="display:flex;justify-content:space-between;font-size:10px;color:#555"><span>FAST</span><span>SLOW</span></div>
</div>

<div class="section">
<h2>BRIGHTNESS</h2>
<input type="range" min="0" max="6" value="4" id="bri" oninput="setBri(this.value)">
</div>

<div class="section">
<h2>CLOCK</h2>
<div class="btn-row">
<button class="preset" onclick="fetch('/mode?m=clock')">SHOW CLOCK</button>
</div>
<div style="margin-top:8px">
<span style="color:#0a0;font-size:12px">SET TIME:</span>
<input type="number" id="hh" min="0" max="23" placeholder="HH" style="width:60px;padding:6px;background:#000;color:#0f0;border:1px solid #0f0;font-family:monospace">
<span style="color:#0f0">:</span>
<input type="number" id="mm" min="0" max="59" placeholder="MM" style="width:60px;padding:6px;background:#000;color:#0f0;border:1px solid #0f0;font-family:monospace">
<button onclick="setTime()">SET</button>
</div>
</div>

<div class="status">Connected to PIXEL_PANIC | 192.168.4.1</div>

<script>
var repeat=0;
function sendText(){fetch('/text?msg='+encodeURIComponent(document.getElementById('txt').value)+'&mode=scroll&repeat='+repeat)}
function sendStatic(){fetch('/text?msg='+encodeURIComponent(document.getElementById('txt').value)+'&mode=static')}
function preset(p){fetch('/preset?name='+p+'&repeat='+repeat)}
function face(f){fetch('/face?name='+f)}
function panic(){fetch('/panic')}
function setBri(v){fetch('/brightness?val='+v)}
function setSpeed(v){fetch('/speed?val='+v)}
function setTime(){var h=document.getElementById('hh').value;var m=document.getElementById('mm').value;if(h!=''&&m!='')fetch('/settime?h='+h+'&m='+m)}
function setRepeat(n){
repeat=n;
['r0','r1','r3','r5'].forEach(function(id){document.getElementById(id).style.background='#333';document.getElementById(id).style.color='#0f0'});
var sel=n==0?'r0':n==1?'r1':n==3?'r3':'r5';
document.getElementById(sel).style.background='#0f0';document.getElementById(sel).style.color='#000';
}
</script>
</body>
</html>
)rawliteral";

// --- Web Handlers ---
void handleRoot() {
    server.send(200, "text/html", HTML_PAGE);
}

void handleText() {
    String msg = server.arg("msg");
    String mode = server.arg("mode");
    String rep = server.arg("repeat");
    
    if (msg.length() > 0) {
        char rawText[256];
        msg.toCharArray(rawText, sizeof(rawText));
        transliterate(rawText, displayText, sizeof(displayText));
        scrollRepeat = rep.toInt();
        scrollCount = 0;
        
        if (mode == "static") {
            currentMode = MODE_STATIC;
            display.displayClear();
            display.setTextAlignment(PA_CENTER);
            display.print(displayText);
        } else {
            currentMode = MODE_SCROLL;
            newTextReady = true;
        }
        Serial.printf("[WEB] Text: '%s' -> '%s' mode: %s repeat: %d\n", rawText, displayText, mode.c_str(), scrollRepeat);
    }
    server.send(200, "text/plain", "OK");
}

void handlePreset() {
    String name = server.arg("name");
    String rep = server.arg("repeat");
    name.toCharArray(displayText, sizeof(displayText));
    scrollRepeat = rep.toInt();
    scrollCount = 0;
    currentMode = MODE_SCROLL;
    newTextReady = true;
    Serial.printf("[WEB] Preset: %s repeat: %d\n", displayText, scrollRepeat);
    server.send(200, "text/plain", "OK");
}

void handleFace() {
    String name = server.arg("name");
    Serial.printf("[WEB] Face: %s\n", name.c_str());
    
    if (name == "happy") {
        currentMode = MODE_PRESET_ANIM;
        drawPixelArt(FACE_HAPPY);
    } else if (name == "sad") {
        currentMode = MODE_PRESET_ANIM;
        drawPixelArt(FACE_SAD);
    } else if (name == "angry") {
        currentMode = MODE_PRESET_ANIM;
        drawPixelArt(FACE_ANGRY);
    } else if (name == "skull") {
        currentMode = MODE_PRESET_ANIM;
        drawPixelArt(SKULL);
    } else if (name == "eyes") {
        currentMode = MODE_BLINK_EYES;
        animFrame = 0;
        animTimer = millis();
    } else if (name == "loading") {
        currentMode = MODE_LOADING;
        animFrame = 0;
        animTimer = millis();
    }
    server.send(200, "text/plain", "OK");
}

void handlePanic() {
    Serial.println("[WEB] PANIC MODE!");
    strcpy(displayText, "!!! PANIC !!!");
    currentMode = MODE_SCROLL;
    newTextReady = true;
    // no brightness change - USB power can't handle it
    server.send(200, "text/plain", "PANIC");
}

void handleBrightness() {
    int val = server.arg("val").toInt();
    if (val < 0) val = 0;
    if (val > 6) val = 6;  // cap at 6 for USB power safety
    brightness = val;
    display.setIntensity(brightness);
    Serial.printf("[WEB] Brightness: %d\n", brightness);
    server.send(200, "text/plain", "OK");
}

void handleSpeed() {
    int val = server.arg("val").toInt();
    // val 1=fast(20ms), 2=medium-fast(35ms), 3=normal(50ms), 4=slow(80ms), 5=very slow(120ms)
    switch(val) {
        case 1: scrollSpeed = 20; break;
        case 2: scrollSpeed = 35; break;
        case 3: scrollSpeed = 50; break;
        case 4: scrollSpeed = 80; break;
        case 5: scrollSpeed = 120; break;
        default: scrollSpeed = 50; break;
    }
    // Apply new speed to current scroll if active
    if (currentMode == MODE_SCROLL) {
        newTextReady = true;
    }
    Serial.printf("[WEB] Speed: %d (%dms)\n", val, scrollSpeed);
    server.send(200, "text/plain", "OK");
}

void handleSetTime() {
    int h = server.arg("h").toInt();
    int m = server.arg("m").toInt();
    if (h >= 0 && h <= 23 && m >= 0 && m <= 59 && rtcFound) {
        DateTime now = rtc.now();
        rtc.adjust(DateTime(now.year(), now.month(), now.day(), h, m, 0));
        Serial.printf("[WEB] Time set to %02d:%02d\n", h, m);
    }
    server.send(200, "text/plain", "OK");
}

void handleMode() {
    String m = server.arg("m");
    if (m == "clock") {
        currentMode = MODE_CLOCK;
        lastClockUpdate = 0;
        Serial.println("[WEB] Mode: CLOCK");
    }
    server.send(200, "text/plain", "OK");
}

// --- Button handling ---
void executeAction(int clicks) {
    if (clicks == 1) {
        // Switch mode: Clock -> Scroll -> Clock
        if (currentMode == MODE_CLOCK) {
            currentMode = MODE_SCROLL;
            strcpy(displayText, "PIXEL PANIC");
            newTextReady = true;
            scrollRepeat = 0;
            Serial.println("[BTN] Mode: TEXT");
        } else {
            currentMode = MODE_CLOCK;
            lastClockUpdate = 0;
            Serial.println("[BTN] Mode: CLOCK");
        }
    } else if (clicks == 2) {
        // Toggle display on/off
        displayOff = !displayOff;
        if (displayOff) {
            display.displayClear();
            display.displayShutdown(true);
            Serial.println("[BTN] Display OFF");
        } else {
            display.displayShutdown(false);
            lastClockUpdate = 0;
            Serial.println("[BTN] Display ON");
        }
    } else if (clicks == 3) {
        // Trigger PANIC without phone
        strcpy(displayText, "!!! PANIC !!!");
        currentMode = MODE_SCROLL;
        scrollRepeat = 3;
        scrollCount = 0;
        newTextReady = true;
        Serial.println("[BTN] PANIC!");
    }
}

// --- Compact clock display ---
// 3x5 pixel digits (stored as 3 columns, 5 rows, MSB=top, bit0=row0)
const uint8_t DIGITS_3x5[10][3] = {
    {0x1F, 0x11, 0x1F},  // 0
    {0x00, 0x1F, 0x00},  // 1
    {0x1D, 0x15, 0x17},  // 2
    {0x15, 0x15, 0x1F},  // 3
    {0x07, 0x04, 0x1F},  // 4
    {0x17, 0x15, 0x1D},  // 5
    {0x1F, 0x15, 0x1D},  // 6
    {0x01, 0x01, 0x1F},  // 7
    {0x1F, 0x15, 0x1F},  // 8
    {0x17, 0x15, 0x1F},  // 9
};

void drawClock(int hour, int minute, bool showColon) {
    MD_MAX72XX *mx = display.getGraphicObject();
    display.displayClear();

    int d[4] = { hour / 10, hour % 10, minute / 10, minute % 10 };

    // Layout: [3 dig][1 gap][3 dig][2 colon][3 dig][1 gap][3 dig] = 16 columns exactly
    int positions[4] = {0, 4, 9, 13};
    int colonPos = 7;

    // Center 5px height vertically in 8px matrix (offset 1 from top)
    // Columns are right-to-left in MD_MAX72XX, so mirror with (15 - x)
    for (int digit = 0; digit < 4; digit++) {
        int startCol = positions[digit];
        for (int col = 0; col < 3; col++) {
            uint8_t colData = DIGITS_3x5[d[digit]][col] << 1;
            mx->setColumn(15 - (startCol + col), colData);
        }
    }

    // Colon: two dots at rows 2 and 4 (bits 2 and 4 after shift)
    if (showColon) {
        mx->setColumn(15 - colonPos, 0x14);
    }

    mx->update();
}

// --- Animation loops ---
void animateEyes() {
    if (millis() - animTimer > 2000) {
        if (animFrame == 0) {
            drawPixelArt(EYES_CLOSED);
            animFrame = 1;
            animTimer = millis() - 1800;  // short blink
        } else {
            drawPixelArt(EYES_OPEN);
            animFrame = 0;
            animTimer = millis();
        }
    }
}

void animateLoading() {
    if (millis() - animTimer > 300) {
        MD_MAX72XX *mx = display.getGraphicObject();
        display.displayClear();
        
        int totalCols = MAX_DEVICES * 8;
        int dotPos = animFrame % totalCols;
        
        // Three dots loading pattern
        for (int i = 0; i < 3; i++) {
            int pos = (dotPos + i * 4) % totalCols;
            mx->setColumn(pos, 0x18);  // two middle pixels
        }
        mx->update();
        
        animFrame++;
        animTimer = millis();
    }
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("\n=== PIXEL PANIC - Desktop Status Indicator ===");
    Serial.println("Pins: DIN=G7, CLK=G5, CS=G6");
    Serial.println("I2C:  SDA=G42, SCL=G43");
    Serial.println("BTN:  G0 (Action)");
    Serial.println("==============================================\n");

    // Init button
    pinMode(BTN_PIN, INPUT_PULLUP);

    // Init I2C for RTC
    Wire.begin(I2C_SDA, I2C_SCL);

    // Init RTC
    if (rtc.begin()) {
        rtcFound = true;
        if (!rtc.isrunning()) {
            Serial.println("[RTC] Not running, setting compile time...");
            rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
        }
        DateTime now = rtc.now();
        Serial.printf("[RTC] Found! Time: %02d:%02d:%02d\n", now.hour(), now.minute(), now.second());
    } else {
        Serial.println("[RTC] NOT FOUND! Clock mode disabled.");
        rtcFound = false;
    }

    // Init display
    display.begin();
    display.setIntensity(brightness);
    display.displayClear();
    display.setTextAlignment(PA_LEFT);
    display.setSpeed(50);
    display.setPause(2000);

    // Start in clock mode if RTC available, otherwise scroll
    if (rtcFound) {
        currentMode = MODE_CLOCK;
        Serial.println("[DISP] Starting in CLOCK mode");
    } else {
        currentMode = MODE_SCROLL;
        strcpy(displayText, "PIXEL PANIC");
        display.displayScroll(displayText, PA_LEFT, PA_SCROLL_LEFT, scrollSpeed);
        Serial.println("[DISP] Starting in SCROLL mode (no RTC)");
    }

    // Start WiFi AP
    Serial.println("[WIFI] Starting Access Point...");
    delay(500);
    WiFi.mode(WIFI_AP);
    WiFi.setTxPower(WIFI_POWER_8_5dBm);
    WiFi.softAP(AP_SSID, AP_PASS);
    delay(500);
    
    Serial.printf("[WIFI] AP Name: %s\n", AP_SSID);
    Serial.printf("[WIFI] Password: %s\n", AP_PASS);
    Serial.printf("[WIFI] IP: %s\n", WiFi.softAPIP().toString().c_str());
    Serial.println("[WIFI] Connect phone and open http://192.168.4.1\n");

    // Setup web server routes
    server.on("/", handleRoot);
    server.on("/text", handleText);
    server.on("/preset", handlePreset);
    server.on("/face", handleFace);
    server.on("/panic", handlePanic);
    server.on("/brightness", handleBrightness);
    server.on("/speed", handleSpeed);
    server.on("/settime", handleSetTime);
    server.on("/mode", handleMode);
    server.begin();
    Serial.println("[WEB] Server started!");
    Serial.println("==============================\n");
}

void loop() {
    server.handleClient();

    // --- Button handling ---
    if (!displayOff) {
        bool btnState = digitalRead(BTN_PIN);
        if (lastBtnState == HIGH && btnState == LOW) {
            // Button pressed (active low)
            unsigned long now = millis();
            if (now - lastClickTime < clickTimeout) {
                clickCount++;
            } else {
                clickCount = 1;
            }
            lastClickTime = now;
            Serial.printf("[BTN] Click #%d\n", clickCount);
        }
        lastBtnState = btnState;

        if (clickCount > 0 && (millis() - lastClickTime > clickTimeout)) {
            executeAction(clickCount);
            clickCount = 0;
        }
    } else {
        // When display is off, any click turns it back on
        bool btnState = digitalRead(BTN_PIN);
        if (lastBtnState == HIGH && btnState == LOW) {
            displayOff = false;
            display.displayShutdown(false);
            lastClockUpdate = 0;
            Serial.println("[BTN] Display ON (wake)");
        }
        lastBtnState = btnState;
        return;
    }

    // --- Display modes ---
    switch (currentMode) {
        case MODE_CLOCK:
            if (rtcFound && (millis() - lastClockUpdate > 500)) {
                DateTime now = rtc.now();
                colonVisible = !colonVisible;
                drawClock(now.hour(), now.minute(), colonVisible);
                lastClockUpdate = millis();
            }
            break;

        case MODE_SCROLL:
            if (newTextReady) {
                display.displayClear();
                display.displayScroll(displayText, PA_LEFT, PA_SCROLL_LEFT, scrollSpeed);
                scrollCount = 0;
                newTextReady = false;
            }
            if (display.displayAnimate()) {
                scrollCount++;
                if (scrollRepeat == 0) {
                    display.displayReset();
                } else if (scrollCount < scrollRepeat) {
                    display.displayReset();
                }
            }
            break;

        case MODE_STATIC:
            break;

        case MODE_PRESET_ANIM:
            break;

        case MODE_BLINK_EYES:
            animateEyes();
            break;

        case MODE_LOADING:
            animateLoading();
            break;
    }
}
