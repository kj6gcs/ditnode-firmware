
import sys
import serial
import sounddevice as sd
import numpy as np

# How to Use this Program with KJ6GC's CW Link PC Audio Sidetone
# Check comm port (serial port) your esp32 is on: py -m serial.tools.list_ports -v
# Run the program: py cw_link_pc_audio.py COM7[YOUR COMM NUMBER HERE]

# CW Link PC sidetone
SAMPLE_RATE = 48000
FREQUENCY = 700
VOLUME = 0.15
BLOCK_SIZE = 128

key_down = False
phase = 0.0
envelope = 0.0

def audio_callback(outdata, frames, time_info, status):
    global phase, envelope

    output = np.zeros(frames, dtype=np.float32)
    increment = 2 * np.pi * FREQUENCY / SAMPLE_RATE

    # 1 ms fade to prevent clicks.
    fade_step = 1.0 / (SAMPLE_RATE * 0.001)

    for i in range(frames):
        target = 1.0 if key_down else 0.0

        if envelope < target:
            envelope = min(target, envelope + fade_step)
        elif envelope > target:
            envelope = max(target, envelope - fade_step)

        output[i] = np.sin(phase) * VOLUME * envelope
        phase = (phase + increment) % (2 * np.pi)

    outdata[:, 0] = output

def main():
    global key_down

    if len(sys.argv) != 2:
        print("Usage: py cw_link_pc_audio.py COM5")
        sys.exit(1)

    port = sys.argv[1]

    print(f"Connecting to CW Link on {port}...")

    with serial.Serial(port, 115200, timeout=0.05) as esp:
        with sd.OutputStream(
            samplerate=SAMPLE_RATE,
            channels=1,
            dtype="float32",
            blocksize=BLOCK_SIZE,
            latency="low",
            callback=audio_callback,
        ):
            print("PC sidetone active: 700 Hz")
            print("Press Ctrl+C to exit.")

            try:
                while True:
                    raw = esp.readline()
                    if not raw:
                        continue

                    line = raw.decode(
                        "utf-8", errors="replace"
                    ).strip()

                    if line.startswith("LOCAL KEY DOWN:"):
                        key_down = True
                        print(line)

                    elif line == "LOCAL KEY UP":
                        key_down = False
                        print(line)

            except KeyboardInterrupt:
                key_down = False
                print("\nCW Link disconnected.")

if __name__ == "__main__":
    main()
