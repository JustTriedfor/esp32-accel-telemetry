// ============================================================================
//  Accelerometer + OLED dashboard - direct test (no radio)
//  ESP32-WROOM  +  DFRobot Gravity LIS2DH12 (V2.0)  +  GME12864-41 OLED (SSD1306)
//
//  Sensor on I2C bus 0 (GPIO 21/22), OLED on its own I2C bus 1 (GPIO 25/26),
//  so the screen never slows down the sensor. The sensor is read on core 1,
//  and the screen is drawn by its own task on core 0.
//
//  BOOT button (GPIO 0):  short press = next page,  hold = reset peaks
//  Pages:  LIVE (bars) - SCOPE (waveforms) - TILT (bubble level) - STATS
//
//  Serial still prints CSV (t_s,x_g,y_g,z_g) at 115200 for plot_telemetry.py.
//
//  Libraries: "Adafruit SSD1306" and "Adafruit GFX Library" (Library Manager)
// ============================================================================
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <math.h>

// ---------------- Pins ----------------
constexpr uint8_t PIN_SDA      = 21;   // LIS2DH12
constexpr uint8_t PIN_SCL      = 22;
constexpr uint8_t PIN_OLED_SDA = 25;   // OLED
constexpr uint8_t PIN_OLED_SCL = 26;
constexpr uint8_t PIN_BUTTON   = 0;    // on-board BOOT button

constexpr uint8_t  OLED_ADDR     = 0x3C;   // some modules are 0x3D
constexpr uint32_t SERIAL_BAUD   = 115200;
constexpr bool     SERIAL_STREAM = true;   // false = quiet serial, screen only

// ---------------- Sensor settings ----------------
constexpr uint8_t ACC_RANGE_G  = 8;        // 2, 4, 8, 16
constexpr uint8_t ACC_ODR_CODE = 6;        // 5=100 Hz, 6=200 Hz, 7=400 Hz

constexpr uint8_t REG_WHO_AM_I = 0x0F, REG_CTRL1 = 0x20, REG_CTRL4 = 0x23,
                  REG_STATUS   = 0x27, REG_OUT_X_L = 0x28, AUTO_INC = 0x80;

// ---------------- Shared data (sensor core -> display core) ----------------
constexpr uint8_t HIST       = 78;         // scope points (x 10..87, values on the right)
constexpr uint8_t HIST_DECIM = 6;          // 200 Hz / 6 = 33 pts/s, ~2.3 s on screen

struct Shared {
  int16_t  mg[3];                          // latest X/Y/Z in milli-g
  int16_t  minMg[3], maxMg[3];
  uint16_t peakMag;                        // largest |a| seen, milli-g
  uint32_t count;                          // total samples
  uint16_t rateHz;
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
volatile bool resetPeaksReq = false;

Adafruit_SSD1306 oled(128, 64, &Wire1, -1, 400000, 400000);
bool oledOk = false;
uint8_t lisAddr = 0, mgPerDigit = 4;

// ============================================================================
//  LIS2DH12 driver
// ============================================================================
bool lisWrite(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(lisAddr);
  Wire.write(reg);
  Wire.write(val);
  return Wire.endTransmission() == 0;
}

bool lisRead(uint8_t reg, uint8_t* buf, uint8_t len) {
  Wire.beginTransmission(lisAddr);
  Wire.write(len > 1 ? (reg | AUTO_INC) : reg);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom(lisAddr, len) != len) return false;
  for (uint8_t i = 0; i < len; i++) buf[i] = Wire.read();
  return true;
}

bool lisBegin() {
  const uint8_t addrs[] = {0x18, 0x19};
  lisAddr = 0;
  for (uint8_t a : addrs) {
    lisAddr = a;
    uint8_t id = 0;
    if (lisRead(REG_WHO_AM_I, &id, 1) && id == 0x33) break;
    lisAddr = 0;
  }
  if (!lisAddr) return false;
  uint8_t fs;
  switch (ACC_RANGE_G) {
    case 2:  fs = 0b00; mgPerDigit = 1;  break;
    case 4:  fs = 0b01; mgPerDigit = 2;  break;
    case 16: fs = 0b11; mgPerDigit = 12; break;
    default: fs = 0b10; mgPerDigit = 4;  break;
  }
  lisWrite(REG_CTRL1, (ACC_ODR_CODE << 4) | 0x07);
  lisWrite(REG_CTRL4, 0x80 | (fs << 4) | 0x08);
  return true;
}

bool lisReadSample(int16_t out[3]) {
  uint8_t st;
  if (!lisRead(REG_STATUS, &st, 1) || !(st & 0x08)) return false;
  uint8_t b[6];
  if (!lisRead(REG_OUT_X_L, b, 6)) return false;
  for (uint8_t i = 0; i < 3; i++)
    out[i] = ((int16_t)(b[2 * i] | (b[2 * i + 1] << 8)) >> 4) * mgPerDigit;
  return true;
}

// ============================================================================
//  Drawing helpers
// ============================================================================
constexpr uint8_t NPAGES = 4;
const char* const PAGE_TITLES[NPAGES] = {"LIVE", "SCOPE", "TILT", "STATS"};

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
  float pitch = atan2f(-v.g[0], sqrtf(v.g[1] * v.g[1] + v.g[2] * v.g[2])) * 57.2958f;
  float roll  = atan2f(v.g[1], v.g[2]) * 57.2958f;

  oled.drawCircle(cx, cy, R, SSD1306_WHITE);
  oled.drawCircle(cx, cy, R / 3, SSD1306_WHITE);
  for (int d = -R + 2; d <= R - 2; d += 3) {
    oled.drawPixel(cx + d, cy, SSD1306_WHITE);
    oled.drawPixel(cx, cy + d, SSD1306_WHITE);
  }
  // bubble: 45 degrees = edge of the vial
  float bx = roll / 45.0f, by = -pitch / 45.0f;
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
    text(64, 33, "LIS2DH12  MONITOR", 1, 1);
    oled.drawRoundRect(14, 48, 100, 9, 4, SSD1306_WHITE);
    oled.fillRoundRect(16, 50, max(4, p * 96 / 100), 5, 2, SSD1306_WHITE);
    oled.display();
    delay(25);
  }
}

void screenMessage(const char* l1, const char* l2, const char* l3) {
  oled.clearDisplay();
  oled.fillRect(0, 0, 128, 10, SSD1306_WHITE);
  text(64, 1, "! SENSOR !", 1, 1, SSD1306_BLACK);
  text(64, 20, l1, 1, 1);
  text(64, 32, l2, 1, 1);
  text(64, 46, l3, 1, 1);
  oled.display();
}

// ============================================================================
//  Display task (core 0)
// ============================================================================
void displayTask(void*) {
  static View v;
  uint8_t page = 0;
  bool btnPrev = false, longFired = false;
  uint32_t btnDown = 0, toastUntil = 0;
  const char* toastMsg = nullptr;
  bool first = true;

  for (;;) {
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
    header(page, live);
    switch (page) {
      case 0: pageLive(v);  break;
      case 1: pageScope(v); break;
      case 2: pageTilt(v);  break;
      case 3: pageStats(v); break;
    }
    if (!live) toast("NO DATA");
    else if (toastMsg && now < toastUntil) toast(toastMsg);
    oled.display();

    vTaskDelay(pdMS_TO_TICKS(30));   // ~25-30 fps
  }
}

// ============================================================================
//  Setup / sensor loop (core 1)
// ============================================================================
void resetStats() {
  for (uint8_t i = 0; i < 3; i++) { sh.minMg[i] = 32767; sh.maxMg[i] = -32768; }
  sh.peakMag = 0;
}

void setup() {
  Serial.begin(SERIAL_BAUD);
  delay(300);
  Serial.println("# Accelerometer + OLED");
  pinMode(PIN_BUTTON, INPUT_PULLUP);

  memset(&sh, 0, sizeof(sh));
  resetStats();

  // OLED on its own bus
  Wire1.begin(PIN_OLED_SDA, PIN_OLED_SCL, 400000);
  oledOk = oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR, true, false);
  if (oledOk) {
    oled.cp437(true);
    splash();
  } else {
    Serial.println("# OLED not found on GPIO25/26 @0x3C - continuing without screen");
  }

  // Sensor
  Wire.begin(PIN_SDA, PIN_SCL, 400000);
  while (!lisBegin()) {
    Serial.println("# LIS2DH12 not found on 0x18/0x19 - retrying");
    if (oledOk) screenMessage("LIS2DH12 not found", "check D/C, +/- wires", "retrying...");
    delay(1000);
  }
  Serial.printf("# LIS2DH12 @0x%02X, +/-%ug\n", lisAddr, ACC_RANGE_G);
  if (SERIAL_STREAM) Serial.println("t_s,x_g,y_g,z_g");

  if (oledOk) xTaskCreatePinnedToCore(displayTask, "oled", 6144, nullptr, 1, nullptr, 0);
}

void loop() {
  static int32_t acc[3] = {0, 0, 0};
  static uint8_t accN = 0;
  static uint32_t rateCount = 0, rateT0 = millis();

  if (resetPeaksReq) {
    portENTER_CRITICAL(&shMux);
    resetStats();
    portEXIT_CRITICAL(&shMux);
    resetPeaksReq = false;
  }

  int16_t s[3];
  if (lisReadSample(s)) {
    int32_t m2 = (int32_t)s[0] * s[0] + (int32_t)s[1] * s[1] + (int32_t)s[2] * s[2];
    uint16_t mag = (uint16_t)min(65535.0f, sqrtf((float)m2));
    for (uint8_t i = 0; i < 3; i++) acc[i] += s[i];
    accN++;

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
    rateCount++;

    if (SERIAL_STREAM) {
      char line[48];
      int len = snprintf(line, sizeof(line), "%.4f,%.3f,%.3f,%.3f\n", micros() * 1e-6,
                         s[0] / 1000.0, s[1] / 1000.0, s[2] / 1000.0);
      Serial.write(line, len);
    }
  }

  if (millis() - rateT0 >= 1000) {
    sh.rateHz = rateCount;     // single 16-bit write, no lock needed
    rateCount = 0;
    rateT0 = millis();
  }
}
