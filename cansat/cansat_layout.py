"""
CanSat layout - the single source of truth for the geometry.
Plain Python (no Fusion imports), so it can be checked outside Fusion.
The Fusion script (cansat_fusion.py) builds the model from these numbers.

All dimensions in millimetres. Z = 0 is the bottom of the can, +Z up (toward the parachute).
Envelope (ESA-style): everything except parachute, antenna and GPS inside 66 mm dia x 115 mm,
plus up to 45 mm above the can for parachute + attachment + antenna.

Edit the numbers here, then re-run the Fusion script.
"""
import math

CAN_D = 66.0          # outer diameter
CAN_H = 115.0         # height
WALL = 2.0            # shell wall
TOP_ALLOW = 45.0      # space allowed above the can (parachute, attachment, antenna)

DECK_D = 61.0         # deck plates (slide inside the 62 mm bore with clearance)
DECK_T = 2.0
COL_R = 26.0          # radius of the 3 support columns (M3 rod in a printed/brass sleeve)
COL_D = 6.0
COL_ANGLES = (90.0, 210.0, 330.0)
COLS = [(round(COL_R * math.cos(math.radians(a)), 2), round(COL_R * math.sin(math.radians(a)), 2)) for a in COL_ANGLES]

# deck bottom-face heights
Z_BOTCAP = 0.0        # bottom cap: 3 mm plate + 3 mm lip into the shell
Z_D1 = 13.0           # deck 1: ballast + battery base
Z_D2 = 75.0           # deck 2: XIAO ESP32-S3 + microSD
Z_D3 = 88.0           # deck 3: LoRa Ra-02 + MPU-6050
Z_D4 = 99.0           # deck 4: GPS + BME280
Z_TOPCAP = 109.0      # top cap: 3 mm lip + 3 mm plate (top face = 115)

# ---------------------------------------------------------------------------
# Printed structure
# kind: "disc" (d, t, holes=[(x,y,d)]), "tube" (od, id, h), "cyl" (d, h), "box" (w, l, h)
# pos = (x, y, z) of the bottom-centre (cyl/disc/tube) or bottom-centre of a box
# ---------------------------------------------------------------------------
def _col_holes(d=3.4):
    return [(x, y, d) for x, y in COLS]

STRUCTURE = [
    dict(name="Bottom cap", kind="disc", d=CAN_D, t=3.0, pos=(0, 0, Z_BOTCAP), color="orange", mass=9.0,
         holes=_col_holes() + [(-12, 8, 2.0), (-12, 4, 2.0), (-12, 12, 2.0), (-16, 8, 2.0), (-8, 8, 2.0)],  # + buzzer sound holes
         slots=[(12, 8, 7.0, 3.0)]),                       # switch actuator slot (x, y, w, l): flip ON/OFF from below
    dict(name="Bottom cap lip", kind="tube", od=CAN_D - 2 * WALL - 0.4, id=CAN_D - 2 * WALL - 4.4, h=3.0, pos=(0, 0, 3.0), color="orange", mass=3.0),
    dict(name="Shell", kind="tube", od=CAN_D, id=CAN_D - 2 * WALL, h=Z_TOPCAP + 3.0 - 3.0, pos=(0, 0, 3.0), color="white", mass=48.0),
    dict(name="Deck 1 (ballast/battery)", kind="disc", d=DECK_D, t=DECK_T, pos=(0, 0, Z_D1), color="orange", mass=6.0, holes=_col_holes() + [(0, 0, 8.0)]),
    dict(name="Deck 2 (flight computer)", kind="disc", d=DECK_D, t=DECK_T, pos=(0, 0, Z_D2), color="orange", mass=6.0, holes=_col_holes() + [(8, 16, 8.0)]),
    dict(name="Deck 3 (radio/IMU)", kind="disc", d=DECK_D, t=DECK_T, pos=(0, 0, Z_D3), color="orange", mass=6.0, holes=_col_holes() + [(8, 16, 8.0)]),
    dict(name="Deck 4 (GPS/baro)", kind="disc", d=DECK_D, t=DECK_T, pos=(0, 0, Z_D4), color="orange", mass=6.0, holes=_col_holes() + [(8, 16, 8.0)]),
    dict(name="Top cap lip", kind="tube", od=CAN_D - 2 * WALL - 0.4, id=CAN_D - 2 * WALL - 4.4, h=3.0, pos=(0, 0, Z_TOPCAP), color="orange", mass=3.0),
    dict(name="Top cap", kind="disc", d=CAN_D, t=3.0, pos=(0, 0, Z_TOPCAP + 3.0), color="orange", mass=9.0,
         holes=_col_holes() + [(22, 0, 3.0)]),                                                   # + antenna feed-through
    dict(name="Battery clip", kind="box", w=40.0, l=9.2, h=12.0, pos=(0, 0, Z_D1 + DECK_T), color="orange", mass=3.0,
         cutout=(34.6, 5.6)),                                                                    # holds the LiPo upright
    dict(name="Ballast box A", kind="box", w=30.0, l=13.0, h=14.0, pos=(0, 12.0, Z_D1 + DECK_T), color="orange", mass=4.0,
         cutout=(27.0, 10.0)),                                                                   # filled with lead sinkers
    dict(name="Ballast box B", kind="box", w=30.0, l=13.0, h=14.0, pos=(0, -12.0, Z_D1 + DECK_T), color="orange", mass=4.0,
         cutout=(27.0, 10.0)),
]
STRUCTURE += [dict(name=f"Column {i + 1}", kind="cyl", d=COL_D, h=Z_TOPCAP - 3.0, pos=(x, y, 3.0), color="grey", mass=4.0)
              for i, (x, y) in enumerate(COLS)]

# ---------------------------------------------------------------------------
# Electronics (board outline boxes; heights include the tallest part on the board)
# Dimensions from the sellers' listings / datasheets - measure yours before printing.
# ---------------------------------------------------------------------------
TOP2 = Z_D2 + DECK_T
TOP3 = Z_D3 + DECK_T
TOP4 = Z_D4 + DECK_T
ELECTRONICS = [
    # deck 1: LiPo standing upright in its clip, lead ballast in the two boxes either side
    dict(name="LiPo 523450 1000mAh", kind="box", w=34.0, l=5.2, h=50.0, pos=(0, 0, Z_D1 + DECK_T), color="silver", mass=20.0),
    dict(name="Lead ballast A", kind="box", w=26.0, l=9.0, h=12.0, pos=(0, 12.0, Z_D1 + DECK_T + 1.0), color="dark", mass=62.0),
    dict(name="Lead ballast B", kind="box", w=26.0, l=9.0, h=12.0, pos=(0, -12.0, Z_D1 + DECK_T + 1.0), color="dark", mass=62.0),
    # bottom bay (between bottom cap and deck 1): switch + buzzer
    dict(name="Power switch SS12D00", kind="box", w=11.6, l=4.4, h=5.0, pos=(12, 8, 3.0), color="black", mass=1.0),  # upside down, lever through the cap slot
    dict(name="Buzzer 12mm", kind="cyl", d=12.0, h=9.5, pos=(-12, 8, 3.0), color="black", mass=2.0),
    # deck 2
    dict(name="XIAO ESP32-S3", kind="box", w=21.0, l=17.8, h=4.5, pos=(-12.5, 1.0, TOP2), color="blue", mass=3.0),
    dict(name="microSD module", kind="box", w=18.0, l=18.0, h=3.5, pos=(9.5, 0.0, TOP2), color="red", mass=2.0),
    # deck 3
    dict(name="LoRa Ra-02 SX1278", kind="box", w=17.0, l=16.0, h=3.2, pos=(-11.0, 0, TOP3), color="green", mass=3.0),
    dict(name="MPU-6050 GY-521", kind="box", w=21.0, l=16.0, h=3.0, pos=(10.0, 0.0, TOP3), color="blue", mass=2.0),
    # deck 4
    dict(name="GPS u-blox M10 mini", kind="box", w=18.0, l=18.0, h=6.5, pos=(2.0, -4.0, TOP4), color="dark", mass=6.0),
    dict(name="BME280 (GY-BME280)", kind="box", w=15.0, l=11.0, h=2.5, pos=(-19.0, 0, TOP4), color="purple", mass=1.0),
]

# ---------------------------------------------------------------------------
# Above the can (inside the 45 mm allowance)
# ---------------------------------------------------------------------------
Z_TOP = CAN_H
# things with mass but no modelled shape
MISC = [dict(name="Wires, M3 rods, nuts, screws", mass=15.0)]

ABOVE = [
    dict(name="Eye bolt boss", kind="cyl", d=10.0, h=8.0, pos=(-6, 0, Z_TOP), color="grey", mass=3.0),
    dict(name="Parachute pack (packed)", kind="cyl", d=46.0, h=28.0, pos=(-6, 0, Z_TOP + 9.0), color="parachute", mass=18.0),
    dict(name="433MHz spring antenna", kind="cyl", d=6.0, h=32.0, pos=(22, 0, Z_TOP), color="gold", mass=1.0),
]

# ---------------------------------------------------------------------------
# Cuts in the shell: (name, axis-angle deg, z, width, height)  - radial windows/holes
# angle 180 = the -X side (USB-C of the XIAO faces that way), 0 = +X side
# ---------------------------------------------------------------------------
SHELL_CUTS = [
    ("USB-C charge port", 180.0, TOP2 + 2.2, 12.0, 7.0),
    ("Baro vent 1", 180.0, TOP4 + 2.5, 4.0, 4.0),
    ("Baro vent 2", 165.0, TOP4 + 2.5, 4.0, 4.0),
    ("Baro vent 3", 195.0, TOP4 + 2.5, 4.0, 4.0),
]

WIRING = """
XIAO ESP32-S3 pin map (all 3.3 V logic):
  I2C  SDA=D4 (GPIO5)  SCL=D5 (GPIO6)      -> BME280, MPU-6050 (shared bus)
  SPI  SCK=D8 (GPIO7)  MISO=D9 (GPIO8)  MOSI=D10 (GPIO9)  -> LoRa Ra-02 + microSD (shared bus)
       LoRa NSS=D3 (GPIO4)  DIO0=D1 (GPIO2)  RST -> 10k to 3V3
       SD   CS=D0 (GPIO1)
  GPS  UART RX=D7 (GPIO44) <- GPS TX ;  TX=D6 (GPIO43) -> GPS RX
  Buzzer: D2 (GPIO3) - drive it through an NPN (e.g. 2N2222/S8050) if it draws > 20 mA
  (LoRa RST is tied to 3V3 through 10k, which frees D2 - the Ra-02 resets fine at power-up)
Power: LiPo -> switch -> XIAO BAT+ / BAT- pads (XIAO charges the LiPo over USB-C).
       3V3 pin feeds every module (keep LoRa TX <= 10 mW / 10 dBm if your competition requires it).
"""


def all_items():
    return STRUCTURE + ELECTRONICS + ABOVE


def mass_budget():
    return sum(i.get("mass", 0.0) for i in all_items() + MISC)
