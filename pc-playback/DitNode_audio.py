
import argparse
import sys
import threading

import numpy as np
import serial
import sounddevice as sd

# =========================================================
# DitNode PC Audio Sidetone
# =========================================================
# Usage: py DitNode_audio.py COM6
#
# Supports both legacy firmware serial messages and
# the newer AUDIO:LOCAL / AUDIO:REMOTE event protocol.
#
# The ESP32 controls Morse element timing.
# This program only renders the received key states.

SAMPLE_RATE = 48000
BLOCK_SIZE = 128

LOCAL_HZ = 700.0
REMOTE_HZ = 850.0

VOLUME = 0.15
FADE_MS = 1.0


class Sidetone:
    def __init__(self):
        self.lock = threading.Lock()

        self.local_down = False
        self.remote_down = False

        self.phase_local = 0.0
        self.phase_remote = 0.0

        self.env_local = 0.0
        self.env_remote = 0.0

        self.fade_step = 1.0 / (
            SAMPLE_RATE * FADE_MS / 1000.0
        )

        self.step_local = (
            2.0 * np.pi * LOCAL_HZ / SAMPLE_RATE
        )
        self.step_remote = (
            2.0 * np.pi * REMOTE_HZ / SAMPLE_RATE
        )

    def set_key(self, station, down):
        with self.lock:
            if station == "local":
                self.local_down = down
            elif station == "remote":
                self.remote_down = down

    def stop(self):
        with self.lock:
            self.local_down = False
            self.remote_down = False

    def callback(self, outdata, frames, time_info, status):
        # Do not perform serial I/O or print from here.
        with self.lock:
            local = self.local_down
            remote = self.remote_down

        output = np.zeros(frames, dtype=np.float32)
        fade = self.fade_step

        for i in range(frames):
            target_local = 1.0 if local else 0.0
            target_remote = 1.0 if remote else 0.0

            self.env_local += max(
                -fade,
                min(fade, target_local - self.env_local)
            )
            self.env_remote += max(
                -fade,
                min(fade, target_remote - self.env_remote)
            )

            output[i] = VOLUME * (
                np.sin(self.phase_local) * self.env_local
                + np.sin(self.phase_remote) * self.env_remote
            )

            self.phase_local = (
                self.phase_local + self.step_local
            ) % (2.0 * np.pi)

            self.phase_remote = (
                self.phase_remote + self.step_remote
            ) % (2.0 * np.pi)

        outdata[:, 0] = output


def parse_event(line):
    """Identify local and remote key-state events."""

    if (
        line == "AUDIO:LOCAL:DOWN"
        or line.startswith("LOCAL KEY DOWN:")
        or line == "LOCAL KEY DOWN"
    ):
        return ("local", True)

    if (
        line == "AUDIO:LOCAL:UP"
        or line == "LOCAL KEY UP"
    ):
        return ("local", False)

    if (
        line == "AUDIO:REMOTE:DOWN"
        or line == "REMOTE KEY DOWN"
    ):
        return ("remote", True)

    if (
        line == "AUDIO:REMOTE:UP"
        or line == "REMOTE KEY UP"
    ):
        return ("remote", False)

    return None


def main():
    parser = argparse.ArgumentParser(
        description="DitNode PC sidetone playback"
    )
    parser.add_argument(
        "port",
        help="ESP32 serial port, e.g. COM6"
    )

    args = parser.parse_args()
    sidetone = Sidetone()

    print(f"Connecting to DitNode on {args.port}...")

    try:
        with serial.Serial(
            args.port,
            115200,
            timeout=0.1
        ) as esp:

            with sd.OutputStream(
                samplerate=SAMPLE_RATE,
                channels=1,
                dtype="float32",
                blocksize=BLOCK_SIZE,
                latency="low",
                callback=sidetone.callback,
            ):
                print(
                    "PC sidetone active: "
                    f"local {LOCAL_HZ:g} Hz, "
                    f"remote {REMOTE_HZ:g} Hz"
                )
                print("Press Ctrl+C to exit.")

                while True:
                    try:
                        raw = esp.readline()
                    except (
                        serial.SerialException,
                        OSError
                    ) as exc:
                        sidetone.stop()
                        print(
                            f"\nSerial connection lost: {exc}",
                            file=sys.stderr
                        )
                        return 1

                    if not raw:
                        continue

                    line = raw.decode(
                        "utf-8",
                        errors="replace"
                    ).strip()

                    if not line:
                        continue

                    event = parse_event(line)

                    if event is not None:
                        station, down = event

                        sidetone.set_key(station, down)

                        print(
                            f"{station.upper()} KEY "
                            f"{'DOWN' if down else 'UP'}"
                        )

                    elif line.startswith((
                        "DitNode",
                        "STATION",
                        "REMOTE STATION",
                        "ERROR:",
                        "ESP-NOW"
                    )):
                        print(line)

    except KeyboardInterrupt:
        print("\nDitNode audio stopped.")
        return 0

    except serial.SerialException as exc:
        print(
            f"\nUnable to open {args.port}: {exc}",
            file=sys.stderr
        )
        print(
            "Close Arduino Serial Monitor/Plotter "
            "and other serial programs, then retry.",
            file=sys.stderr
        )
        return 1

    except sd.PortAudioError as exc:
        print(
            f"\nUnable to start PC audio: {exc}",
            file=sys.stderr
        )
        return 1

    finally:
        sidetone.stop()

    return 0


if __name__ == "__main__":c
    sys.exit(main())
