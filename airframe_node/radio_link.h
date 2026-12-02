// ============================================================================
//  radio_link.h - shared by airframe_node and ground_station.
//  Keep BOTH copies identical (airframe_node/ and ground_station/).
// ============================================================================
#pragma once
#include <stdint.h>

// ---------------- Radio settings ----------------
constexpr uint8_t RADIO_CHANNEL = 108;           // 2.508 GHz: above Wi-Fi ch 13 and BLE
static const uint8_t RADIO_ADDR[6] = "ACC01";    // airframe -> ground address
// Data rate: RF24_1MBPS works on every clone. RF24_250KBPS gives more range on
// genuine nRF24L01+ chips (set the same on both ends).
#define RADIO_DATA_RATE RF24_1MBPS

// ---------------- Packets: airframe -> ground ----------------
constexpr uint8_t PKT_DATA   = 0xA1;
constexpr uint8_t PKT_STATUS = 0xB1;
constexpr uint8_t SAMPLES_PER_PKT = 4;           // 200 Hz / 4 = 50 packets/s

struct __attribute__((packed)) DataPkt {         // 32 bytes (the nRF24 maximum)
  uint8_t  type;                                 // PKT_DATA
  uint8_t  range;                                // current range in g (2/4/8/16)
  uint16_t seq;                                  // data packet counter -> loss detection
  uint32_t t0_us;                                // airframe micros() of the first sample
  int16_t  mg[SAMPLES_PER_PKT][3];               // BODY axes in milli-g: X forward, Y right, Z up
};

// Axis codes (sensor axes), used for the mounting setting:
//   0 = +X, 1 = -X, 2 = +Y, 3 = -Y, 4 = +Z, 5 = -Z
struct __attribute__((packed)) StatusPkt {       // sent twice a second
  uint8_t  type;                                 // PKT_STATUS
  uint8_t  range;
  uint16_t batt_mv;                              // battery voltage, millivolts (0 = not wired)
  uint16_t rate_hz;                              // samples/s actually read
  uint16_t tx_fail;                              // packets not acknowledged in the last second
  uint32_t uptime_s;
  uint8_t  ax_fwd;                               // sensor axis pointing forward (code above)
  uint8_t  ax_up;                                // sensor axis pointing up
};

// ---------------- Commands: ground -> airframe (sent inside the radio ACK) ----------------
// CMD_TEXT carries a dashboard command as text ("reset", "range:16", "axes:-X,+Z"),
// so new commands only need the airframe and the page updated, not the ground station.
constexpr uint8_t CMD_RANGE = 'R';               // arg = 2/4/8/16
constexpr uint8_t CMD_TEXT  = 'T';               // followed by up to 31 characters
struct __attribute__((packed)) CmdPkt {
  uint8_t type;
  uint8_t arg;
};

static_assert(sizeof(DataPkt) <= 32, "nRF24 payload max is 32 bytes");
static_assert(sizeof(StatusPkt) <= 32, "nRF24 payload max is 32 bytes");
