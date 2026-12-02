// ============================================================================
//  Accelerometer over USB - direct test (no radio)
//  PC <--USB--> ESP32-WROOM <--I2C--> DFRobot Gravity LIS2DH12 (V2.0)
//
//  Prints one CSV line per sample at 115200 baud:   t_s,x_g,y_g,z_g
//  Same format as the radio receiver, so plot_telemetry.py works unchanged.
//  Lines starting with '#' are status messages.
//
//  No extra libraries needed (Wire is built in).
// ============================================================================
#include <Wire.h>

constexpr uint8_t  PIN_SDA     = 21;
constexpr uint8_t  PIN_SCL     = 22;
constexpr uint32_t SERIAL_BAUD = 115200;

// Range: 2, 4, 8 or 16 g.   ODR code: 5=100 Hz, 6=200 Hz, 7=400 Hz
constexpr uint8_t ACC_RANGE_G  = 8;
constexpr uint8_t ACC_ODR_CODE = 6;             // 200 Hz

// LIS2DH12 registers
constexpr uint8_t REG_WHO_AM_I = 0x0F;          // should read 0x33
constexpr uint8_t REG_CTRL1    = 0x20;
constexpr uint8_t REG_CTRL4    = 0x23;
constexpr uint8_t REG_STATUS   = 0x27;
constexpr uint8_t REG_OUT_X_L  = 0x28;
constexpr uint8_t AUTO_INC     = 0x80;

uint8_t lisAddr = 0;
uint8_t mgPerDigit = 4;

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
  for (uint8_t a : {0x18, 0x19}) {               // 0x18 default, 0x19 if SDO high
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
  lisWrite(REG_CTRL1, (ACC_ODR_CODE << 4) | 0x07);        // ODR, XYZ on
  lisWrite(REG_CTRL4, 0x80 | (fs << 4) | 0x08);           // BDU, range, 12-bit
  return true;
}

bool lisReadSample(int16_t out[3]) {
  uint8_t st;
  if (!lisRead(REG_STATUS, &st, 1) || !(st & 0x08)) return false;   // new XYZ?
  uint8_t b[6];
  if (!lisRead(REG_OUT_X_L, b, 6)) return false;
  for (uint8_t i = 0; i < 3; i++) {
    int16_t raw = (int16_t)(b[2 * i] | (b[2 * i + 1] << 8)) >> 4;
    out[i] = raw * mgPerDigit;
  }
  return true;
}

// Scan the I2C bus so wiring problems are easy to spot.
void i2cScan() {
  Serial.print("# I2C devices found:");
  bool any = false;
  for (uint8_t a = 1; a < 127; a++) {
    Wire.beginTransmission(a);
    if (Wire.endTransmission() == 0) { Serial.printf(" 0x%02X", a); any = true; }
  }
  Serial.println(any ? "" : " none (check SDA/SCL/power)");
}

void setup() {
  Serial.begin(SERIAL_BAUD);
  delay(300);
  Serial.println("# Accelerometer USB direct test");

  Wire.begin(PIN_SDA, PIN_SCL, 400000);
  i2cScan();
  while (!lisBegin()) {
    Serial.println("# LIS2DH12 not found on 0x18/0x19 - retrying in 1 s");
    delay(1000);
  }
  Serial.printf("# LIS2DH12 @0x%02X, +/-%ug, streaming\n", lisAddr, ACC_RANGE_G);
  Serial.println("t_s,x_g,y_g,z_g");
}

void loop() {
  int16_t s[3];
  if (lisReadSample(s)) {
    char line[64];
    int len = snprintf(line, sizeof(line), "%.4f,%.3f,%.3f,%.3f\n", micros() * 1e-6,
                       s[0] / 1000.0, s[1] / 1000.0, s[2] / 1000.0);
    Serial.write(line, len);
  }
}
