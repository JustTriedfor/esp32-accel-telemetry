// ============================================================================
//  AIRFRAME NODE  (battery powered, goes in the rocket / plane)
//  ESP32-WROOM + DFRobot Gravity LIS2DH12 (I2C) + nRF24L01 (HW-237, SPI)
//
//  Reads the accelerometer at 200 Hz, sends 4 samples per 32-byte radio packet
//  to the ground station, plus a status packet (battery, rate) twice a second.
//  The ground station can change the range; the command rides back inside the
//  radio acknowledgement. Wi-Fi and Bluetooth stay OFF to save battery.
//
//  Axes: samples are sent in BODY axes - X forward, Y right, Z up. Which sensor
//  axis points forward/up is set from the dashboard (Mounting) and saved here.
//
//  Bluetooth (ENABLE_BLE): the node also streams straight to accel_dashboard.html
//  (Chrome/Edge -> Connect Bluetooth -> ACCEL-xxxx), with no ground station needed.
//  Range and peak reset work from the page. Turn it off for flight to save battery.
//
//  On-board LED (GPIO 2) = packet indicator: toggles every 5 packets delivered, so
//  fast blink = clean link, slower = packets being lost, off = nobody listening.
//
//  Libraries: "RF24" by TMRh20 (Library Manager)
// ============================================================================
#include <Wire.h>
#include <SPI.h>
#include <RF24.h>
#include <Preferences.h>
#include "radio_link.h"

// ---------------- Bluetooth ----------------
#define ENABLE_BLE 1                   // 1 = also stream to the dashboard over Bluetooth
#if ENABLE_BLE
  #include <BLEDevice.h>
  #include <BLEServer.h>
  #include <BLE2902.h>
#endif

// ---------------- Pins ----------------
constexpr uint8_t PIN_NRF_CE  = 4;
constexpr uint8_t PIN_NRF_CSN = 5;     // SCK=18, MISO=19, MOSI=23 (VSPI)
constexpr uint8_t PIN_SDA     = 21;    // LIS2DH12
constexpr uint8_t PIN_SCL     = 22;
constexpr uint8_t PIN_BATT    = 34;    // battery divider (input-only pin)
constexpr uint8_t PIN_LED     = 2;     // on-board blue LED

// ---------------- Battery divider ----------------
// Battery+ --[100k]--+--[47k]-- GND,  junction -> GPIO 34.
// Works for 1S (4.2 V) and 2S (8.4 V) LiPo. Set to 0 if not wired.
constexpr float BATT_RATIO = (100.0f + 47.0f) / 47.0f;

// ---------------- Radio power ----------------
// LOW for bench tests (boards close together). Use RF24_PA_MAX for flight.
constexpr rf24_pa_dbm_e RADIO_PA = RF24_PA_LOW;

// ---------------- Sensor ----------------
constexpr uint8_t ACC_RANGE_DEFAULT = 16;  // flight default; ground station can change it
constexpr uint8_t ACC_ODR_CODE      = 6;   // 200 Hz
constexpr uint8_t REG_WHO_AM_I = 0x0F, REG_CTRL1 = 0x20, REG_CTRL4 = 0x23,
                  REG_STATUS   = 0x27, REG_OUT_X_L = 0x28, AUTO_INC = 0x80;

RF24 radio(PIN_NRF_CE, PIN_NRF_CSN);
Preferences prefs;
uint8_t lisAddr = 0, mgPerDigit = 12, rangeG = ACC_RANGE_DEFAULT;
volatile uint8_t rangeReq = 0;         // range change asked for over Bluetooth
volatile bool    resetPeakReq = false;
volatile int16_t axesReq = -1;         // pending mounting change: fwd * 8 + up, or -1

// ---------------- Mounting: sensor axes -> body axes (X fwd, Y right, Z up) ----------------
// codes: 0 = +X, 1 = -X, 2 = +Y, 3 = -Y, 4 = +Z, 5 = -Z
constexpr uint8_t AX_FWD_DEFAULT = 1;  // -X forward  (matches the earlier pitch direction)
constexpr uint8_t AX_UP_DEFAULT  = 4;  // +Z up
uint8_t axFwd = AX_FWD_DEFAULT, axUp = AX_UP_DEFAULT;
uint8_t mapIdx[3] = {0, 1, 2};         // body axis i = mapSgn[i] * sensor[mapIdx[i]]
int8_t  mapSgn[3] = {1, 1, 1};
uint16_t peakMg = 0;                   // largest |a| since the last reset

// ============================================================================
//  LIS2DH12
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

void lisSetRange(uint8_t g) {
  uint8_t fs;
  switch (g) {
    case 2:  fs = 0b00; mgPerDigit = 1;  break;
    case 4:  fs = 0b01; mgPerDigit = 2;  break;
    case 8:  fs = 0b10; mgPerDigit = 4;  break;
    default: fs = 0b11; mgPerDigit = 12; g = 16; break;
  }
  lisWrite(REG_CTRL4, 0x80 | (fs << 4) | 0x08);   // BDU, range, 12-bit
  rangeG = g;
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
  lisWrite(REG_CTRL1, (ACC_ODR_CODE << 4) | 0x07);
  lisSetRange(rangeG);
  return true;
}

bool lisReadSample(int16_t out[3]) {
  uint8_t st;
  if (!lisRead(REG_STATUS, &st, 1) || !(st & 0x08)) return false;
  uint8_t b[6];
  if (!lisRead(REG_OUT_X_L, b, 6)) return false;
  int16_t raw[3];
  for (uint8_t i = 0; i < 3; i++)
    raw[i] = ((int16_t)(b[2 * i] | (b[2 * i + 1] << 8)) >> 4) * mgPerDigit;
  for (uint8_t i = 0; i < 3; i++) out[i] = mapSgn[i] * raw[mapIdx[i]];   // -> body axes
  return true;
}

// Sets which sensor axis points forward and which points up. Right = forward x up,
// so the result is always a real (non-mirrored) orientation. Returns false if invalid.
bool setAxes(uint8_t f, uint8_t u) {
  if (f > 5 || u > 5 || f / 2 == u / 2) return false;          // must be different axes
  int F[3] = {0, 0, 0}, U[3] = {0, 0, 0}, R[3];
  F[f / 2] = (f & 1) ? -1 : 1;
  U[u / 2] = (u & 1) ? -1 : 1;
  R[0] = F[1] * U[2] - F[2] * U[1];
  R[1] = F[2] * U[0] - F[0] * U[2];
  R[2] = F[0] * U[1] - F[1] * U[0];
  const int* rows[3] = {F, R, U};                               // body X, Y, Z
  for (uint8_t i = 0; i < 3; i++)
    for (uint8_t k = 0; k < 3; k++)
      if (rows[i][k]) { mapIdx[i] = k; mapSgn[i] = rows[i][k]; }
  axFwd = f; axUp = u;
  return true;
}

int8_t axisCode(const char* t) {               // "+X" / "-z" / "X" -> 0..5
  int sign = 0;
  if (*t == '+') t++; else if (*t == '-') { sign = 1; t++; }
  char c = toupper(*t);
  if (c < 'X' || c > 'Z') return -1;
  return (c - 'X') * 2 + sign;
}

// Text commands from the dashboard (Bluetooth or relayed by the ground station).
// Only sets flags: they're applied in loop(), on the sensor's thread.
void handleText(const char* cmd) {
  if (!strcmp(cmd, "reset")) resetPeakReq = true;
  else if (!strncmp(cmd, "range:", 6)) {
    int r = atoi(cmd + 6);
    if (r == 2 || r == 4 || r == 8 || r == 16) rangeReq = r;
  } else if (!strncmp(cmd, "axes:", 5)) {      // "axes:-X,+Z"  (forward, up)
    const char* comma = strchr(cmd + 5, ',');
    if (!comma) return;
    int8_t f = axisCode(cmd + 5), u = axisCode(comma + 1);
    if (f >= 0 && u >= 0 && f / 2 != u / 2) axesReq = f * 8 + u;
  }
}

// ============================================================================
//  Radio
// ============================================================================
uint32_t lastAckMs = 0;
uint16_t failCount = 0, sentCount = 0;
uint16_t ledTicks = 0;                 // packets delivered (radio ACKs, or Bluetooth equivalent)

// Sends a packet; returns true if the ground station acknowledged it.
bool sendPacket(const void* p, uint8_t len) {
  bool ok = radio.write(p, len);
  sentCount++;
  if (ok) { lastAckMs = millis(); ledTicks++; } else failCount++;
  // Any command from the ground arrives inside the acknowledgement.
  while (radio.available()) {
    uint8_t raw[33] = {0};
    uint8_t n = radio.getDynamicPayloadSize();
    if (n < 1 || n > 32) { radio.flush_rx(); break; }
    radio.read(raw, n);
    if (raw[0] == CMD_TEXT) { raw[n] = 0; handleText((const char*)raw + 1); continue; }
    CmdPkt cmd{raw[0], raw[1]};
    if (cmd.type == CMD_RANGE && (cmd.arg == 2 || cmd.arg == 4 || cmd.arg == 8 || cmd.arg == 16) &&
        cmd.arg != rangeG) {
      lisSetRange(cmd.arg);
      prefs.putUChar("range", rangeG);
      Serial.printf("range set to +/-%ug by ground station\n", rangeG);
    }
  }
  return ok;
}

uint16_t readBatteryMv() {
  if (BATT_RATIO <= 0) return 0;
  uint32_t sum = 0;
  for (uint8_t i = 0; i < 8; i++) sum += analogReadMilliVolts(PIN_BATT);
  return (uint16_t)(sum / 8 * BATT_RATIO);
}

void fail(const char* msg) {
  Serial.println(msg);
  pinMode(PIN_LED, OUTPUT);
  while (true) {                       // triple blink = hardware problem
    for (int i = 0; i < 3; i++) { digitalWrite(PIN_LED, 1); delay(80); digitalWrite(PIN_LED, 0); delay(120); }
    delay(800);
  }
}

// ============================================================================
//  Bluetooth LE: same service + frames as the ground station, so the same page works
// ============================================================================
#if ENABLE_BLE
#define BLE_SVC_UUID  "a5c0e1a0-7b1d-4c3a-9b1e-acce1e000001"
#define BLE_DATA_UUID "a5c0e1a0-7b1d-4c3a-9b1e-acce1e000002"
#define BLE_CMD_UUID  "a5c0e1a0-7b1d-4c3a-9b1e-acce1e000003"
constexpr uint16_t RING = 256;         // ~1.3 s of samples waiting to be sent
constexpr uint8_t  FRAME_HDR = 18;
int16_t  ringMg[RING][3];
uint32_t ringT[RING];
uint32_t ringWr = 0, bleSent = 0;
BLECharacteristic* bleData = nullptr;
volatile bool     bleConnected = false;
volatile uint16_t bleMtu = 23;

class BleServerCb : public BLEServerCallbacks {
  void onConnect(BLEServer*) override { bleConnected = true; bleMtu = 23; }
  void onDisconnect(BLEServer*) override { bleConnected = false; BLEDevice::startAdvertising(); }
  void onMtuChanged(BLEServer*, esp_ble_gatts_cb_param_t* param) override { bleMtu = param->mtu.mtu; }
};
class BleCmdCb : public BLECharacteristicCallbacks {   // runs in the BT task: only set flags
  void onWrite(BLECharacteristic* c) override {
    String v = c->getValue();
    handleText(v.c_str());
  }
};

void bleBegin() {
  char name[16];
  uint64_t mac = ESP.getEfuseMac();
  snprintf(name, sizeof(name), "ACCEL-%02X%02X", (uint8_t)(mac >> 32), (uint8_t)(mac >> 40));
  BLEDevice::init(name);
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
  BLEDevice::getAdvertising()->setScanResponse(true);
  BLEDevice::startAdvertising();
  Serial.printf("[AIRFRAME] Bluetooth advertising as \"%s\"\n", name);
}

void bleAddSample(const int16_t s[3], uint32_t tUs) {
  memcpy(ringMg[ringWr % RING], s, 6);
  ringT[ringWr % RING] = tUs;
  ringWr++;
}

// Data frame (type 1), same layout the dashboard gets from the ground station
void bleStream(uint16_t rateHz) {
  if (!bleConnected) { bleSent = ringWr; return; }
  int room = (int)bleMtu - 3 - FRAME_HDR;
  uint16_t perFrame = room >= 6 ? min(room / 6, 32) : 0;
  if (perFrame < 2) { bleSent = ringWr; return; }      // MTU not negotiated yet
  uint32_t pending = ringWr - bleSent;
  if (pending > RING) { bleSent = ringWr - RING; pending = RING; }
  static uint8_t buf[FRAME_HDR + 32 * 6];
  while (pending > 0) {
    uint16_t n = pending > perFrame ? perFrame : pending;
    uint32_t first = bleSent, t0 = ringT[first % RING], t1 = ringT[(first + n - 1) % RING];
    uint16_t dt = n > 1 ? (uint16_t)((t1 - t0) / (n - 1)) : 0;
    uint8_t* p = buf;
    *p++ = 1; *p++ = rangeG;
    memcpy(p, &rateHz, 2); p += 2;
    memcpy(p, &first, 4);  p += 4;
    memcpy(p, &t0, 4);     p += 4;
    memcpy(p, &dt, 2);     p += 2;
    memcpy(p, &n, 2);      p += 2;
    memcpy(p, &peakMg, 2); p += 2;
    for (uint16_t i = 0; i < n; i++) { memcpy(p, ringMg[(first + i) % RING], 6); p += 6; }
    bleData->setValue(buf, p - buf);
    bleData->notify();
    bleSent += n;
    static uint16_t bleEquiv = 0;              // Bluetooth-only: 4 samples = one "packet" for the LED
    if (millis() - lastAckMs > 1000) { bleEquiv += n; while (bleEquiv >= SAMPLES_PER_PKT) { ledTicks++; bleEquiv -= SAMPLES_PER_PKT; } }
    pending -= n;
  }
}

// Link frame (type 2): quality 0xFFFF tells the page it's a direct Bluetooth link
void bleRawStatus(const StatusPkt& st) {       // type 3 = raw airframe status packet
  if (!bleConnected || bleMtu < 3 + 1 + sizeof(StatusPkt)) return;
  uint8_t b[1 + sizeof(StatusPkt)];
  b[0] = 3;
  memcpy(b + 1, &st, sizeof(st));
  bleData->setValue(b, sizeof(b));
  bleData->notify();
}

void bleStatus(uint16_t battMv, uint16_t rateHz) {
  if (!bleConnected || bleMtu < 15) return;
  uint8_t b[12];
  uint16_t q = 0xFFFF;
  uint32_t up = millis() / 1000;
  b[0] = 2; b[1] = 1;
  memcpy(b + 2, &q, 2); memcpy(b + 4, &battMv, 2); memcpy(b + 6, &rateHz, 2); memcpy(b + 8, &up, 4);
  bleData->setValue(b, sizeof(b));
  bleData->notify();
}
#endif

// ============================================================================
void setup() {
  setCpuFrequencyMhz(ENABLE_BLE ? 160 : 80);   // 80 MHz saves ~20 mA; Bluetooth wants more headroom
  Serial.begin(115200);
  delay(200);
  Serial.println("\n[AIRFRAME] accelerometer telemetry node");
  pinMode(PIN_LED, OUTPUT);
  analogSetPinAttenuation(PIN_BATT, ADC_11db);

  prefs.begin("airframe", false);
  rangeG = prefs.getUChar("range", ACC_RANGE_DEFAULT);
  if (!setAxes(prefs.getUChar("axF", AX_FWD_DEFAULT), prefs.getUChar("axU", AX_UP_DEFAULT)))
    setAxes(AX_FWD_DEFAULT, AX_UP_DEFAULT);

  Wire.begin(PIN_SDA, PIN_SCL, 400000);
  if (!lisBegin()) fail("[AIRFRAME] LIS2DH12 not found on 0x18/0x19 - check wiring");
  Serial.printf("[AIRFRAME] LIS2DH12 @0x%02X, +/-%ug\n", lisAddr, rangeG);

  if (!radio.begin() || !radio.isChipConnected())
    fail("[AIRFRAME] nRF24 not responding - check SPI wiring, 3.3V and the capacitor");
  radio.setChannel(RADIO_CHANNEL);
  radio.setDataRate(RADIO_DATA_RATE);
  radio.setPALevel(RADIO_PA);
  radio.setCRCLength(RF24_CRC_16);
  radio.enableDynamicPayloads();
  radio.enableAckPayload();            // lets the ground station send commands back
  radio.setAutoAck(true);
  radio.setRetries(1, 3);              // 500 us apart, 3 retries: keeps up with 200 Hz
  radio.openWritingPipe(RADIO_ADDR);
  radio.stopListening();
  Serial.printf("[AIRFRAME] radio ch %u, battery %u mV, streaming...\n",
                RADIO_CHANNEL, readBatteryMv());
#if ENABLE_BLE
  bleBegin();
#endif
}

void loop() {
  static DataPkt pkt = {PKT_DATA};
  static uint8_t n = 0;
  static uint32_t rateCount = 0, rateHz = 0, lastSecond = 0, lastStatus = 0;
  static uint16_t lastFails = 0;

  // commands that arrived over Bluetooth (applied here, on the sensor's thread)
  if (rangeReq) {
    lisSetRange(rangeReq);
    prefs.putUChar("range", rangeG);
    rangeReq = 0;
    peakMg = 0;
    Serial.printf("range set to +/-%ug over Bluetooth\n", rangeG);
  }
  if (axesReq >= 0) {
    int16_t a = axesReq;
    axesReq = -1;
    if (setAxes(a / 8, a % 8)) {
      prefs.putUChar("axF", axFwd);
      prefs.putUChar("axU", axUp);
      peakMg = 0;
      Serial.printf("[AIRFRAME] mounting set: forward=%s up=%s\n",
                    (const char*[]){"+X", "-X", "+Y", "-Y", "+Z", "-Z"}[axFwd],
                    (const char*[]){"+X", "-X", "+Y", "-Y", "+Z", "-Z"}[axUp]);
    }
  }
  if (resetPeakReq) { peakMg = 0; resetPeakReq = false; }

  int16_t s[3];
  if (lisReadSample(s)) {
    uint32_t tNow = micros();
    if (n == 0) pkt.t0_us = tNow;
    memcpy(pkt.mg[n], s, sizeof(s));
    rateCount++;
    float m = sqrtf((float)s[0] * s[0] + (float)s[1] * s[1] + (float)s[2] * s[2]);
    if (m > peakMg) peakMg = (uint16_t)min(m, 65535.0f);
#if ENABLE_BLE
    bleAddSample(s, tNow);
#endif
    if (++n == SAMPLES_PER_PKT) {
      pkt.range = rangeG;
      sendPacket(&pkt, sizeof(pkt));
      pkt.seq++;
      n = 0;
    }
  }

  uint32_t now = millis();
  if (now - lastSecond >= 1000) {
    rateHz = rateCount; rateCount = 0;
    // link report: how many packets the ground station acknowledged in the last second
    Serial.printf("[AIRFRAME] link: %u/%u packets acked (%u%%), %u samples/s, +/-%ug\n",
                  sentCount - failCount, sentCount,
                  sentCount ? 100 * (sentCount - failCount) / sentCount : 0, (unsigned)rateHz, rangeG);
    lastFails = failCount; failCount = 0; sentCount = 0;
    lastSecond = now;
  }
  static uint16_t battMv = 0;
  if (now - lastStatus >= 500) {
    lastStatus = now;
    battMv = readBatteryMv();
    StatusPkt st = {PKT_STATUS, rangeG, battMv, (uint16_t)rateHz, lastFails, now / 1000, axFwd, axUp};
    sendPacket(&st, sizeof(st));
#if ENABLE_BLE
    bleRawStatus(st);
#endif
  }
#if ENABLE_BLE
  static uint32_t lastBle = 0, lastBleStatus = 0;
  if (now - lastBle >= 40) { lastBle = now; bleStream((uint16_t)rateHz); }
  if (now - lastBleStatus >= 1000) { lastBleStatus = now; bleStatus(battMv, (uint16_t)rateHz); }
  bool linked = now - lastAckMs < 1000 || bleConnected;
#else
  bool linked = now - lastAckMs < 1000;
#endif
  // LED = packet indicator: toggles every 5 delivered packets -> fast on a clean
  // link, slower as packets get lost, off when nobody is listening.
  static bool ledOn = false;
  if (ledTicks >= 5) { ledTicks = 0; ledOn = !ledOn; }
  if (!linked) ledOn = false;
  digitalWrite(PIN_LED, ledOn);
}
