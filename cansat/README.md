# CanSat - ESA-style, 66 mm x 115 mm

A complete CanSat design built around parts on Tokopedia. The primary mission is
temperature and pressure; the platform also carries GPS, an IMU and onboard logging.

![layout](layout_preview.png)

## Files
| File | What it is |
|---|---|
| `cansat_layout.py` | **All dimensions and positions** (mm). Edit here. |
| `cansat_fusion.py` + `.manifest` | Fusion 360 script. It builds the model from the layout file. |
| `layout_preview.png` | Side view and per-deck top views, from the layout checker |

**Running it in Fusion 360:**
1. **File → New Design.**
2. **Utilities → Add-Ins → Scripts and Add-Ins → Scripts** tab → green **+** → choose this `cansat` folder.
3. Select **cansat_fusion** → **Run**.

You get a `CanSat` component with three groups:
- **Structure (3D printed):** caps, shell, decks, columns, battery clip, ballast boxes.
- **Electronics:** a named block per module.
- **Recovery & antenna:** the parachute pack, eye-bolt boss and spring antenna above the can.

Hide **Shell** to see inside. To export the printed parts, right-click each body under *Structure* → *Save as Mesh* (STL).

**Checks:** the layout was checked here for collisions, clearances, the envelope and mass. The script was dry-run against a stand-in for the Fusion API. It hasn't been run in real Fusion yet. If a part fails to build, the final message box names it.

## Envelope (ESA-style rules, check this year's rulebook)
- **Size:** everything except the parachute, antenna and GPS fits in **Ø66 x 115 mm**. Above the can there is up to **45 mm** for the parachute, its attachment and the antenna.
- **Mass:** **300-350 g**. This design is **~320 g** with ~124 g of lead ballast, so adjust the sinkers to hit your target.
- **Power and toughness:** it must run **4 h**, survive **20 g**, and have an easily reached **master switch** and battery.

## Layout (bottom to top)
| Z (mm) | Level | Contents |
|---|---|---|
| 0-6 | Bottom cap | **Master switch** (lever pokes down through a slot), buzzer sound holes |
| 3-13 | Bottom bay | SS12D00 switch, 12 mm active buzzer |
| 13 | Deck 1 | LiPo 1000 mAh standing upright in a clip, **lead ballast** in two boxes either side (keeps the weight low) |
| 75 | Deck 2 | **XIAO ESP32-S3** (USB-C faces a window in the shell, so it charges without opening the can), microSD |
| 88 | Deck 3 | **LoRa Ra-02 433 MHz**, MPU-6050 |
| 99 | Deck 4 | **GPS M10** facing up, **BME280** next to three vent holes in the shell |
| 109-115 | Top cap | Eye-bolt boss for the parachute, antenna feed-through |
| 115-160 | Above can | Packed parachute (Ø46 x 28 mm), spring antenna |

**Structure:**
- **Columns:** 3 at r = 26 mm, made of M3 threaded rod inside a printed or brass sleeve.
- **Decks:** Ø61 x 2 mm. Each has a Ø8 hole for passing wires.
- **Shell:** 2 mm wall. Print it in **PETG** (tougher than PLA, and handles a hot day on the launch pad).

## Parts list (Tokopedia, prices seen 27 Nov 2026)
| Part | Listing searched | Price (Rp) |
|---|---|---|
| Seeed **XIAO ESP32-S3** | "xiao esp32s3" | 245,950 |
| **LoRa Ra-02 SX1278 433 MHz** x2 (CanSat + ground station) | "ra-02 sx1278 lora 433" | 2 x 101,000 |
| **GY-BME280** (temp/pressure/humidity) | "bme280 gy-bme280" | 63,000 |
| **MPU-6050 GY-521** (±16 g + gyro) | "mpu6050 gy-521" | 35,000 |
| **GPS M10 mini** (FlyfishRC / SoloGood M10-180) | "gps bn-180 m10" | 204,000 |
| Mini **microSD module** | "micro sd card module mini spi" | 13,500 |
| **LiPo 523450 3.7 V 1000 mAh** | "baterai lipo 1000mah 3.7v jst" | 24,000 |
| Active buzzer 12 mm | "buzzer aktif 3v 12mm" | 2,220 |
| SS12D00 slide switch | "saklar geser mini slide switch ss12d00" | 399 |
| M3 brass standoff + screw kit | "spacer kuningan m3 pcb standoff set" | 39,900 |
| Ripstop nylon (parachute), 1 m | "kain ripstop parasut nylon" | 20,699 |
| **Core total** | | **≈ Rp 851,000 (~€50)** |
| *Optional:* 433 MHz Yagi, 6 dBi (ground) | "antena yagi 433mhz" | 619,500 (or DIY for ~Rp 50k) |

**Not price-checked yet:**
- **Mechanical:** M3 threaded rod, M4 eye bolt, fishing swivel (*kili-kili*), lead fishing sinkers (*timah pancing*) for ballast, Kevlar or paracord shroud line.
- **Storage and print:** a microSD card and PETG filament.

## Mass budget (≈ 320 g)
| Group | g |
|---|---|
| Printed structure (caps, shell, decks, clip, boxes) + columns | 119 |
| Electronics (XIAO, LoRa, GPS, BME280, IMU, SD, switch, buzzer) | 20 |
| LiPo 1000 mAh | 20 |
| Lead ballast | 124 |
| Wires, rods, screws | 15 |
| Parachute, eye bolt, antenna | 22 |

Weigh the real parts and adjust the lead until the total is 310-330 g.

## Power budget
| Load | Average mA |
|---|---|
| XIAO ESP32-S3, Wi-Fi off, 80 MHz | ~35 |
| GPS M10 | ~25 |
| LoRa: 1 packet/s, ~100 ms at 17 dBm (≈ 90 mA) | ~10 |
| microSD writes | ~10 |
| BME280 + MPU-6050 | ~5 |
| **Total** | **~85 mA** |

1000 mAh / 85 mA ≈ **11 h**, or about 9 h with margin. That comfortably meets the 4 h requirement. Many competitions limit 433 MHz to **10 mW (10 dBm)**, which also cuts the radio's current.

## Parachute
For 9 m/s at 0.32 kg with a flat circular canopy (Cd ≈ 0.8):
`A = 2·m·g / (ρ·Cd·v²) ≈ 0.079 m²`, which gives **D ≈ 32 cm**.

- **Cutting:** cut a **34 cm** circle with a **4 cm spill hole** (it steadies the swing). Use **8 shroud lines** about 35 cm long, gathered into a swivel on the eye bolt.
- **Testing:** drop-test it from a known height, time the fall, and trim. A bigger canopy falls slower; aim for 8-11 m/s.
- **Packing:** pack it into the Ø46 x 28 mm space above the top cap.

## Wiring
```
XIAO ESP32-S3 (3.3 V logic)
  I2C  SDA=D4 (GPIO5)  SCL=D5 (GPIO6)         -> BME280, MPU-6050
  SPI  SCK=D8 (GPIO7)  MISO=D9 (GPIO8)  MOSI=D10 (GPIO9)  -> LoRa Ra-02 + microSD
       LoRa NSS=D3 (GPIO4)  DIO0=D1 (GPIO2)  RST -> 10k to 3V3
       SD   CS=D0 (GPIO1)
  GPS  RX=D7 (GPIO44) <- GPS TX ;  TX=D6 (GPIO43) -> GPS RX
  Buzzer D2 (GPIO3) via an NPN transistor (S8050/2N2222) if it draws > 20 mA
Power: LiPo -> SS12D00 switch -> XIAO BAT+/BAT- pads (the XIAO charges the LiPo over USB-C)
       XIAO 3V3 -> all modules
```
**Ra-02 notes:**
- It has castellated 2 mm-pitch pads, so solder fine wires or use an adapter board.
- Connect its antenna (IPEX/spring) **before** powering it. Transmitting without an antenna can damage it.

## Ground station
Swap the nRF24 on your NodeMCU ground station for the second **Ra-02** (same SPI bus), and add a 433 MHz antenna (spring for close range, Yagi for flight). The dashboard needs only small changes, plus new altitude, descent-rate, GPS and temperature/pressure panels.
