# DitNode v0.7.0-alpha — CTRL1 development build

Copyright (C) 2026 Robby Wideman (KJ6GCS). GPL-3.0-only.

Based on the supplied v0.6.0-alpha sketch. No changes to the DITNODE2 Ethernet packet format, USB RX/TX telemetry, DAC setup or existing GPIO assignments. Connect v0.2.0-alpha remains the intended companion. Wi-Fi is deferred to a subsequent build.

## Install

Back up v0.6.0-alpha. Open DitNode_v070.ino in Arduino IDE 2.x, select ESP32 Dev Module, Espressif core 3.3.12 and the correct port. Use the same libraries as v0.6.0-alpha; Preferences is included in the ESP32 core. Close browser serial connections before uploading. Serial Monitor: 115200 baud.

CTRL1_ENABLED defaults to true. Set false before uploading to a board lacking the four external 10k pull-ups; unconnected input-only GPIOs otherwise float. With all four pull-ups fitted, the panel may be unplugged safely.

| Header | Function | GPIO |
|---|---|---|
| I32 | Ground | — |
| I33 | 3.3V pull-ups; unused at switches | — |
| I34 | UP | 34 |
| I35 | DOWN | 35 |
| I36 | MENU | 36 |
| I37 | OK | 39 |

## Operation

Main screen: UP/DOWN adjust 5–40 WPM; hold to repeat. OK cycles Straight, Iambic A, Iambic B. MENU opens settings. In menu UP/DOWN navigate; OK enters/exits edit; UP/DOWN adjust; MENU leaves edit or menu. Exit returns to RX/TX screen. Reverse swaps paddle inputs in iambic modes only. Edits are live requests, not a cancelable transaction; keyer applies when idle with released paddles. Settings automatically save after roughly 1.5 seconds without changes when keying is idle. Wait for [NVS] settings saved before disconnecting power. Existing browser/serial settings also persist. First boot defaults 13 WPM, Iambic B, no reversal.

## Validate

Check local audio, TX/RX text, Ethernet in both directions with existing v0.6 peer, Connect audio, each button, menu, hold repeat, paddle reversal, restart persistence. Test with key released before adjusting. Flash writes and menu rendering may affect timing; verify while receiving. No full ESP32 build or physical test was performed for this revision. Existing UDP limitations remain. Keep v0.6 available for rollback.
