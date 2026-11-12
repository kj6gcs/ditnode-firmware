# DitNode v0.3.0-alpha
**Two-Way ESP-NOW Wireless Communication Test**

## Overview

DitNode is an experimental Morse code training and communication platform designed to enable two users to practice and exchange CW wirelessly using independent ESP32-based devices.

Version `0.3.0-alpha` introduces two-way wireless communication using Espressif's ESP-NOW protocol, allowing connected devices to exchange Morse key-down and key-up events without requiring a Wi-Fi router or internet connection.

This version focuses on validating wireless communication before integrating Bluetooth headphone audio.

## Features

- Bidirectional ESP-NOW communication between ESP32 devices.
- Automatic station discovery using broadcast messages.
- Physical Morse key input through GPIO 27.
- Real-time transmission of key-down and key-up events.
- Automatic switch debouncing (5 ms).
- Periodic key-state updates during transmission.
- Remote key timeout protection (500 ms).
- Serial Monitor diagnostics for local and received key events.
- Identical firmware on both devices.

## Hardware and Software Requirements

**Hardware:**
- Two original ESP32 development boards (tested with ESP32-D0WD-V3).
- Two momentary pushbuttons or straight keys.
- Breadboards and jumper wires.
- USB power supplies or USB connections to a computer.

**Development environment:**
- Arduino IDE 2.x
- ESP32 Arduino Core 3.3.12
- Built-in ESP32 Wi-Fi and ESP-NOW libraries

No additional third-party libraries are required for this wireless test.

## Wiring

| ESP32 Pin | Connection |
|---|---|
| GPIO 27 | One side of the Morse key |
| GND | Opposite side of the key |

The input uses the ESP32's internal pull-up resistor, so the key connects GPIO 27 to ground when pressed.

## Verified Test Results

Initial testing was conducted using two ESP32 development boards connected to separate serial ports (COM8 and COM9).

**Successfully demonstrated:**
- Both ESP32 devices initialized ESP-NOW.
- Both devices automatically detected the other station.
- Wireless communication operated in both directions.
- Local and remote key-down/key-up events were reported.
- Short keypresses and extended key holds were tested.

One remote-signal timeout occurred during testing. Subsequent extended key holds did not produce repeated timeout reports.

These results demonstrate functional bidirectional wireless key-state communication under the initial test conditions. Extended reliability testing has not yet been completed.

## Known Limitations

- Bluetooth headphone audio is disabled in this version.
- No audible local or received Morse sidetone.
- ESP-NOW broadcast packets are unencrypted and unauthenticated.
- No explicit pairing or station authorization.
- Packet sequence numbers are transmitted but not yet used to reject out-of-order packets.
- No Morse decoding, display, or training exercises.
- Connection reliability and range have not been extensively tested.

## Planned Development

The next development milestone will investigate simultaneous ESP-NOW communication and Bluetooth A2DP audio.

The goal is for each device to generate:
- A local sidetone when its own Morse key is pressed.
- A received tone when another station transmits.

Future development will also include interchangeable straight keys and iambic paddles, user-selectable audio settings, displays, and Morse training functionality.

## License

Copyright © 2026. All rights reserved.

DitNode firmware is currently under proprietary development. No general permission is granted to copy, modify, or redistribute original project code without authorization, except as permitted by applicable law.

A future open-source firmware release is planned. Hardware designs and manufacturing files will remain separately licensed.

Third-party software remains subject to its respective licenses.

## Development Status

**Experimental — Alpha**

This firmware is intended for testing and development and is not considered production-ready.