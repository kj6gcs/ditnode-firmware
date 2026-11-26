# DitNode — v0.5.0-alpha

**Two-station wireless Morse code practice using ESP32, ESP-NOW, and Bluetooth headphones.**

> **Development status:** Experimental prototype. Bidirectional keying and Bluetooth audio have been tested successfully on two ESP32 stations with two OneOdio A70 headsets. This is not a radio transmitter and does not send RF Morse on amateur bands.

## Overview

DitNode connects two standalone Morse practice stations without a PC or internet connection. Each station reads a physical key or pushbutton, plays a local sidetone through its assigned Bluetooth headphones, and sends key-down/key-up events to the other station over ESP-NOW. The receiving station plays a separate-pitch sidetone.

**What's new in v0.5.0-alpha**

- **Two-way ESP-NOW:** either station can transmit key events to the other.
- **Dedicated Bluetooth headset assignment:** selects a specific OneOdio A70 by Bluetooth MAC address, even when both advertise the same device name.
- **Headset discovery mode:** with the assigned MAC left all-zero, discovered Bluetooth device names, MAC addresses, and RSSI are printed to Serial Monitor without accepting a connection.
- **Multiple key inputs:** left/right sideswiper contacts and an optional pushbutton.
- **Mixed sidetones:** 700 Hz for locally keyed CW and 850 Hz for received CW; both may sound together.
- **More responsive keying:** tested with **1 ms debounce** and **1 ms audio envelope** (updated from the original 3 ms / 4 ms settings).
- **Remote key-up recovery (proposed adjustment):** repeat held state every 20 ms, released state every 15 ms, and drop a stale remote tone after 150 ms. This addresses a reported issue where separate dits and dahs sound like one continuous tone; the revised settings still need two-station validation.

## Hardware

For **each station**:

| Component               | Notes                                                                                 |
| ----------------------- | ------------------------------------------------------------------------------------- |
| ESP32 development board | Original ESP32 with Bluetooth Classic support; tested with ESP32-D0WD-V3 (4 MB flash) |
| Morse key               | Homemade sideswiper/cootie or another normally-open contact key                       |
| OneOdio A70 headphones  | Bluetooth A2DP; each station uses its own pair                                        |
| USB power               | USB connection to a computer or suitable power supply                                 |
| Breadboard/jumper wires | For the prototype                                                                     |
| Optional pushbutton     | Alternate key input                                                                   |

### Wiring

The ESP32 uses its internal pull-up resistors. Each contact **closes to GND** when activated; do not apply external voltage to the key input pins.

| Connection                                | ESP32 pin |
| ----------------------------------------- | --------- |
| Sideswiper left contact                   | GPIO 25   |
| Sideswiper right contact                  | GPIO 26   |
| Optional pushbutton                       | GPIO 27   |
| Sideswiper common / other button terminal | GND       |

A sideswiper/cootie is **manually keyed**: either direction closes the same Morse signal. The firmware does not automatically generate dots and dashes or implement an iambic paddle keyer.

## Software requirements

- **Arduino IDE** with **ESP32 Dev Module** selected.
- **Espressif Arduino-ESP32 core 3.3.12** (tested version).
- **ESP32-A2DP library 1.8.12** by Phil Schatzmann (tested version).
- The included ESP32 Arduino Wi-Fi and ESP-NOW libraries.
- Serial Monitor set to **115200 baud**.

The firmware targets the original ESP32 with **Bluetooth Classic**. ESP32-S2 and ESP32-S3 are **not drop-in substitutes** for this A2DP-source implementation.

If sketch size requires it, select **Tools → Partition Scheme → Huge APP (3 MB No OTA / 1 MB SPIFFS)**.

## Firmware file

`CW_Link_v0_5_0_Two_Station_Sideswiper_Test.ino`

Use the **same firmware** on both boards, with the appropriate station ID.

## Configuration

### 1. Discover your headsets' Bluetooth MAC addresses

With the MAC addresses set to all zeroes, upload the sketch to one ESP32:

```cpp
const uint8_t HEADSET_1[6] = {0, 0, 0, 0, 0, 0};
const uint8_t HEADSET_2[6] = {0, 0, 0, 0, 0, 0};
```

Power on **one** A70 in Bluetooth pairing mode. Disconnect it from phones, computers, or other previously paired devices first. Open the Serial Monitor and watch for a discovery line like:

```text
BT DEVICE: OneOdio A70 | MAC: AA:BB:CC:DD:EE:FF | RSSI: -55
```

Record which _physical_ headset corresponds to that address. Turn it off, put the second A70 into pairing mode, and record its distinct address. All-zero addresses mean **discovery only**, so `BT: 0` and `ESP-NOW: WAITING` are normal during this step.

### 2. Assign one headset to each station

Replace the example bytes below with the **actual MAC addresses** read from the Serial Monitor:

```cpp
// Replace with Station 1 headset MAC address.
const uint8_t HEADSET_1[6] = {
  0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF
};

// Replace with Station 2 headset MAC address.
const uint8_t HEADSET_2[6] = {
  0x11, 0x22, 0x33, 0x44, 0x55, 0x66
};
```

Keep **both address arrays identical in both stations' sketches**. The firmware selects the correct headset based on `STATION_ID`.

### 3. Flash Station 1

Set:

```cpp
constexpr uint32_t STATION_ID = 1;
```

Upload to the first ESP32 and power on its assigned A70. The expected success messages include:

```text
MATCH: Assigned A70 headset
BLUETOOTH CONNECTED
ESP-NOW READY
```

### 4. Flash Station 2

Change **only** the station ID:

```cpp
constexpr uint32_t STATION_ID = 2;
```

Upload to the second ESP32 and power on its assigned A70. Do **not** accidentally reflash Station 1 with `STATION_ID = 1`.

### 5. Check the responsiveness settings

The original v0.5.0 draft used 3 ms debounce and 4 ms envelope. The two-station prototype felt noticeably more responsive after changing these lines to:

```cpp
constexpr uint32_t DEBOUNCE_MS = 1;
constexpr float ENVELOPE_MS = 1.0f;
```

These values **do not eliminate Bluetooth A2DP latency**. If switch bounce creates false key transitions, increase `DEBOUNCE_MS` (for example, back to 3 ms).

### 6. Apply the remote key timing adjustments (pending validation)

**Observed issue:** In early two-station testing, the receiving headset sometimes sounded as though the transmitting key stayed down continuously, even while the operator sent separate dits and dahs.

The firmware sends a key-state packet on each transition and also periodically repeats the current state. If a **KEY UP** transition packet is lost or delayed while Bluetooth A2DP and ESP-NOW share the ESP32 radio, the receiver can continue its tone until another release packet arrives or the remote timeout expires. This is a **working hypothesis**, not yet an identified root cause.

The original v0.5.0 settings were:

```cpp
constexpr uint32_t TX_HELD_MS = 40;
constexpr uint32_t TX_IDLE_MS = 100;
constexpr uint32_t REMOTE_TIMEOUT_MS = 500;
```

The **proposed diagnostic adjustment** is:

```cpp
constexpr uint32_t TX_HELD_MS = 20;
constexpr uint32_t TX_IDLE_MS = 15;
constexpr uint32_t REMOTE_TIMEOUT_MS = 150;
```

Change all three constants **on both stations**, preserving their respective station IDs. With these values, the receiver has more frequent opportunities to learn that a key was released, and a lost connection cannot hold a remote tone for as long.

**Tradeoffs:** More frequent packets increase airtime and workload. A 150 ms inactivity timeout may prematurely cut a held dah during radio interference. These values should not be considered optimized until actual keying tests confirm that they improve timing without adding dropouts. They do not guarantee delivery of short key transitions.

**Diagnostic:** Send `SOS` (`... --- ...`) from each station and compare the receiver's Serial Monitor output:

```text
REMOTE KEY DOWN
REMOTE KEY UP
REMOTE KEY DOWN
REMOTE KEY UP
```

If the DOWN/UP events are missing or delayed, investigate ESP-NOW packet loss or scheduling. If the events are correct but the audio sounds continuous, investigate the Bluetooth audio path and buffering. The 1 ms local responsiveness adjustment is separate from this remote key-up recovery adjustment.

## Testing

With both ESP32s powered and both A70s available for pairing:

1. Confirm each station connects to **its assigned headset**, not the other one.
2. Confirm both Serial Monitors display `ESP-NOW READY` and eventually `REMOTE STATION DETECTED!`.
3. Key Station 1 and verify its headset plays **700 Hz** while Station 2's headset plays **850 Hz**.
4. Key Station 2 and verify the reverse.
5. Try simultaneous keying; each station should mix local and remote sidetones.
6. Release both keys and confirm both tones stop.

| Keying action  | Station 1 headset | Station 2 headset |
| -------------- | ----------------- | ----------------- |
| Station 1 keys | 700 Hz local      | 850 Hz received   |
| Station 2 keys | 850 Hz received   | 700 Hz local      |
| Both key       | 700 Hz + 850 Hz   | 700 Hz + 850 Hz   |

## How it works

```text
Station 1                                      Station 2
Sideswiper / button                           Sideswiper / button
        |                                             |
        v                                             v
   ESP32 GPIO                                     ESP32 GPIO
        |                                             |
        +---- ESP-NOW key events <-------------------->+
        |                                             |
        v                                             v
Bluetooth Classic A2DP                       Bluetooth Classic A2DP
        |                                             |
        v                                             v
  A70 Headphones                                A70 Headphones
```

- **Transport:** ESP-NOW broadcast over Wi-Fi **channel 1**.
- **Payload:** packet magic, station ID, sequence number, and key state.
- **Transmission (latest proposed settings):** send immediately on key state changes; refresh about every **20 ms while held** or **15 ms while idle**. Original values were 40 ms and 100 ms, respectively.
- **Reception:** accept the opposite station ID; use sequence numbers to discard stale packets and permit recovery after a timeout.
- **Timeout (latest proposed setting):** silence a remote held tone after **150 ms** with no valid received packet (originally 500 ms).
- **Audio:** 44.1 kHz stereo PCM frames delivered to Bluetooth A2DP; 1 ms fade envelope in the currently tested configuration.
- **Startup:** Bluetooth connection is established before Wi-Fi/ESP-NOW is initialized.

## Known limitations

- **Bluetooth sidetone latency:** A2DP and headphone buffers create some delay even with the 1 ms firmware settings. A future wired/I2S audio path should offer substantially lower latency.
- **Bluetooth/Wi-Fi coexistence:** simultaneous A2DP and ESP-NOW on the original ESP32 is experimental; stability and range require more testing.
- **Headset dependency:** ESP-NOW does not start until that station's Bluetooth headphones connect. It cannot independently operate as a headless ESP-NOW node in this revision.
- **Broadcast privacy/security:** ESP-NOW traffic in this prototype is **unencrypted and unauthenticated**. Station ID and packet magic are filters, **not security controls**. Avoid using this protocol for sensitive information.
- **Packet loss and joined characters:** sending key transitions without acknowledgements can drop or distort brief dots, dashes, or gaps under interference. Missing KEY UP packets may merge separate elements into a continuous tone. The proposed faster release refresh and 150 ms timeout may help, but do not guarantee Morse timing accuracy.
- **Keying mode:** a cootie/sideswiper only; no automatic dit/dah timing, iambic keyer, decoder, or internet relay yet.
- **Two-station design:** IDs 1 and 2 are assumed; this version is not a general multi-user network.

## Troubleshooting

| Symptom                                       | Check                                                                                                                          |
| --------------------------------------------- | ------------------------------------------------------------------------------------------------------------------------------ |
| `BT: 0` and `ESP-NOW: WAITING`                | Confirm the assigned headset MAC is set, headphones are in pairing mode, and they're disconnected from other devices           |
| `HEADSET DISCOVERY MODE` appears              | The selected station's headset MAC is still all zeroes                                                                         |
| `LOCAL KEY DOWN: LEFT/RIGHT` never appears    | Confirm GPIO 25/26 wiring and that the moving common is connected to GND                                                       |
| `BUTTON` registers but not the sideswiper     | Check each fixed contact's separate GPIO wire and the moving lever's ground connection                                         |
| No `REMOTE STATION DETECTED!`                 | Confirm both ESP32s report `ESP-NOW READY`, use distinct station IDs, and share Wi-Fi channel 1                                |
| Headset connects, but sidetone feels delayed  | A2DP adds buffering; the 1 ms debounce/envelope settings may help responsiveness but won't eliminate A2DP delay                |
| False or repeated key transitions             | Increase debounce above 1 ms and inspect contact alignment / mechanical bounce                                                 |
| Remote CW sounds like a solid continuous tone | Check for missing `REMOTE KEY UP` events; try the proposed 20 ms held / 15 ms idle refresh and 150 ms timeout on both stations |
| Remote dahs suddenly cut off                  | The 150 ms proposed timeout may be too aggressive under packet loss; restore a longer timeout and compare logs                 |
| Wrong headset connects                        | Check both headset MAC assignments and confirm the correct `STATION_ID` was flashed                                            |

## Planned improvements

- Dedicated low-latency wired/I2S audio, including evaluation of the **Adafruit TLV320DAC3100** breakout.
- Reliable, acknowledged and/or redundant transmission of key events for better timing preservation, including timestamped diagnostics and explicit prioritization of release events.
- Explicit ESP-NOW peer pairing and authenticated communication.
- Better Bluetooth reconnect behavior and error recovery.
- Modular key modes: straight key, sideswiper, and electronic paddle/iambic keyer.
- Portable enclosure, power management, displays, practice modes, and future PCB designs.

## Version history

| Version          | Milestone                                                                                                                                                                                                           |
| ---------------- | ------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| v0.4.1-alpha     | Verified standalone sideswiper key input and A70 Bluetooth sidetone                                                                                                                                                 |
| **v0.5.0-alpha** | **Verified bidirectional ESP-NOW CW keying with two assigned A70 headsets; local responsiveness improved to 1 ms debounce/envelope. Remote joined-tone issue observed; proposed timing fix awaiting verification.** |

## Project

**DitNode** is an experimental Morse code practice project developed as part of **The Microphone of KJ6GCS**.

Firmware repository: [kj6gcs/cw-link-firmware](https://github.com/kj6gcs/ditnode-firmware)

**KJ6GCS** · _Build | Experiment | Transmit | Share._
