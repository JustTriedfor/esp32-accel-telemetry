"""Live plot + CSV log of the accelerometer telemetry from the receiver ESP32.

Usage:
    pip install pyserial matplotlib
    python plot_telemetry.py COM5                 # live plot
    python plot_telemetry.py COM5 --log run1.csv  # live plot + save every sample
"""
import argparse
import collections
import threading

import matplotlib.pyplot as plt
import serial
from matplotlib.animation import FuncAnimation

ap = argparse.ArgumentParser()
ap.add_argument("port", help="receiver serial port, e.g. COM5 or /dev/ttyUSB0")
ap.add_argument("--baud", type=int, default=115200)
ap.add_argument("--window", type=float, default=10.0, help="seconds shown on screen")
ap.add_argument("--log", help="CSV file to write all samples to")
args = ap.parse_args()

MAXPTS = 20000
t, x, y, z = (collections.deque(maxlen=MAXPTS) for _ in range(4))
lock = threading.Lock()
status = {"text": "waiting for data..."}


def reader():
    ser = serial.Serial(args.port, args.baud, timeout=1)
    log = open(args.log, "w", buffering=1) if args.log else None
    if log:
        log.write("t_s,x_g,y_g,z_g\n")
    while True:
        line = ser.readline().decode(errors="ignore").strip()
        if not line or line.startswith("t_s"):
            continue
        if line.startswith("#"):
            status["text"] = line.lstrip("# ")
            print(line)
            continue
        try:
            ts, xs, ys, zs = (float(v) for v in line.split(","))
        except ValueError:
            continue
        with lock:
            if t and ts < t[-1] - 1:   # TX rebooted / clock wrapped
                t.clear(); x.clear(); y.clear(); z.clear()
            t.append(ts); x.append(xs); y.append(ys); z.append(zs)
        if log:
            log.write(line + "\n")


threading.Thread(target=reader, daemon=True).start()

fig, ax = plt.subplots(figsize=(10, 5))
lx, = ax.plot([], [], label="X", lw=1)
ly, = ax.plot([], [], label="Y", lw=1)
lz, = ax.plot([], [], label="Z", lw=1)
ax.set_xlabel("time (s, transmitter clock)")
ax.set_ylabel("acceleration (g)")
ax.legend(loc="upper left")
ax.grid(alpha=0.3)
title = ax.set_title("")


def update(_):
    with lock:
        if not t:
            title.set_text(status["text"])
            return lx, ly, lz, title
        tt, xx, yy, zz = list(t), list(x), list(y), list(z)
    for line, data in ((lx, xx), (ly, yy), (lz, zz)):
        line.set_data(tt, data)
    ax.set_xlim(max(tt[0], tt[-1] - args.window), tt[-1] + 1e-3)
    ax.relim(); ax.autoscale_view(scalex=False)
    title.set_text(f"x={xx[-1]:+.3f}  y={yy[-1]:+.3f}  z={zz[-1]:+.3f} g   |   {status['text']}")
    return lx, ly, lz, title


anim = FuncAnimation(fig, update, interval=50, cache_frame_data=False)
plt.tight_layout()
plt.show()
