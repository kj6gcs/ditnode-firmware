# DitNode — Hardware Rev 0.1

**Development milestone:** `v0.5.0-alpha`  
**Known-working firmware:** `DitNode_Integrated_Hardware_Test` — Diagnostic Revision 2  
**Integrated hardware test:** November 25, 2026  
**Author:** Robby Wideman (KJ6GCS)

**Build | Experiment | Transmit | Share**

## Overview

DitNode is a modular CW practice and communication platform. Rev 0.1 establishes a soldered ESP32 hardware baseline with a CW key input, wired headphone sidetone, OLED status display, and wired Ethernet. It is a development prototype, not a finished product or an RF transmitter.

The first soldered unit successfully initialized all four subsystems and produced clean local audio during dit, dah, simultaneous paddle and straight-key tests. The integrated firmware uses raw key-down/key-up behavior; automatic iambic element timing is not yet implemented.

## Wiring diagram

![DitNode Rev 0.1 component-side wiring and net map](wiring-layout.png)

[Scalable SVG wiring diagram](wiring-layout.svg)

The diagram is a coordinate-based assembly reference, not a photograph or PCB fabrication drawing. Matching net labels identify connections; the tables below specify the actual wire endpoints.

## Hardware and software

| Component | Prototype selection |
|---|---|
| MCU | ESP32-WROOM-32, 30-pin development board |
| Prototyping board | Full-size ElectroCookie, A–J / 1–63 |
| Ethernet | HW-243 W5500 SPI module |
| Audio | Adafruit TLV320DAC3100 I2S DAC breakout (6309) |
| Display | ELEGOO 0.96-inch 128×64 SSD1306 I2C OLED, yellow/blue |
| Key input | Five-pin 3.5 mm TRS jack breakout |
| Assembly | Female socket headers, hookup wire, detachable eight-wire Ethernet harness |
| Power | USB via ESP32; VIN/USB rail to 5 V peripherals, regulated 3.3 V to OLED |

Development environment: Arduino IDE 2.x, Espressif Arduino ESP32 core 3.3.12, ESP32 Dev Module target. Libraries: Adafruit TLV320 I2S (tested 1.0.0), Adafruit BusIO (tested 1.17.4), Adafruit GFX, Adafruit SSD1306, and ESP32 core Wire, SPI, ETH, NetworkUdp, ESP_I2S and FreeRTOS facilities. GFX/SSD1306 versions were not recorded here.

## Board orientation and assembly conventions

View the board from the **component side**, with A1 at bottom left and J63 at top right. Numbers increase from left to right. A–E share one copper strip at each number; F–J share a separate strip. The two halves are isolated. Do not assume B5 and J5 are electrically connected.

ESP32 socket rows are A1–A15 and I1–I15, USB toward column 1. Verify actual GPIO silkscreen before soldering, particularly if using a different 30-pin board. All coordinates are component-side references, even when soldering from underneath (the view is mirrored). Use the wire-endpoint tables as the authority.

Upper positive rail: nominal 5 V (red). Lower positive rail: 3.3 V (yellow). Ground rails are bridged (black). Keep positive rails isolated. The nominal 5 V rail measured approximately 4.63 V during troubleshooting; this is an observation, not a guaranteed supply specification.

### ESP32 power

| From | To | Color |
|---|---|---|
| B1 | Lower positive rail (3.3 V) | Yellow |
| B2 | Common GND | Black |
| J1 | Upper positive rail (VIN/USB) | Red |
| J2 | Common GND | Black |
| Upper GND rail | Lower GND rail | Black |

Do not connect the 5 V rail to the ESP32 3.3 V pin. Do not connect an external power source in parallel with USB without checking the development board's power design.

### KEY1 — CW input

Jack footprint C25–C30; socket faces the operator. C25 is the unused footprint position in this layout. Verify jack pin numbering with a TRS plug and meter before assembly; switched contacts remain unused.

| Jack contact | Board pin | Wire endpoints | GPIO | Color |
|---|---|---|---|---|
| Tip / dit / straight key (pin 5) | C26 | B26 → J3 | 13 | White |
| Ring / dah (pin 2) | C29 | B29 → J5 | 14 | Green |
| Sleeve (pin 1) | C30 | B30 → GND | — | Black |
| Unused (pins 4, 3) | C27, C28 | NC | — | — |

Inputs are active-low with `INPUT_PULLUP`. Straight key uses tip and sleeve. No automatic key-type detection in this revision.

### DISP1 — OLED

| Signal | Module pin | Wire endpoints | GPIO | Color |
|---|---|---|---|---|
| GND | C35 | B35 → GND | — | Black |
| VCC | C36 | B36 → 3.3 V rail | — | Yellow |
| SCL | C37 | B37 → B14 | 22 | Blue |
| SDA | C38 | B38 → B11 | 21 | Green |

I2C address `0x3C`.

### AUDIO1 — TLV320DAC3100

| Signal | Module pin | Wire endpoints | GPIO | Color |
|---|---|---|---|---|
| VIN | C54 | B54 → 5 V rail | — | Red |
| GND | C55 | B55 → GND | — | Black |
| SCL | C56 | B56 → D37 | 22 | Blue |
| SDA | C57 | B57 → D38 | 21 | Green |
| DIN | C58 | **B58 → J6** | 27 | Green |
| WSEL | C59 | **B59 → J8** | 25 | White |
| BCK | C60 | **B60 → J7** | 26 | Blue |
| RST | I60 | **H60 → B5** | 4 | White |

Remaining DAC header pins are not connected: C61 MCLK, C62 SPK−, C63 SPK+; I56 BIAS, I57 AIN1, I58 AIN2, I59 IO, I61 HPR, I62 HPL, I63 MIC. The onboard headphone jack is used; speaker output is disabled. I2C address `0x18`. OLED and DAC share SDA/SCL; digital audio travels separately over I2S.

**Critical:** never attach DIN, WSEL or BCK to F–J at columns 58–60. Those strips belong to the opposite DAC header. Reset must connect to B5 (GPIO 4), not J5 (GPIO 14).

### ETH1 — W5500

Female header I19–I26. Each H location shares its I strip. The harness colors are specific to our eight-wire ribbon, not a standard signal color scheme.

| Header | Harness color | W5500 pin | Wire endpoints | ESP32 GPIO | Board wire color |
|---|---|---|---|---|---|
| I19 | Black | GND | H19 → GND | — | Black |
| I20 | White | RST | H20 → J10 | 32 | White |
| I21 | Gray | INT | H21 → J9 | 33 | White |
| I22 | Purple | SCS | H22 → B8 | 5 | White |
| I23 | Blue | SCLK | H23 → B9 | 18 | Blue |
| I24 | Green | MOSI | H24 → B15 | 23 | Green |
| I25 | Yellow | MISO | H25 → B10 | 19 | Green |
| I26 | Orange | 5V | H26 → 5 V rail | — | Red |

Leave W5500 3.3V and NC pins disconnected. Follow the module silkscreen, not a generic W5500 pinout. SPI clock: 10 MHz. W5500 mechanical mounting and cable strain relief are not finalized.

### Optional expansion (proposed, not validated)

| Header | Proposed wire endpoints | Signal |
|---|---|---|
| I40–I43 | H40 → GND; H41 → 3.3 V; H42 → E38; H43 → E37 | GND, 3.3 V, SDA, SCL |
| I46–I49 | H46 → GND; H47 → 5 V; H48 → B7; H49 → B6 | GND, 5 V, TX GPIO17, RX GPIO16 |

These are reserved layout proposals only; installation was not confirmed. UART logic is 3.3 V regardless of the proposed 5 V supply pin. Verify compatibility and power budget before attaching a peripheral.

## Firmware baseline

| Parameter | Value |
|---|---|
| Sketch | `DitNode_Integrated_Hardware_Test` |
| Diagnostic revision | 2 |
| Serial Monitor | 115200 baud |
| I2S | 44,100 samples/s, 16-bit stereo |
| Sidetone | Programmed 600 Hz, amplitude 4000 |
| DAC volume | −6 dB per channel |
| PLL settings | `setPLLValues(1, 2, 32, 0)` |
| Dividers | NDAC 16, MDAC 8, DOSR 128 |
| Key debounce | 5 ms |
| Ethernet | Native ESP32 ETH, W5500, DHCP |
| UDP | 7373, local subnet broadcast, one-peer discovery |
| Heartbeat / peer timeout | 250 ms / 1500 ms |

The PLL settings above reproduce the tested firmware; clock frequencies have not been independently measured. Separate FreeRTOS input and audio tasks keep local key sampling and sidetone processing independent of display refresh. UDP uses key-state broadcasts and sequence numbers; this is an experimental transport, not a reliable event-timing protocol.

Archive the actual tested `.ino` alongside this README before modifying it. This documentation package does not contain a reconstructed or untested replacement sketch.

## Validation — November 25, 2026

First soldered unit, node ID `04ECA87B8AC8`; DHCP assigned `192.168.0.170` during testing (not a fixed address).

| Test | Outcome |
|---|---|
| ESP32 boot, OLED and I2C scan | Pass; `0x18`, `0x3C` detected |
| DAC reset, I2S initialization and all logged DAC configuration steps | Pass |
| Local headphone sidetone | Clean tone reported |
| Dit, dah, both paddles and straight key | Recognized; local tone produced |
| GPIO 13 and GPIO 14 at startup | Both HIGH |
| W5500, DHCP, UDP socket initialization | Pass |
| Extended idle stability / sustained audio load | Not formally tested |
| Integrated two-node discovery and CW communication | Pending |
| Public internet / virtual channels | Not implemented |

Representative excerpt from the successful serial log:

```text
[I2C] Device found: 0x18
[I2C] Device found: 0x3C
[OK] I2S initialization
[OK] setCodecInterface
[OK] setPLLValues
[OK] setNDAC
[OK] setMDAC
[OK] setDOSR
[DAC] Configuration complete
[AUDIO] 600 Hz sidetone ready
[OLED] Ready
[KEY] GPIO 13 raw: HIGH
[KEY] GPIO 14 raw: HIGH
[KEY] Input task ready
[AUDIO] Task ready
[SYSTEM] Ready
[ETH] IP: 192.168.0.170
[UDP] Listening on 7373
```

## Lessons learned and bring-up checklist

Four misplaced wires were corrected: reset was on J5 instead of B5; DIN was on G58 instead of B58; WSEL was on G59 instead of B59; BCK was on J60 instead of B60. The reset error produced phantom dah keying. The missing I2S connections prevented audio; the DAC interface failure also cleared after the wiring repairs, although its precise electrical mechanism was not established.

- [ ] Disconnect USB and all other power sources; remove modules before continuity checks.
- [ ] Confirm positive rails are isolated from each other and ground; verify common grounds.
- [ ] Verify every wire against the tables, including C58→J6, C59→J8, C60→J7 and I60→B5.
- [ ] Confirm no continuity between J5 and I60, adjacent I2S strips, or C60 and I60.
- [ ] Install ESP32 first and verify rail voltages in DC voltage mode.
- [ ] Install modules with power disconnected; power up and inspect serial diagnostics.
- [ ] Confirm both inputs idle HIGH with no key connected; observe for unexpected transitions.
- [ ] Confirm clean local sidetone (check volume before wearing headphones).
- [ ] Connect Ethernet and confirm DHCP and UDP startup; test disconnect/reconnect separately.

Never use continuity or resistance mode on a powered circuit. A successful I2C address scan alone does not guarantee codec configuration or audio playback.

## Next development steps

1. Preserve Diagnostic Revision 2 as a known-working hardware baseline.
2. Implement a nonblocking CW keyer with selectable straight key, Iambic A and Iambic B modes, initially 15 WPM; add element memory, speed and paddle reversal controls.
3. Assemble the second unit using the corrected wiring reference.
4. Validate two-node communication and improve transport timing and recovery.
5. Develop menu controls, enclosure, and future Wi-Fi/ESP-NOW and internet virtual channels.

## License

Copyright © 2026 Robby Wideman (KJ6GCS). See the repository's DitNode Community Hardware License (DCHL) for applicable terms. This archive does not modify or replace that license.
