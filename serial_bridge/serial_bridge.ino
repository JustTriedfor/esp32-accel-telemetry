// ============================================================================
//  SERIAL BRIDGE - turns an ESP32 into a USB-to-serial adapter
//  Used to flash a board whose own USB chip is broken (e.g. a NodeMCU's CH340).
//
//  Wiring (ESP32 -> target):
//    GPIO17 (TX2) -> target RX
//    GPIO16 (RX2) -> target TX
//    GND          -> target GND
//    3V3          -> target 3V3   (target's own USB unplugged)
//
//  Put the target in download mode: hold FLASH, tap RST, release FLASH.
//  Then flash it through this ESP32's COM port at 115200 baud, with
//  esptool's "--before no_reset" (so it doesn't reset the bridge itself).
// ============================================================================
constexpr uint32_t BAUD = 115200;
constexpr uint8_t  PIN_RX2 = 16, PIN_TX2 = 17, PIN_LED = 2;

void setup() {
  Serial.setRxBufferSize(4096);
  Serial.begin(BAUD);
  Serial2.setRxBufferSize(4096);
  Serial2.begin(BAUD, SERIAL_8N1, PIN_RX2, PIN_TX2);
  pinMode(PIN_LED, OUTPUT);
}

void loop() {
  static uint8_t buf[512];
  static uint32_t lastActivity = 0;
  size_t n;
  if ((n = Serial.available())) {
    n = Serial.readBytes(buf, min(n, sizeof(buf)));
    Serial2.write(buf, n);
    lastActivity = millis();
  }
  if ((n = Serial2.available())) {
    n = Serial2.readBytes(buf, min(n, sizeof(buf)));
    Serial.write(buf, n);
    lastActivity = millis();
  }
  digitalWrite(PIN_LED, millis() - lastActivity < 50);   // flickers with traffic
}
