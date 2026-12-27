#!/usr/bin/env python3
import argparse
import collections
import re
import threading
import time

import matplotlib.animation as animation
import matplotlib.pyplot as plt
import serial
import serial.tools.list_ports

# Matches the last float/double on a line (ignores Zephyr timestamp prefixes)
FLOAT_RE = re.compile(r"[-+]?\d*\.\d+(?:[eE][-+]?\d+)?|[-+]?\d+(?:[eE][-+]?\d+)?")


def find_default_port():
    ports = sorted(serial.tools.list_ports.comports(), key=lambda p: p.device)
    for p in ports:
        if "ACM" in p.device or "USB" in p.device:
            return p.device
    return ports[0].device if ports else None


class SerialReader(threading.Thread):
    def __init__(self, port: str, baudrate: int, window_sec: float = 60.0):
        super().__init__(daemon=True)
        self.port = port
        self.baudrate = baudrate
        self.window_sec = window_sec
        self.times = collections.deque()
        self.values = collections.deque()
        self.lock = threading.Lock()
        self.running = True
        self.start_time = time.monotonic()

    def run(self):
        while self.running:
            try:
                # dsrdtr=True ensures Zephyr's DTR detection triggers immediately
                with serial.Serial(self.port, self.baudrate, timeout=0.1, dsrdtr=True) as ser:
                    ser.dtr = True
                    ser.reset_input_buffer()
                    print(f"Connected to {self.port} @ {self.baudrate} baud")

                    while self.running:
                        raw = ser.readline()
                        if not raw:
                            continue

                        line = raw.decode("utf-8", errors="ignore").strip()
                        if not line:
                            continue

                        # Strip Zephyr log prefix "[00:00:21.242,706] <inf> main: " if present
                        if ": " in line:
                            line = line.rsplit(": ", 1)[-1]

                        matches = FLOAT_RE.findall(line)
                        if not matches:
                            continue

                        try:
                            val = float(matches[-1])
                        except ValueError:
                            continue

                        now = time.monotonic() - self.start_time
                        cutoff = now - self.window_sec

                        with self.lock:
                            self.times.append(now)
                            self.values.append(val)
                            while self.times and self.times[0] < cutoff:
                                self.times.popleft()
                                self.values.popleft()

            except serial.SerialException as e:
                print(f"Serial error ({e}), retrying in 1s...")
                time.sleep(1.0)

    def stop(self):
        self.running = False


def main():
    parser = argparse.ArgumentParser(description="Arduino-style Serial Plotter (60s rolling window)")
    parser.add_argument("-p", "--port", default=find_default_port(), help="Serial port (e.g. /dev/ttyACM0)")
    parser.add_argument("-b", "--baud", type=int, default=115200, help="Baud rate (default: 115200)")
    parser.add_argument("-w", "--window", type=float, default=60.0, help="Time window in seconds (default: 60)")
    args = parser.parse_args()

    if not args.port:
        raise SystemExit("No serial ports found. Connect your board or pass -p /dev/ttyACM0.")

    reader = SerialReader(args.port, args.baud, args.window)
    reader.start()

    fig, ax = plt.subplots(figsize=(10, 5))
    (line_plot,) = ax.plot([], [], lw=1.5, color="#1f77b4")
    ax.set_title(f"Serial Plotter — {args.port} (Last {int(args.window)}s)")
    ax.set_xlabel("Time (s)")
    ax.set_ylabel("Value")
    ax.grid(True, linestyle="--", alpha=0.5)

    def update(_frame):
        now = time.monotonic() - reader.start_time
        cutoff = now - args.window

        with reader.lock:
            while reader.times and reader.times[0] < cutoff:
                reader.times.popleft()
                reader.values.popleft()
            xs = list(reader.times)
            ys = list(reader.values)

        line_plot.set_data(xs, ys)
        ax.set_xlim(max(0.0, now - args.window), max(args.window, now))

        if ys:
            ymin, ymax = min(ys), max(ys)
            pad = (ymax - ymin) * 0.1 if ymax != ymin else 0.05
            ax.set_ylim(ymin - pad, ymax + pad)

        return (line_plot,)

    ani = animation.FuncAnimation(fig, update, interval=33, blit=False, cache_frame_data=False)
    try:
        plt.show()
    finally:
        reader.stop()
        reader.join(timeout=1.0)


if __name__ == "__main__":
    main()
