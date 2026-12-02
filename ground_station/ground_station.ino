// ============================================================================
//  GROUND STATION  (USB powered, stays with you)
//  ESP32-WROOM  or  ESP8266 NodeMCU v3   + nRF24L01 (HW-237) + GME12864-41 OLED
//  (the same sketch builds for both; pick the board in Tools > Board)
//
//  Receives the airframe node's radio stream (200 samples/s + battery status)
//  and shows it on:
//   - the OLED  (BOOT button: tap = next page, hold = reset peaks)
//       pages: LIVE - SCOPE - TILT - HORIZ (artificial horizon) - G-MTR (g-meter)
//              - STATS - RADIO (60 s link history) - LINK (Wi-Fi, battery)
//   - Wi-Fi:  network ACCEL-xxxx (password in secrets.h) -> http://192.168.4.1
//   - Bluetooth LE:  open accel_dashboard.html in Chrome/Edge -> Connect Bluetooth
//                    (ESP32 only - the ESP8266 has no Bluetooth)
//   - USB serial CSV (t_s,x_g,y_g,z_g) at 115200 for plot_telemetry.py
//  Blue LED = packet indicator: it toggles every 5 radio packets received, so it
//  blinks fast on a clean link, slower as packets go missing, and stops on no link.
//
//  Range changes from the dashboard are relayed to the airframe over the radio;
//  any other dashboard command (e.g. "axes:-X,+Z") is relayed as text.
//
//  Wi-Fi updates (ESP8266): join ACCEL-xxxx, then upload over the network to
//  192.168.4.1 port 8266 (password = the Wi-Fi password). No USB needed.
//
//  !! ESP32 board settings:   Tools > Partition Scheme > "Huge APP (3MB No OTA/1MB SPIFFS)"
//  !! ESP8266 board settings: Tools > Board > "NodeMCU 1.0 (ESP-12E Module)"
//
//  Libraries (Library Manager): "RF24" (TMRh20), "Adafruit SSD1306",
//  "Adafruit GFX Library", "ESP Async WebServer" (ESP32Async), and
//  "Async TCP" (ESP32Async) for ESP32  /  "ESPAsyncTCP" (ESP32Async) for ESP8266
// ============================================================================
#include <Wire.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DNSServer.h>
#if defined(ESP8266)
  #include <ESP8266WiFi.h>
  #include <ESP8266mDNS.h>
  #include <ESPAsyncTCP.h>
  #define HAS_BLE 0
  // single core: no locking needed between the radio and the display
  typedef int portMUX_TYPE;
  #define portMUX_INITIALIZER_UNLOCKED 0
  #define portENTER_CRITICAL(m) do {} while (0)
  #define portEXIT_CRITICAL(m)  do {} while (0)
#else
  #include <WiFi.h>
  #include <ESPmDNS.h>
  #include <AsyncTCP.h>
  #include <BLEDevice.h>
  #include <BLEServer.h>
  #include <BLE2902.h>
  #define HAS_BLE 1
#endif
#include <ESPAsyncWebServer.h>
#if defined(ESP8266)
  #include <ArduinoOTA.h>
#endif
#include <RF24.h>          // after the web server: RF24 redefines printf_P on ESP8266
#include <math.h>
#include "radio_link.h"
#include "web_page.h"

// ---------------- Wi-Fi ----------------
#if __has_include("secrets.h")
  #include "secrets.h"                      // your own password (git-ignored)
#else
  #include "secrets.example.h"              // copy it to secrets.h and set a real password
  #warning "Using the example Wi-Fi password: copy secrets.example.h to secrets.h"
#endif
const char* AP_PASSWORD = WIFI_AP_PASSWORD; // 8+ characters, or "" for an open network
char apSsid[16];                           // ACCEL-xxxx, built from the chip ID

// ---------------- Pins ----------------
#if defined(ESP8266)   // NodeMCU v3: SPI is D5=SCK, D6=MISO, D7=MOSI
constexpr uint8_t PIN_NRF_CE   = 16;   // D0
constexpr uint8_t PIN_NRF_CSN  = 15;   // D8
constexpr uint8_t PIN_OLED_SDA = 4;    // D2
constexpr uint8_t PIN_OLED_SCL = 5;    // D1
constexpr uint8_t PIN_BUTTON   = 0;    // D3 = on-board FLASH button
constexpr uint8_t PIN_LED      = 2;    // D4 = blue LED on the ESP-12 module (lit when LOW)
constexpr bool    LED_ACTIVE_LOW = true;
#define OLED_BUS Wire
#else                  // ESP32: SPI is 18=SCK, 19=MISO, 23=MOSI (VSPI)
constexpr uint8_t PIN_NRF_CE   = 4;
constexpr uint8_t PIN_NRF_CSN  = 5;
constexpr uint8_t PIN_OLED_SDA = 25;   // OLED on its own I2C bus
constexpr uint8_t PIN_OLED_SCL = 26;
constexpr uint8_t PIN_BUTTON   = 0;    // on-board BOOT button
constexpr uint8_t PIN_LED      = 2;    // on-board blue LED
constexpr bool    LED_ACTIVE_LOW = false;
#define OLED_BUS Wire1
#endif

constexpr uint8_t  OLED_ADDR     = 0x3C;   // some modules are 0x3D
constexpr uint32_t SERIAL_BAUD   = 115200;
constexpr bool     SERIAL_STREAM = true;   // false = quiet serial, screen only

// ---------------- Shared data (radio core -> display core) ----------------
constexpr uint8_t HIST       = 78;         // scope points (x 10..87, values on the right)
constexpr uint8_t HIST_DECIM = 6;          // 200 Hz / 6 = 33 pts/s, ~2.3 s on screen

struct Shared {
  int16_t  mg[3];                          // latest X/Y/Z in milli-g
  int16_t  minMg[3], maxMg[3];
  uint16_t peakMag;                        // largest |a| seen, milli-g
  uint32_t count;                          // total samples
  uint16_t rateHz;                         // samples/s received
  uint32_t lastSampleMs;
  int16_t  hist[3][HIST];
  uint8_t  head;
};
Shared sh;

struct View {        // what the display task works from
  float g[3];        // smoothed X/Y/Z in g
  float mag;
  Shared s;
};
portMUX_TYPE shMux = portMUX_INITIALIZER_UNLOCKED;
volatile bool    resetPeaksReq = false;
volatile uint8_t rangeReq = 0;             // set by the web page, sent to the airframe

// ---------------- Radio link state ----------------
RF24 radio(PIN_NRF_CE, PIN_NRF_CSN);
volatile uint8_t  rangeG = 0;              // airframe's current range (from its packets)
volatile uint16_t linkPermille = 0;        // packets received / sent, last second
uint16_t linkHist[60];                     // link quality for each of the last 60 s
uint8_t  linkHead = 0;
volatile uint16_t airBattMv = 0;           // airframe battery
volatile uint32_t airUptime = 0;
volatile uint32_t lastPacketMs = 0;
uint8_t rangeWanted = 0;                   // pending range command until the airframe confirms
char     textCmd[32];                      // dashboard command to relay to the airframe as text
volatile uint8_t textTries = 0;            // times left to (re)load it into a radio ACK
uint8_t  lastStatusRaw[32];                // last airframe status packet, forwarded to the page
uint8_t  lastStatusLen = 0;

Adafruit_SSD1306 oled(128, 64, &OLED_BUS, -1, 400000, 400000);
bool oledOk = false;

// ---------------- Web streaming ----------------
AsyncWebServer server(80);
AsyncWebSocket ws("/ws");
DNSServer dns;

constexpr uint16_t RING = 512;             // ~2.5 s of samples waiting to be sent
int16_t  ringMg[RING][3];
uint32_t ringT[RING];
uint32_t ringWr = 0;                       // total samples written
constexpr uint16_t MAX_PER_FRAME = 64;

// Binary frames to the browser, little-endian (parsed by web_page.h):
//  type 1 (data):  u8 type=1 | u8 range_g | u16 rate_hz | u32 first_index | u32 t0_us |
//                  u16 dt_us | u16 count | u16 peak_mg | count x (i16 x, i16 y, i16 z) milli-g
//  type 2 (link):  u8 type=2 | u8 link_up | u16 quality_permille | u16 batt_mv | u16 rx_hz | u32 air_uptime_s
constexpr uint8_t FRAME_HDR = 18;

// ============================================================================
//  Drawing helpers
// ============================================================================
constexpr uint8_t NPAGES = 8;
const char* const PAGE_TITLES[NPAGES] = {"LIVE", "SCOPE", "TILT", "HORIZ", "G-MTR", "STATS", "RADIO", "LINK"};

// align: 0 = left, 1 = centre, 2 = right edge at x
void text(int x, int y, const char* s, uint8_t size = 1, uint8_t align = 0,
          uint16_t fg = SSD1306_WHITE, int bg = -1) {
  int w = strlen(s) * 6 * size;
  if (align == 1) x -= w / 2;
  if (align == 2) x -= w - 1;
  oled.setTextSize(size);
  if (bg < 0) oled.setTextColor(fg); else oled.setTextColor(fg, (uint16_t)bg);
  oled.setCursor(x, y);
  oled.print(s);
}

void dottedH(int x0, int x1, int y, int step = 2) {
  for (int x = x0; x <= x1; x += step) oled.drawPixel(x, y, SSD1306_WHITE);
}

void header(uint8_t page, bool live) {
  oled.fillRect(0, 0, 128, 10, SSD1306_WHITE);
  text(3, 1, PAGE_TITLES[page], 1, 0, SSD1306_BLACK);
  // heartbeat: small blinking block while data is flowing
  if (live && (millis() / 250) % 2) oled.fillRect(38, 3, 3, 4, SSD1306_BLACK);
  for (uint8_t i = 0; i < NPAGES; i++) {
    int x = 123 - (NPAGES - 1 - i) * 7;
    if (i == page) oled.fillRect(x - 2, 2, 5, 6, SSD1306_BLACK);
    else           oled.drawPixel(x, 5, SSD1306_BLACK);
  }
}

// Centre-zero bar gauge. g is the value, fs the full-scale value.
void barGauge(int x, int y, int w, int h, float g, float fs) {
  int c = x + w / 2, half = w / 2 - 2;
  oled.drawRect(x, y, w, h, SSD1306_WHITE);
  int len = (int)constrain(g / fs * half, -half, half);
  if (len > 0)      oled.fillRect(c, y + 2, len, h - 4, SSD1306_WHITE);
  else if (len < 0) oled.fillRect(c + len, y + 2, -len, h - 4, SSD1306_WHITE);
  oled.drawFastVLine(c, y - 1, h + 2, SSD1306_WHITE);
  for (int k = -1; k <= 1; k += 2) {                 // ticks at +/- half scale
    oled.drawPixel(c + k * half / 2, y - 1, SSD1306_WHITE);
    oled.drawPixel(c + k * half / 2, y + h, SSD1306_WHITE);
  }
  if (fabsf(g) > fs) {                               // over-range arrow
    int ax = g > 0 ? x + w - 3 : x + 2;
    oled.fillRect(ax, y + 1, 1, h - 2, SSD1306_BLACK);
  }
}

void toast(const char* msg) {
  int w = strlen(msg) * 6 + 14, x = (128 - w) / 2, y = 26;
  oled.fillRoundRect(x - 2, y - 2, w + 4, 18, 5, SSD1306_BLACK);
  oled.fillRoundRect(x, y, w, 14, 4, SSD1306_WHITE);
  text(64, y + 3, msg, 1, 1, SSD1306_BLACK);
}

// ============================================================================
//  Pages
// ============================================================================
void pageLive(const View& v) {
  const char axis[3] = {'X', 'Y', 'Z'};
  char buf[12];
  for (uint8_t i = 0; i < 3; i++) {
    int y = 14 + i * 11;
    buf[0] = axis[i]; buf[1] = 0;
    text(0, y, buf);
    barGauge(9, y, 83, 7, v.g[i], 2.0f);
    snprintf(buf, sizeof(buf), "%+.2f", v.g[i]);
    text(127, y, buf, 1, 2);
  }
  dottedH(0, 127, 47);
  text(0, 53, "|a|");
  snprintf(buf, sizeof(buf), "%.2f", v.mag);
  text(21, 50, buf, 2);
  text(21 + strlen(buf) * 12, 57, "g");
  oled.drawFastVLine(84, 50, 14, SSD1306_WHITE);
  text(90, 50, "PEAK");
  snprintf(buf, sizeof(buf), "%.2fg", v.s.peakMag / 1000.0f);
  text(90, 57, buf);
}

void pageScope(const View& v) {
  const char axis[3] = {'X', 'Y', 'Z'};
  char buf[12];
  for (uint8_t a = 0; a < 3; a++) {
    int top = 11 + a * 18, h = 15;
    // autoscale to the visible window
    int16_t lo = 32767, hi = -32768;
    for (uint8_t k = 0; k < HIST; k++) {
      int16_t val = v.s.hist[a][k];
      lo = min(lo, val); hi = max(hi, val);
    }
    int mid = (lo + hi) / 2, span = max(hi - lo, 100);   // at least 0.1 g span
    lo = mid - span / 2 - span / 10; span += span / 5;
    int px = -1, py = 0;
    for (uint8_t k = 0; k < HIST; k++) {
      int16_t val = v.s.hist[a][(v.s.head + k) % HIST];
      int x = 10 + k;
      int y = top + h - (int)((long)(val - lo) * h / span);
      y = constrain(y, top, top + h);
      if (px >= 0) oled.drawLine(px, py, x, y, SSD1306_WHITE);
      px = x; py = y;
    }
    if (a < 2) dottedH(0, 127, top + h + 2, 3);
    oled.drawFastVLine(91, top, h + 1, SSD1306_WHITE);
    // axis tag and live value
    oled.fillRect(0, top + 3, 8, 9, SSD1306_WHITE);
    buf[0] = axis[a]; buf[1] = 0;
    text(1, top + 4, buf, 1, 0, SSD1306_BLACK);
    snprintf(buf, sizeof(buf), "%+.2f", v.g[a]);
    text(127, top + 4, buf, 1, 2);
  }
}

void pageTilt(const View& v) {
  const int cx = 31, cy = 37, R = 25;
  float pitch = bodyPitch(v), roll = bodyRoll(v);

  oled.drawCircle(cx, cy, R, SSD1306_WHITE);
  oled.drawCircle(cx, cy, R / 3, SSD1306_WHITE);
  for (int d = -R + 2; d <= R - 2; d += 3) {
    oled.drawPixel(cx + d, cy, SSD1306_WHITE);
    oled.drawPixel(cx, cy + d, SSD1306_WHITE);
  }
  // bubble: 45 degrees = edge of the vial
  float bx = -roll / 45.0f, by = -pitch / 45.0f;   // the bubble floats to the high side
  float r = sqrtf(bx * bx + by * by);
  if (r > 1) { bx /= r; by /= r; }
  int px = cx + (int)(bx * (R - 6)), py = cy + (int)(by * (R - 6));
  oled.fillCircle(px, py, 5, SSD1306_BLACK);
  oled.fillCircle(px, py, 4, SSD1306_WHITE);
  oled.drawPixel(px - 2, py - 2, SSD1306_BLACK);     // highlight

  char buf[8];
  text(66, 13, "PITCH");
  snprintf(buf, sizeof(buf), "%+d", (int)lroundf(pitch));
  text(66, 22, buf, 2);
  oled.setTextSize(1); oled.setCursor(66 + strlen(buf) * 12, 22); oled.write(0xF8);

  text(66, 41, "ROLL");
  snprintf(buf, sizeof(buf), "%+d", (int)lroundf(roll));
  text(66, 50, buf, 2);
  oled.setTextSize(1); oled.setCursor(66 + strlen(buf) * 12, 50); oled.write(0xF8);

  if (fabsf(pitch) < 1.0f && fabsf(roll) < 1.0f) {
    oled.fillRoundRect(103, 12, 25, 10, 2, SSD1306_WHITE);
    text(106, 13, "LVL", 1, 0, SSD1306_BLACK);
  }
}

void pageStats(const View& v) {
  const char axis[3] = {'X', 'Y', 'Z'};
  char buf[16];
  text(58, 13, "MIN", 1, 2);
  text(94, 13, "MAX", 1, 2);
  text(127, 13, "P-P", 1, 2);
  dottedH(0, 127, 22);
  for (uint8_t i = 0; i < 3; i++) {
    int y = 25 + i * 9;
    buf[0] = axis[i]; buf[1] = 0;
    text(0, y, buf);
    bool valid = v.s.count > 0;
    snprintf(buf, sizeof(buf), "%+.2f", valid ? v.s.minMg[i] / 1000.0f : 0.0f);
    text(58, y, buf, 1, 2);
    snprintf(buf, sizeof(buf), "%+.2f", valid ? v.s.maxMg[i] / 1000.0f : 0.0f);
    text(94, y, buf, 1, 2);
    snprintf(buf, sizeof(buf), "%.2f", valid ? (v.s.maxMg[i] - v.s.minMg[i]) / 1000.0f : 0.0f);
    text(127, y, buf, 1, 2);
  }
  dottedH(0, 127, 52);
  snprintf(buf, sizeof(buf), "PK%.2fg", v.s.peakMag / 1000.0f);
  text(0, 56, buf);
  snprintf(buf, sizeof(buf), "%uHz", v.s.rateHz);
  text(66, 56, buf, 1, 1);
  uint32_t t = millis() / 1000;
  snprintf(buf, sizeof(buf), "%lu:%02lu:%02lu", (unsigned long)(t / 3600),
           (unsigned long)(t / 60 % 60), (unsigned long)(t % 60));
  text(127, 56, buf, 1, 2);
}

#if HAS_BLE
extern volatile bool bleConnected;
#else
extern bool bleConnected;
#endif

// body axes: X forward, Y right, Z up. Nose up = +pitch, right wing down = +roll
float bodyPitch(const View& v) { return atan2f(v.g[0], sqrtf(v.g[1] * v.g[1] + v.g[2] * v.g[2])) * 57.2958f; }
float bodyRoll(const View& v)  { return atan2f(-v.g[1], v.g[2]) * 57.2958f; }

// ---- HORIZ: artificial horizon with a dithered ground, pitch ladder and roll pointer ----
void pageHorizon(const View& v) {
  const int cx = 64, cy = 37, top = 11;
  const float ppd = 1.1f;                                  // pixels per degree of pitch
  float pitch = bodyPitch(v), roll = bodyRoll(v);
  float a = roll * 0.0174533f, c = cosf(a), sn = sinf(a);
  float off = pitch * ppd;
  float hx = cx + off * sn, hy = cy + off * c;             // a point on the horizon line
  // ground: every other pixel below the horizon (checkerboard dither)
  for (int y = top; y < 64; y++)
    for (int x = (y & 1); x < 128; x += 2)
      if ((x - hx) * sn + (y - hy) * c > 0) oled.drawPixel(x, y, SSD1306_WHITE);
  // horizon line
  oled.drawLine(hx - 140 * c, hy + 140 * sn, hx + 140 * c, hy - 140 * sn, SSD1306_WHITE);
  // pitch ladder at +-10 / +-20 degrees
  for (int pd = -20; pd <= 20; pd += 10) {
    if (!pd) continue;
    float lx = hx - sn * pd * ppd, ly = hy - c * pd * ppd;
    float half = (pd % 20 == 0) ? 13 : 7;
    if (ly < top + 2 || ly > 62) continue;
    oled.drawLine(lx - half * c, ly + half * sn, lx + half * c, ly - half * sn, SSD1306_INVERSE);
  }
  // sky pointer: turns with the horizon, always points "up" in the world
  float px = cx - 20 * sn, py = cy - 20 * c;
  oled.fillTriangle(px, py, px - 3 * c - 3 * sn, py + 3 * sn - 3 * c, px + 3 * c - 3 * sn, py - 3 * sn - 3 * c, SSD1306_INVERSE);
  // fixed aircraft symbol (black outline so it shows on sky and ground)
  oled.fillRect(cx - 27, cy - 1, 19, 3, SSD1306_BLACK);
  oled.fillRect(cx + 8, cy - 1, 19, 3, SSD1306_BLACK);
  oled.drawFastHLine(cx - 26, cy, 17, SSD1306_WHITE);
  oled.drawFastHLine(cx + 9, cy, 17, SSD1306_WHITE);
  oled.fillRect(cx - 10, cy, 3, 5, SSD1306_BLACK); oled.drawFastVLine(cx - 9, cy, 4, SSD1306_WHITE);
  oled.fillRect(cx + 8, cy, 3, 5, SSD1306_BLACK);  oled.drawFastVLine(cx + 9, cy, 4, SSD1306_WHITE);
  oled.fillCircle(cx, cy, 3, SSD1306_BLACK);
  oled.drawCircle(cx, cy, 2, SSD1306_WHITE);
  // readouts in black boxes
  char buf[12];
  snprintf(buf, sizeof(buf), "P%+d", (int)lroundf(pitch));
  oled.fillRect(0, 54, 6 * strlen(buf) + 3, 10, SSD1306_BLACK);
  text(1, 55, buf);
  snprintf(buf, sizeof(buf), "R%+d", (int)lroundf(roll));
  oled.fillRect(126 - 6 * strlen(buf), 54, 6 * strlen(buf) + 2, 10, SSD1306_BLACK);
  text(127, 55, buf, 1, 2);
}

// ---- G-MTR: cockpit-style g-meter with peak marker and auto scale ----
void pageGMeter(const View& v) {
  const int cx = 64, cy = 60, R = 46;
  const float PI_F = 3.14159265f;
  float peak = v.s.peakMag / 1000.0f;
  float maxG = 16;
  const float scales[] = {2, 4, 8, 16};
  for (float sc : scales) if (peak * 1.1f <= sc && v.mag * 1.1f <= sc) { maxG = sc; break; }
  auto ang = [&](float g) { return PI_F * (1.0f - constrain(g / maxG, 0.0f, 1.0f)); };
  // arc
  for (int i = 0; i < 48; i++) {
    float a0 = PI_F * (1 - i / 48.0f), a1 = PI_F * (1 - (i + 1) / 48.0f);
    oled.drawLine(cx + R * cosf(a0), cy - R * sinf(a0), cx + R * cosf(a1), cy - R * sinf(a1), SSD1306_WHITE);
  }
  // ticks + labels
  for (int k = 0; k <= 8; k++) {
    float a = PI_F * (1 - k / 8.0f), ca = cosf(a), sa = sinf(a);
    int len = (k % 2 == 0) ? 7 : 4;
    oled.drawLine(cx + R * ca, cy - R * sa, cx + (R - len) * ca, cy - (R - len) * sa, SSD1306_WHITE);
    if (k % 2 == 0 && k != 0 && k != 8) {      // ends are labelled by the corner text
      char lb[4];
      snprintf(lb, sizeof(lb), "%d", (int)(maxG * k / 8));
      text(cx + (R - 14) * ca, cy - (R - 14) * sa - 3, lb, 1, 1);
    }
  }
  // the 1 g reference (resting) as a dotted spoke
  float a1g = ang(1.0f);
  for (int r = 10; r < R - 8; r += 3) oled.drawPixel(cx + r * cosf(a1g), cy - r * sinf(a1g), SSD1306_WHITE);
  // peak marker outside the arc
  float ap = ang(peak);
  oled.fillTriangle(cx + (R + 1) * cosf(ap), cy - (R + 1) * sinf(ap),
                    cx + (R + 5) * cosf(ap + 0.06f), cy - (R + 5) * sinf(ap + 0.06f),
                    cx + (R + 5) * cosf(ap - 0.06f), cy - (R + 5) * sinf(ap - 0.06f), SSD1306_WHITE);
  // needle (2 px) + hub
  float an = ang(v.mag), ca = cosf(an), sa = sinf(an);
  oled.drawLine(cx, cy, cx + (R - 6) * ca, cy - (R - 6) * sa, SSD1306_WHITE);
  oled.drawLine(cx + sa, cy + ca, cx + (R - 6) * ca + sa, cy - (R - 6) * sa + ca, SSD1306_WHITE);
  oled.fillCircle(cx, cy, 5, SSD1306_WHITE);
  oled.fillCircle(cx, cy, 2, SSD1306_BLACK);
  // digital window
  char buf[12];
  snprintf(buf, sizeof(buf), "%.2f", v.mag);
  int w = strlen(buf) * 12 + 6;
  oled.fillRoundRect(cx - w / 2, 27, w, 19, 3, SSD1306_BLACK);
  oled.drawRoundRect(cx - w / 2, 27, w, 19, 3, SSD1306_WHITE);
  text(cx + 1, 29, buf, 2, 1);
  snprintf(buf, sizeof(buf), "PK%.1f", peak);
  text(0, 13, buf);                          // top corners: clear of the arc
  snprintf(buf, sizeof(buf), "/%dg", (int)maxG);
  text(127, 13, buf, 1, 2);
}

// ---- RADIO: link quality for the last 60 seconds ----
void pageRadio(const View& v) {
  char buf[24];
  bool up = millis() - lastPacketMs < 1000;
  uint16_t q = up ? linkPermille : 0;
  if (up) snprintf(buf, sizeof(buf), "%u.%u%%", q / 10, q % 10);
  else    snprintf(buf, sizeof(buf), "LOST");
  text(0, 13, buf, 2);
  snprintf(buf, sizeof(buf), "%u pkt/s", (unsigned)(v.s.rateHz / SAMPLES_PER_PKT));
  text(127, 13, buf, 1, 2);
  if (airBattMv) snprintf(buf, sizeof(buf), "air %.2fV", airBattMv / 1000.0f);
  else           snprintf(buf, sizeof(buf), "air bat n/a");
  text(127, 22, buf, 1, 2);
  // graph: 60 bars (oldest left), 100% and 50% guides
  const int gx = 4, gy = 33, gh = 29;
  for (int x = gx; x < gx + 120; x += 3) { oled.drawPixel(x, gy, SSD1306_WHITE); oled.drawPixel(x, gy + gh / 2, SSD1306_WHITE); }
  oled.drawFastHLine(gx, gy + gh, 120, SSD1306_WHITE);
  for (int i = 0; i < 60; i++) {
    uint16_t val = linkHist[(linkHead + i) % 60];
    int h = (int)((long)val * gh / 1000);
    if (h > 0) oled.fillRect(gx + i * 2, gy + gh - h, 1, h, SSD1306_WHITE);
    else       oled.drawPixel(gx + i * 2, gy + gh - 1, SSD1306_WHITE);
  }
  oled.drawFastVLine(gx - 2, gy, gh + 1, SSD1306_WHITE);
}

void pageWifi(const View& v) {
  char buf[24];
  uint32_t now = millis();
  bool up = now - lastPacketMs < 1000;

  // radio quality: 5 signal bars + percent
  text(0, 13, "RADIO");
  int q = up ? linkPermille : 0;
  for (int i = 0; i < 5; i++) {
    int h = 2 + i * 2, x = 42 + i * 5;
    if (q >= (i + 1) * 180) oled.fillRect(x, 20 - h, 3, h, SSD1306_WHITE);
    else                    oled.drawPixel(x + 1, 19, SSD1306_WHITE);
  }
  if (up) snprintf(buf, sizeof(buf), "%u.%u%%", q / 10, q % 10);
  else    snprintf(buf, sizeof(buf), "NO SIGNAL");
  text(127, 13, buf, 1, 2);

  // airframe battery: icon + volts (1S or 2S LiPo detected from the voltage)
  text(0, 24, "BATT");
  float vb = airBattMv / 1000.0f;
  float lo = vb > 5.0f ? 6.6f : 3.3f, hi = vb > 5.0f ? 8.4f : 4.2f;
  float frac = constrain((vb - lo) / (hi - lo), 0.0f, 1.0f);
  oled.drawRect(42, 24, 24, 8, SSD1306_WHITE);
  oled.fillRect(66, 26, 2, 4, SSD1306_WHITE);
  if (airBattMv) oled.fillRect(44, 26, (int)(20 * frac + 0.5f), 4, SSD1306_WHITE);
  if (airBattMv) snprintf(buf, sizeof(buf), "%.2fV", vb); else snprintf(buf, sizeof(buf), "n/a");
  text(127, 24, buf, 1, 2);

  // airframe range + uptime
  snprintf(buf, sizeof(buf), "RANGE \xF1%ug", (unsigned)rangeG);
  text(0, 35, rangeG ? buf : "RANGE --");
  uint32_t t = airUptime;
  snprintf(buf, sizeof(buf), "up %lu:%02lu", (unsigned long)(t / 60), (unsigned long)(t % 60));
  text(127, 35, buf, 1, 2);

  dottedH(0, 127, 45);
  text(0, 49, apSsid);
  snprintf(buf, sizeof(buf), "web %u", (unsigned)ws.count());
  text(127, 49, buf, 1, 2);
  snprintf(buf, sizeof(buf), "pw %s", AP_PASSWORD[0] ? AP_PASSWORD : "(open)");
  text(0, 57, buf);
  text(127, 57, HAS_BLE ? (bleConnected ? "BT on" : "BT --") : "", 1, 2);
}

void splash() {
  for (int p = 0; p <= 100; p += 5) {
    oled.clearDisplay();
    // three-axis logo
    const int ox = 12, oy = 24;
    oled.drawLine(ox, oy, ox, oy - 15, SSD1306_WHITE);            // Z
    oled.drawLine(ox - 2, oy - 13, ox, oy - 15, SSD1306_WHITE);
    oled.drawLine(ox + 2, oy - 13, ox, oy - 15, SSD1306_WHITE);
    oled.drawLine(ox, oy, ox + 14, oy, SSD1306_WHITE);            // X
    oled.drawLine(ox + 12, oy - 2, ox + 14, oy, SSD1306_WHITE);
    oled.drawLine(ox + 12, oy + 2, ox + 14, oy, SSD1306_WHITE);
    oled.drawLine(ox, oy, ox - 7, oy + 6, SSD1306_WHITE);         // Y
    oled.fillCircle(ox, oy, 1, SSD1306_WHITE);

    text(72, 8, "ACCEL", 2, 1);
    dottedH(38, 106, 27, 2);
    text(64, 33, "GROUND  STATION", 1, 1);
    oled.drawRoundRect(14, 48, 100, 9, 4, SSD1306_WHITE);
    oled.fillRoundRect(16, 50, max(4, p * 96 / 100), 5, 2, SSD1306_WHITE);
    oled.display();
    delay(25);
  }
}

void screenMessage(const char* l1, const char* l2, const char* l3) {
  oled.clearDisplay();
  oled.fillRect(0, 0, 128, 10, SSD1306_WHITE);
  text(64, 1, "! HARDWARE !", 1, 1, SSD1306_BLACK);
  text(64, 20, l1, 1, 1);
  text(64, 32, l2, 1, 1);
  text(64, 46, l3, 1, 1);
  oled.display();
}

// ============================================================================
//  Display: one frame per call (own task on ESP32 core 0, from loop() on ESP8266)
// ============================================================================
void displayStep() {
  static View v;
  static uint8_t page = 0;
  static bool btnPrev = false, longFired = false;
  static uint32_t btnDown = 0, toastUntil = 0;
  static const char* toastMsg = nullptr;
  static bool first = true;
  {
    uint32_t now = millis();

    // --- button: short = next page, long = reset peaks ---
    bool btn = digitalRead(PIN_BUTTON) == LOW;
    if (btn && !btnPrev) { btnDown = now; longFired = false; }
    if (btn && !longFired && now - btnDown > 800) {
      longFired = true;
      resetPeaksReq = true;
      toastMsg = "PEAKS RESET"; toastUntil = now + 1200;
    }
    if (!btn && btnPrev && !longFired && now - btnDown > 30) page = (page + 1) % NPAGES;
    btnPrev = btn;

    // --- snapshot shared data ---
    portENTER_CRITICAL(&shMux);
    memcpy(&v.s, &sh, sizeof(Shared));
    portEXIT_CRITICAL(&shMux);

    // --- smooth the numbers so they're readable ---
    for (uint8_t i = 0; i < 3; i++) {
      float g = v.s.mg[i] / 1000.0f;
      v.g[i] = first ? g : v.g[i] + 0.35f * (g - v.g[i]);
    }
    first = false;
    v.mag = sqrtf(v.g[0] * v.g[0] + v.g[1] * v.g[1] + v.g[2] * v.g[2]);
    bool live = v.s.count > 0 && now - v.s.lastSampleMs < 500;

    oled.clearDisplay();
    switch (page) {
      case 0: pageLive(v);  break;
      case 1: pageScope(v); break;
      case 2: pageTilt(v);  break;
      case 3: pageHorizon(v); break;
      case 4: pageGMeter(v);  break;
      case 5: pageStats(v);   break;
      case 6: pageRadio(v);   break;
      case 7: pageWifi(v);    break;
    }
    header(page, live);                // drawn last: covers anything a page spilled upward
    if (!live) toast("NO SIGNAL");
    else if (toastMsg && now < toastUntil) toast(toastMsg);
    oled.display();
  }
}

#if !defined(ESP8266)
void displayTask(void*) {
  for (;;) {
    displayStep();
    vTaskDelay(pdMS_TO_TICKS(30));   // ~25-30 fps
  }
}
#endif

// ============================================================================
//  Stats
// ============================================================================
void resetStats() {
  for (uint8_t i = 0; i < 3; i++) { sh.minMg[i] = 32767; sh.maxMg[i] = -32768; }
  sh.peakMag = 0;
}

// ============================================================================
//  Commands (from the web page over Wi-Fi or Bluetooth)
// ============================================================================
// Called from the network/Bluetooth tasks: only set flags, loop() applies them.
void handleCommand(const char* cmd) {
  if (!strcmp(cmd, "reset")) resetPeaksReq = true;
  else if (!strncmp(cmd, "range:", 6)) {
    int r = atoi(cmd + 6);
    if (r == 2 || r == 4 || r == 8 || r == 16) rangeReq = r;
  } else if (strlen(cmd) <= 30) {          // anything else: pass it on to the airframe
    textTries = 0;
    strncpy(textCmd, cmd, sizeof(textCmd) - 1);
    textCmd[sizeof(textCmd) - 1] = 0;
    textTries = 3;                         // commands are idempotent, so resend a few times
  }
}

// Builds one binary frame (format above) from n ring samples starting at `first`.
size_t buildFrame(uint8_t* buf, uint32_t first, uint16_t n, uint16_t rateHz, uint16_t peakMg) {
  uint32_t t0 = ringT[first % RING], t1 = ringT[(first + n - 1) % RING];
  uint16_t dt = n > 1 ? (uint16_t)((t1 - t0) / (n - 1)) : 0;
  uint8_t* p = buf;
  *p++ = 1;
  *p++ = rangeG;
  memcpy(p, &rateHz, 2); p += 2;
  memcpy(p, &first, 4);  p += 4;
  memcpy(p, &t0, 4);     p += 4;
  memcpy(p, &dt, 2);     p += 2;
  memcpy(p, &n, 2);      p += 2;
  memcpy(p, &peakMg, 2); p += 2;
  for (uint16_t i = 0; i < n; i++) { memcpy(p, ringMg[(first + i) % RING], 6); p += 6; }
  return p - buf;
}

// ============================================================================
//  Wi-Fi + web server
// ============================================================================
uint32_t wsSent = 0;

void onWsEvent(AsyncWebSocket*, AsyncWebSocketClient* client, AwsEventType type,
               void* arg, uint8_t* data, size_t len) {
  if (type == WS_EVT_CONNECT) {
    client->setCloseClientOnQueueFull(false);
    return;
  }
  if (type != WS_EVT_DATA) return;
  AwsFrameInfo* info = (AwsFrameInfo*)arg;
  if (!info->final || info->index != 0 || info->len != len || info->opcode != WS_TEXT) return;
  char cmd[24];
  size_t n = min(len, sizeof(cmd) - 1);
  memcpy(cmd, data, n);
  cmd[n] = 0;
  handleCommand(cmd);
}

void wifiBegin() {
  WiFi.mode(WIFI_AP);
  WiFi.softAP(apSsid, AP_PASSWORD[0] ? AP_PASSWORD : nullptr);
  // Note: Wi-Fi modem sleep must stay ON while Bluetooth is running (radio sharing).
  IPAddress ip = WiFi.softAPIP();

  dns.start(53, "*", ip);                                // any name -> the ESP32
  MDNS.begin("accel");                                   // also http://accel.local

  ws.onEvent(onWsEvent);
  server.addHandler(&ws);
  server.on("/", HTTP_GET, [](AsyncWebServerRequest* r) {
    r->send(200, "text/html", (const uint8_t*)INDEX_HTML, strlen_P(INDEX_HTML));
  });
  server.onNotFound([](AsyncWebServerRequest* r) {        // phone "sign-in" checks land here
    r->redirect("http://192.168.4.1/");
  });
  server.begin();
#if defined(ESP8266)
  ArduinoOTA.setHostname("accel-ground");
  if (AP_PASSWORD[0]) ArduinoOTA.setPassword(AP_PASSWORD);
  ArduinoOTA.begin();
#endif
  Serial.printf("# Wi-Fi \"%s\" (password %s) -> http://%s\n", apSsid,
                AP_PASSWORD[0] ? AP_PASSWORD : "none", ip.toString().c_str());
}

void streamWifi(uint16_t rateHz, uint16_t peakMg) {
  if (ws.count() == 0) { wsSent = ringWr; return; }
  uint32_t pending = ringWr - wsSent;
  if (pending > RING) { wsSent = ringWr - RING; pending = RING; }      // fell behind: skip ahead
  static uint8_t buf[FRAME_HDR + MAX_PER_FRAME * 6];
  while (pending > 0) {
    uint16_t n = pending > MAX_PER_FRAME ? MAX_PER_FRAME : pending;
    size_t len = buildFrame(buf, wsSent, n, rateHz, peakMg);
    if (ws.availableForWriteAll()) ws.binaryAll(buf, len);            // else drop: stay real-time
    wsSent += n;
    pending -= n;
  }
}

#if HAS_BLE
// ============================================================================
//  Bluetooth LE  (Web Bluetooth in Chrome/Edge: open accel_dashboard.html)
// ============================================================================
// Same binary frames as Wi-Fi, sent as notifications on BLE_DATA_UUID.
// Text commands ("reset", "range:16") are written to BLE_CMD_UUID.
#define BLE_SVC_UUID  "a5c0e1a0-7b1d-4c3a-9b1e-acce1e000001"
#define BLE_DATA_UUID "a5c0e1a0-7b1d-4c3a-9b1e-acce1e000002"
#define BLE_CMD_UUID  "a5c0e1a0-7b1d-4c3a-9b1e-acce1e000003"

BLECharacteristic* bleData = nullptr;
volatile bool     bleConnected = false;
volatile uint16_t bleMtu = 23;
uint32_t bleSent = 0;

class BleServerCb : public BLEServerCallbacks {
  void onConnect(BLEServer*) override { bleConnected = true; bleMtu = 23; }
  void onDisconnect(BLEServer*) override {
    bleConnected = false;
    BLEDevice::startAdvertising();                       // let the PC reconnect
  }
  void onMtuChanged(BLEServer*, esp_ble_gatts_cb_param_t* param) override {
    bleMtu = param->mtu.mtu;
  }
};

class BleCmdCb : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic* c) override {
    String v = c->getValue();
    handleCommand(v.c_str());
  }
};

void bleBegin() {
  BLEDevice::init(apSsid);                               // same name as the Wi-Fi network
  BLEDevice::setMTU(247);
  BLEServer* srv = BLEDevice::createServer();
  srv->setCallbacks(new BleServerCb());
  BLEService* svc = srv->createService(BLE_SVC_UUID);
  bleData = svc->createCharacteristic(BLE_DATA_UUID, BLECharacteristic::PROPERTY_NOTIFY);
  bleData->addDescriptor(new BLE2902());
  BLECharacteristic* cmd = svc->createCharacteristic(
      BLE_CMD_UUID, BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_NR);
  cmd->setCallbacks(new BleCmdCb());
  svc->start();
  BLEAdvertising* adv = BLEDevice::getAdvertising();
  adv->setScanResponse(true);
  BLEDevice::startAdvertising();
  Serial.printf("# Bluetooth LE advertising as \"%s\"\n", apSsid);
}

void streamBle(uint16_t rateHz, uint16_t peakMg) {
  if (!bleConnected) { bleSent = ringWr; return; }
  // Samples per notification are limited by the negotiated MTU (PC usually gives 247+).
  int room = (int)bleMtu - 3 - FRAME_HDR;
  uint16_t perFrame = room >= 6 ? min(room / 6, 32) : 0;
  if (perFrame < 2) { bleSent = ringWr; return; }      // MTU not negotiated yet
  uint32_t pending = ringWr - bleSent;
  if (pending > RING) { bleSent = ringWr - RING; pending = RING; }
  static uint8_t buf[FRAME_HDR + 32 * 6];
  while (pending > 0) {
    uint16_t n = pending > perFrame ? perFrame : pending;
    size_t len = buildFrame(buf, bleSent, n, rateHz, peakMg);
    bleData->setValue(buf, len);
    bleData->notify();
    bleSent += n;
    pending -= n;
  }
}

#else   // ESP8266: no Bluetooth
bool bleConnected = false;
void bleBegin() {}
void streamBle(uint16_t, uint16_t) {}
#endif

// ============================================================================
//  Link status frame to the browser (once a second, Wi-Fi and Bluetooth)
// ============================================================================
void sendLinkFrame() {
  uint8_t b[12];
  bool up = millis() - lastPacketMs < 1000;
  uint16_t q = up ? linkPermille : 0, bat = airBattMv, hz = sh.rateHz;
  uint32_t upt = airUptime;
  b[0] = 2;
  b[1] = up;
  memcpy(b + 2, &q, 2);
  memcpy(b + 4, &bat, 2);
  memcpy(b + 6, &hz, 2);
  memcpy(b + 8, &upt, 4);
  if (ws.count() && ws.availableForWriteAll()) ws.binaryAll(b, sizeof(b));
  uint8_t r[33];                             // type 3 = raw airframe status (axes, battery...)
  if (lastStatusLen) {
    r[0] = 3;
    memcpy(r + 1, lastStatusRaw, lastStatusLen);
    if (ws.count() && ws.availableForWriteAll()) ws.binaryAll(r, 1 + lastStatusLen);
  }
#if HAS_BLE
  if (bleConnected && bleMtu >= 15) { bleData->setValue(b, sizeof(b)); bleData->notify(); }
  if (bleConnected && lastStatusLen && bleMtu >= 3 + 1 + lastStatusLen) {
    bleData->setValue(r, 1 + lastStatusLen); bleData->notify();
  }
#endif
}

// ============================================================================
//  Setup / radio loop (core 1)
// ============================================================================
void setup() {
  Serial.begin(SERIAL_BAUD);
  delay(300);
  Serial.println("# Ground station: nRF24 + OLED + Wi-Fi + Bluetooth");
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  pinMode(PIN_LED, OUTPUT);
  digitalWrite(PIN_LED, LED_ACTIVE_LOW ? HIGH : LOW);   // off

  memset(&sh, 0, sizeof(sh));
  resetStats();

  // OLED on its own bus
#if defined(ESP8266)
  Wire.begin(PIN_OLED_SDA, PIN_OLED_SCL);
  Wire.setClock(400000);
#else
  Wire1.begin(PIN_OLED_SDA, PIN_OLED_SCL, 400000);
#endif
  oledOk = oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR, true, false);
  if (oledOk) {
    oled.cp437(true);
    splash();
  } else {
    Serial.println("# OLED not found on GPIO25/26 @0x3C - continuing without screen");
  }

  // Radio (receiver)
  while (!radio.begin() || !radio.isChipConnected()) {
    Serial.println("# nRF24 not responding - check SPI wiring, 3.3V and the capacitor");
    if (oledOk) screenMessage("nRF24 not found", "check SPI wires,", "3.3V + capacitor");
    delay(1000);
  }
  radio.setChannel(RADIO_CHANNEL);
  radio.setDataRate(RADIO_DATA_RATE);
  radio.setPALevel(RF24_PA_LOW);          // the ground station only sends short ACKs
  radio.setCRCLength(RF24_CRC_16);
  radio.enableDynamicPayloads();
  radio.enableAckPayload();
  radio.setAutoAck(true);
  radio.openReadingPipe(1, RADIO_ADDR);
  radio.startListening();
  Serial.printf("# radio listening on ch %u\n", RADIO_CHANNEL);

#if defined(ESP8266)
  snprintf(apSsid, sizeof(apSsid), "ACCEL-%04X", (unsigned)(ESP.getChipId() & 0xFFFF));
#else
  uint64_t mac = ESP.getEfuseMac();
  snprintf(apSsid, sizeof(apSsid), "ACCEL-%02X%02X", (uint8_t)(mac >> 32), (uint8_t)(mac >> 40));
#endif
  wifiBegin();
  bleBegin();
  if (SERIAL_STREAM) Serial.println("t_s,x_g,y_g,z_g");

#if !defined(ESP8266)
  if (oledOk) xTaskCreatePinnedToCore(displayTask, "oled", 6144, nullptr, 1, nullptr, 0);
#endif
}

// One accelerometer sample from the airframe -> ring buffer, OLED stats, serial
void addSample(const int16_t s[3], uint32_t tUs) {
  static int32_t acc[3] = {0, 0, 0};
  static uint8_t accN = 0;
  int32_t m2 = (int32_t)s[0] * s[0] + (int32_t)s[1] * s[1] + (int32_t)s[2] * s[2];
  uint16_t mag = (uint16_t)min(65535.0f, sqrtf((float)m2));
  for (uint8_t i = 0; i < 3; i++) acc[i] += s[i];
  accN++;

  memcpy(ringMg[ringWr % RING], s, 6);
  ringT[ringWr % RING] = tUs;
  ringWr++;

  portENTER_CRITICAL(&shMux);
  for (uint8_t i = 0; i < 3; i++) {
    sh.mg[i] = s[i];
    if (s[i] < sh.minMg[i]) sh.minMg[i] = s[i];
    if (s[i] > sh.maxMg[i]) sh.maxMg[i] = s[i];
  }
  if (mag > sh.peakMag) sh.peakMag = mag;
  sh.count++;
  sh.lastSampleMs = millis();
  if (accN == HIST_DECIM) {
    for (uint8_t i = 0; i < 3; i++) sh.hist[i][sh.head] = acc[i] / HIST_DECIM;
    sh.head = (sh.head + 1) % HIST;
  }
  portEXIT_CRITICAL(&shMux);
  if (accN == HIST_DECIM) { acc[0] = acc[1] = acc[2] = 0; accN = 0; }

  if (SERIAL_STREAM) {
    char line[48];
    int len = snprintf(line, sizeof(line), "%.4f,%.3f,%.3f,%.3f\n", tUs * 1e-6,
                       s[0] / 1000.0, s[1] / 1000.0, s[2] / 1000.0);
    Serial.write(line, len);
  }
}

void loop() {
  static bool     haveSeq = false;
  static uint16_t lastSeq = 0;
  static uint32_t lastT0 = 0, dtUs = 5000;
  static uint32_t winRx = 0, winLost = 0, rateCount = 0;
  static uint32_t lastSecond = 0, lastSend = 0, lastClean = 0, lastCmd = 0;

  // ---- receive everything waiting in the radio ----
  uint8_t pipe;
  while (radio.available(&pipe)) {
    uint8_t len = radio.getDynamicPayloadSize();
    uint8_t buf[32];
    if (len < 1 || len > 32) { radio.flush_rx(); break; }
    radio.read(buf, len);
    lastPacketMs = millis();

    if (buf[0] == PKT_DATA && len == sizeof(DataPkt)) {
      DataPkt p;
      memcpy(&p, buf, sizeof(p));
      rangeG = p.range;
      if (haveSeq) {
        uint16_t gap = (uint16_t)(p.seq - lastSeq - 1);
        if (gap < 500) winLost += gap;
        // sample spacing from consecutive packet start times (falls back to 5 ms)
        uint32_t span = p.t0_us - lastT0;
        if (gap == 0 && span > 4 * 2000 && span < 4 * 20000) dtUs = span / SAMPLES_PER_PKT;
      }
      lastSeq = p.seq; lastT0 = p.t0_us; haveSeq = true;
      winRx++;
      static uint8_t ledCount = 0;
      static bool ledOn = false;
      if (++ledCount >= 5) {                     // packet indicator: toggle every 5 packets
        ledCount = 0;
        ledOn = !ledOn;
        digitalWrite(PIN_LED, ledOn != LED_ACTIVE_LOW);
      }
      for (uint8_t i = 0; i < SAMPLES_PER_PKT; i++) {
        int16_t s[3];
        memcpy(s, p.mg[i], sizeof(s));        // copy out of the packed packet (alignment)
        addSample(s, p.t0_us + i * dtUs);
        rateCount++;
      }
    } else if (buf[0] == PKT_STATUS && len == sizeof(StatusPkt)) {
      StatusPkt st;
      memcpy(&st, buf, sizeof(st));
      rangeG = st.range;
      airBattMv = st.batt_mv;
      airUptime = st.uptime_s;
      memcpy(lastStatusRaw, buf, len);
      lastStatusLen = len;
    }
  }

  // ---- commands from the dashboard ----
  if (rangeReq) { rangeWanted = rangeReq; rangeReq = 0; lastCmd = 0; resetPeaksReq = true; }
  if (rangeWanted && rangeG == rangeWanted) rangeWanted = 0;          // airframe confirmed
  uint32_t now = millis();
  if (rangeWanted && now - lastCmd > 300) {                           // (re)load into the next ACK
    CmdPkt c = {CMD_RANGE, rangeWanted};
    radio.flush_tx();
    radio.writeAckPayload(1, &c, sizeof(c));
    lastCmd = now;
  } else if (textTries && now - lastCmd > 300) {                     // relay a text command
    uint8_t b[32];
    size_t n = strlen(textCmd);
    b[0] = CMD_TEXT;
    memcpy(b + 1, textCmd, n);
    radio.flush_tx();
    radio.writeAckPayload(1, b, 1 + n);
    textTries--;
    lastCmd = now;
  }
  if (resetPeaksReq) {
    portENTER_CRITICAL(&shMux);
    resetStats();
    portEXIT_CRITICAL(&shMux);
    resetPeaksReq = false;
  }

  // ---- once a second: link quality, rate, status to the dashboard ----
  if (now - lastPacketMs > 1000) digitalWrite(PIN_LED, LED_ACTIVE_LOW ? HIGH : LOW);
  if (now - lastSecond >= 1000) {
    uint32_t total = winRx + winLost;
    linkPermille = total ? (uint16_t)(1000 * winRx / total) : 0;
    linkHist[linkHead] = linkPermille;
    linkHead = (linkHead + 1) % 60;
    sh.rateHz = rateCount;
    if (SERIAL_STREAM && winRx == 0 && haveSeq) Serial.println("# NO SIGNAL from airframe");
    winRx = winLost = rateCount = 0;
    lastSecond = now;
    sendLinkFrame();
  }
  if (now - lastSend >= 40) {           // 25 frames/s to the browser
    lastSend = now;
    streamWifi(sh.rateHz, sh.peakMag);
    streamBle(sh.rateHz, sh.peakMag);
  }
  if (now - lastClean >= 1000) {
    lastClean = now;
    ws.cleanupClients();
  }
  dns.processNextRequest();
#if defined(ESP8266)
  MDNS.update();
  ArduinoOTA.handle();
  static uint32_t lastDraw = 0;           // ~12 fps; the radio FIFO covers the draw time
  if (oledOk && now - lastDraw >= 80) { lastDraw = now; displayStep(); }
#endif
}
