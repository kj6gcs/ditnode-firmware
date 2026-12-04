# ![DitNode](docs/assets/headings/ditnode.svg)

**A Modular CW Communications and Training Platform**

*Open-source firmware | Source-available hardware*

**Developed by Robby Wideman (KJ6GCS)**

![Build | Experiment | Transmit | Share](docs/assets/tagline.svg)

---

## ![About DitNode](docs/assets/headings/about-ditnode.svg)

**DitNode** is an experimental Morse code (CW) communications and training platform with open-source firmware and source-available hardware designs built around the Espressif ESP32 microcontroller.

Originally developed under the working name **CW Link**, DitNode began as a project to create two wireless Morse code practice stations. The initial goal was simple: allow two people to practice sending and receiving Morse code together without needing an amateur radio transceiver.

As development progressed, the project evolved into a broader vision: a modular CW platform capable of supporting standalone practice, direct device-to-device communication, internet-connected CW channels, and potentially integration with amateur radio transceivers.

DitNode is intended to be accessible to beginners, useful to experienced CW operators, and approachable for electronics enthusiasts who enjoy building and modifying their own equipment.

The long-term goal is to offer DitNode as both a DIY hardware kit and a fully assembled device, while maintaining publicly available firmware and community-accessible hardware designs.

**DitNode is currently in early alpha development.** Features, hardware requirements, and implementation details are subject to change.

## ![Latest Development Milestone](docs/assets/headings/latest-development-milestone.svg)

**v0.7.0-alpha — Academy Phase 4 preview | Hardware Rev 0.1 + CTRL1 | December 4, 2026**

Two soldered DitNode prototypes operate together over Ethernet. Alpha Seven adds a validated four-button CTRL1 interface, scrolling OLED settings, persistent configuration and independently adjustable headphone RX/TX tones. The maintainer reports all adjustable-tone release checks passed with DitNode Connect v0.3.0-alpha. This builds on the working Alpha Six Ethernet and independent RX/TX decoding baseline.

| Area | Status |
| --- | --- |
| Two Rev 0.1 assemblies | Operational |
| Local keyer, headphone audio and OLED decoding | Demonstrated |
| Straight and Iambic A/B modes, 5–40 WPM | Implemented; exhaustive mode testing pending |
| Ethernet DHCP and UDP CW exchange (7373) | Demonstrated |
| Remote headphone audio | Demonstrated |
| Independent RX/TX decoding and OLED layout | Implemented; paired update reported working |
| DitNode Connect RX/TX text and audio | Paired update reported working |
| Sender WPM exchange and timestamp-based RX decoding | Implemented; detailed speed testing pending |
| CTRL1 buttons and scrolling settings menu | Maintainer validated |
| Persistent WPM, keyer mode, reversal and tones | Maintainer validated |
| Independent RX/TX headphone tones and local previews | Maintainer validated |
| Memory diagnostics (firmware + Connect development preview) | Maintainer validated |
| Academy Phase 1–2: training engine and character sending | Core functionality demonstrated; two-node practice isolation passed |
| Academy Phase 3: character receiving and Morse playback | Functional tests passed; reliability checks pending |
| Academy Phase 4: Echo Trainer | 25 of 28 hardware checks passed; three reliability checks pending |
| Wi-Fi and public internet CW channels | Planned |

Current development sketch: `DitNode_Academy_Phase4/DitNode_Academy_Phase4.ino`, with `Academy.h` and `MorsePlayback.h` in the same directory. Pair with [DitNode Connect](https://github.com/kj6gcs/ditnode-connect) v0.3.0-alpha **Academy Phase 4 preview**. Both applications retain their existing internal version identifiers. Earlier Alpha Seven, memory diagnostics and Academy Phase 2/3 sketches are rollback baselines. Alpha Seven retains Alpha Six’s `DITNODE2` Ethernet format; Rev 3 is incompatible with that LAN protocol. Disable `CTRL1_ENABLED` on boards without the external button pull-ups.

- [Previous v0.6.0-alpha prerelease](../../releases/tag/v0.6.0-alpha)
- [Previous v0.5.0-alpha prerelease](../../releases/tag/v0.5.0-alpha)
- [Hardware Rev 0.1 assembly and validation documentation](https://github.com/kj6gcs/ditnode-hardware)

**Development update — Academy Phase 4:** Character sending, receiving and Echo Trainer are implemented as ten-question A–Z sessions. Echo combines sample-timed hidden Morse prompts with physical-key answers, scoring and automatic progression. The maintainer reports 25 of 28 hardware checks passed, including standalone operation, playback at 5/40 WPM, straight key and Iambic A/B, early/stale answer rejection, replay and browser reconnection. Local WPM adjustment through Connect and CTRL1 was confirmed; the RX speed indicator is independent. The three remaining checks are two-node practice isolation, Ethernet recovery after practice and repeated memory snapshots. Phase 2 two-node isolation was demonstrated previously. Phase 5 expanded standalone training controls is next.

Earlier Bluetooth and ESP-NOW experiments remain part of the project's development history. This remains early alpha software; no new PCB or hardware revision is required.

## ![Project Goals](docs/assets/headings/project-goals.svg)

DitNode is being designed around several core principles:

- **Accessibility:** Make Morse code practice approachable for new operators.
- **Modularity:** Support interchangeable Morse keys, audio devices, and hardware configurations.
- **Flexibility:** Operate independently, directly with another DitNode, or through future networked communication services.
- **Experimentation:** Encourage hardware modifications, firmware development, and community collaboration.
- **Affordability:** Use readily available components and reproducible hardware designs whenever practical.
- **Openness:** Maintain open-source firmware and make hardware designs available for personal and community construction.

The intention is to build a platform that can evolve without requiring users to replace their entire system whenever new functionality becomes available.

## ![Current Hardware Prototype](docs/assets/headings/current-hardware-prototype.svg)

The two current prototypes use a soldered, socketed assembly on an ElectroCookie prototyping board. It replaces the earlier solderless breadboard arrangement for the integrated wired test.

| Component | Description |
| --- | --- |
| Microcontroller | ESP32-WROOM-32 family; ESP32-D0WD-V3 tested |
| Flash | 4 MB |
| Wired networking | HW-243 W5500 SPI Ethernet module |
| Audio | Adafruit TLV320DAC3100 I2S DAC with headphone output |
| Display | 0.96-inch SSD1306 OLED, 128 × 64, I2C |
| Morse input | 3.5 mm TRS jack for straight key or dual paddles |
| Prototyping | Soldered ElectroCookie board with removable modules |
| Power | USB-powered ESP32; common ground, separate 5 V and 3.3 V distribution |
| Optional CTRL1 | Four normally open SPST momentary buttons and four 10 kΩ external pull-ups |

### ![Hardware Interface Summary](docs/assets/headings/hardware-interface-summary.svg)

| Interface | ESP32 GPIO assignments |
| --- | --- |
| CW input | Dit / straight key: 13; dah: 14 |
| Shared I2C | SDA: 21; SCL: 22 |
| OLED | I2C address `0x3C` |
| Audio DAC | I2C address `0x18`; reset: 4 |
| I2S audio | BCLK: 26; WSEL: 25; DOUT: 27 |
| Ethernet SPI | SCLK: 18; MISO: 19; MOSI: 23; CS: 5 |
| Ethernet control | Reset: 32; interrupt: 33 |
| CTRL1 | UP: 34; DOWN: 35; MENU: 36 (VP); OK: 39 (VN) |

**CTRL1 wiring (component-side coordinates):**

| Header | Connection | Wire color |
| --- | --- | --- |
| I32 | Common GND via H32 or J32 to GND rail | Black |
| I33 | 3.3 V via H33 to lower positive rail; unused at button panel | Yellow |
| I34 | UP via H34 to J12 | White |
| I35 | DOWN via H35 to J11 | White |
| I36 | MENU via H36 to J14 | White |
| I37 | OK via H37 to J13 | White |

Each signal requires its own 10 kΩ resistor to the 3.3 V strip (F33–J33); use separate available pads or insulated extensions. Each normally open switch connects its signal to common ground when pressed. GPIO34/35/36/39 have no internal pull-ups; do not connect them to 5 V. The CTRL1 harness uses five conductors for the mechanical buttons. Verify resistance, continuity and powered HIGH/LOW levels before use.

For exact soldering coordinates, harness colors, and continuity checks, consult the archived Rev 0.1 wiring documentation rather than treating this summary as a complete assembly guide.


### ![Current Wiring and Assembly Layout](docs/assets/headings/current-wiring-and-assembly-layout.svg)

The following layout documents the validated Hardware Rev 0.1 assembly, including the corrected DAC reset and I2S connections. Optional expansion headers shown in the layout are proposed, not validated. The updated drawing includes the validated CTRL1 header and its soldering coordinates; use the CTRL1 table above for the button harness and pull-up details.

[![DitNode Rev 0.1 + CTRL1 wiring and assembly layout](docs/assets/wiring-layout.png)](docs/assets/wiring-layout.png)

[Full-resolution PNG](docs/assets/wiring-layout.png) · [Scalable SVG](docs/assets/wiring-layout.svg)

The prototype is not a finalized PCB design. Future revisions may incorporate dedicated boards, power management, battery operation, additional controls, and enclosures. The four-button CTRL1 controls are already implemented and validated. Earlier wireless prototypes used Bluetooth Classic A2DP and ESP-NOW; those transports are not enabled in the current integrated wired sketch.

## ![Firmware Development Status](docs/assets/headings/firmware-development-status.svg)

DitNode firmware uses the Arduino framework and Espressif's ESP32 board support package.

### ![Development Milestones](docs/assets/headings/development-milestones.svg)

| Version | Milestone | Status |
| --- | --- | --- |
| v0.2.0-alpha | Initial Bluetooth CW audio testing | Demonstrated |
| v0.3.0-alpha | ESP-NOW peer discovery and key event exchange | Demonstrated |
| v0.4.0-alpha | Combined ESP-NOW and Bluetooth audio experimentation | Experimental |
| v0.5.0-alpha | Rev 0.1 soldered wired hardware integration, Diagnostic Revision 2 | Local hardware validated |
| Diagnostic Rev 3 / Rev 3 Connect | Timed keyer, local decoder and USB audio telemetry | Demonstrated |
| v0.6.0-alpha | Integrated Ethernet CW, independent RX/TX decoders, paired Connect v0.2.0-alpha | Maintainer reports working |
| v0.7.0-alpha | CTRL1, persistent settings, independent RX/TX tones, Connect v0.3.0-alpha | Maintainer validated |
| Alpha Seven diagnostics preview | Firmware memory reporting and Connect System diagnostics | Maintainer validated |
| Academy Phase 2 preview | Firmware training engine, character sending, local practice routing | Demonstrated; two-node isolation tested |
| Academy Phase 3 preview | Sample-timed Morse playback, character receiving, OLED and Connect controls | Functional hardware tests passed; reliability pending |
| Academy Phase 4 preview | Echo Trainer and per-question answer windows | 25/28 hardware checks passed |
| Next development cycle | Expanded standalone training controls | Planned |
| Future | Wi-Fi networking and additional training exercises | Planned |
| Future | Internet-connected CW channels and external transceiver integration | Concept |

Version numbers describe development snapshots, not stable releases.

### ![Features Demonstrated](docs/assets/headings/features-demonstrated.svg)

- Physical straight key and dual-paddle input; automatic keyer with selectable Straight, Iambic A and Iambic B modes.
- Configurable 5–40 WPM, default 13 WPM; clean wired headphone audio with independent 300–1,000 Hz RX/TX tones (600 Hz defaults), 44.1 kHz, 16-bit stereo.
- Shared I2C OLED/DAC and I2S audio output.
- Separate local TX and remote RX Morse decoding, expanded punctuation and rolling 63-character buffers per direction.
- Eight-row OLED: two status rows, RX sequence and three received text rows, TX sequence and one transmitted text row.
- Ethernet DHCP and local UDP key-state exchange, with sender timestamps and configured WPM in the new packet format.
- USB serial configuration, diagnostics and independent RX/TX text, status and keying telemetry for DitNode Connect.
- Four-button CTRL1 interface: UP/DOWN adjust WPM, OK cycles keyer mode, MENU opens settings. In the menu, UP/DOWN navigate or adjust, OK selects or finishes editing, MENU returns. Holding UP/DOWN repeats adjustments.
- Scrolling settings menu includes speed, mode, paddle reversal, TX and RX tone (25 Hz menu steps), character sending/receiving/Echo practice and exit. Tone edits preview locally for 350 ms when idle; CW activity cancels the preview.
- Preferences/NVS stores WPM, mode, reversal and both tones after approximately 1.5 seconds without changes while idle.
- Memory diagnostics preview: on-demand flash, sketch, heap, largest free block, PSRAM and uptime reporting through USB serial and Connect.
- Academy: firmware-owned exercise discovery, ten-question A–Z sessions, scoring and local-only practice. Sending uses the physical CW decoder; receiving uses sample-timed playback and typed or CTRL1-selected answers; Echo combines audible prompts with physical-key answers and per-question answer windows.
- Earlier Bluetooth audio and ESP-NOW key event exchange experiments.

The maintainer reports the paired software working; individual edge cases and measured timing remain to be characterized.

### ![Known Limitations](docs/assets/headings/known-limitations.svg)

- `DITNODE2` UDP packets are incompatible with Rev 3; update both peers. Current LAN implementation supports one peer and is not a reliable delivery protocol.
- Lost UDP transitions may lose Morse elements; heartbeat/timeout restore tone state, not missing characters. Hardware RX audio follows packet arrival timing without a jitter buffer.
- RX decoding uses sender timestamps and configured WPM, not adaptive straight-key speed estimation.
- RX and TX text buffers retain only 63 characters each. Selectable prosign modes remain unimplemented.
- Exhaustive Iambic A/B squeeze behavior, mixed-speed decoding, packet loss recovery, long-duration stability and measured end-to-end latency remain testing goals.
- Bluetooth and ESP-NOW are not enabled in the current wired baseline. Wi-Fi, browser-originated CW keying and public internet services remain planned.

- Academy sessions currently use A–Z and ten questions; scores are held in RAM. Configurable pools, session lengths, persistent progress and standalone RX hints are deferred. Farnsworth spacing is implemented in the playback engine but has no effective-speed control in the current single-character exercise.
- Phase 4 two-node practice isolation (including incoming CW muting), return-to-operate recovery and repeated memory snapshots remain outstanding. Phase 4 endpoint speed and reconnect/replay checks were reported passed.

The complete system remains experimental, not production-ready.

### Memory diagnostics and development baseline

The maintainer recorded the following measurements on the Alpha Seven diagnostics preview, initially at 22 seconds of uptime and again at 627 seconds after extensive CW keying. All listed memory measurements were identical at both snapshots.

| Measurement | Diagnostics baseline | Academy Phase 2 | Academy Phase 3 |
| --- | ---: | ---: | ---: |
| Physical flash | 4,194,304 B | 4,194,304 B | 4,194,304 B |
| Running sketch | 631,840 B | 635,616 B | 637,680 B |
| Reported update space estimate | 1,310,720 B | 1,310,720 B | 1,310,720 B |
| Internal heap total | 361,492 B | 361,192 B | 361,160 B |
| Internal heap free | 267,108 B (73.9%) | 266,428 B (73.8%) | 265,888 B (73.6%) |
| Minimum free heap | 266,868 B | 266,188 B | 265,640 B |
| Largest free block | 110,580 B | 110,580 B | 110,580 B |
| PSRAM | Not detected | Not detected | Not detected |

Phase 2 measurements were unchanged between 109 and 1,060 seconds. Phase 3 was measured at 631 seconds after extensive use: its sketch is 2,064 bytes larger than Phase 2 and 5,840 bytes (0.92%) larger than the pre-Academy baseline. The largest free block remains 108 KiB. Phase 3 currently has one reported measurement, not a longitudinal leak test. The update-space estimate is not a verified maximum application partition size. Check the Arduino compilation summary for the actual limit. No Phase 4 memory measurements have been reported yet. These measurements support continued Academy development on the existing 4 MiB ESP32 without requiring additional storage.


## ![Planned Features and Roadmap](docs/assets/headings/planned-features-and-roadmap.svg)

**Implemented milestones and remaining development goals**

This roadmap records completed milestones as well as future development goals. Checked items are implemented; unchecked items remain planned or require further validation. Alpha Seven implements and validates the physical CTRL1 controls, scrolling OLED settings menu, persistent configuration and adjustable RX/TX tones. Future goals are not release commitments.

### ![Phase 1 — Core Hardware and CW Functionality](docs/assets/headings/phase-1-core-hardware-and-cw-functionality.svg)

- [x] Integrated wired audio, physical key inputs, OLED and Ethernet on Rev 0.1.
- [x] Automatic iambic keyer with A/B modes and selectable straight key mode.
- [x] Configurable CW speed (5–40 WPM, default 13 WPM).
- [x] Paddle reversal.
- [x] Independent adjustable RX/TX tone frequencies.
- [ ] Adjustable element spacing and physical headphone volume controls.
- [x] Standalone Morse practice and local decoding.
- [ ] Detailed timing and mode validation.

### ![Phase 2 — Direct Device-to-Device Communication](docs/assets/headings/phase-2-direct-device-to-device-communication.svg)

- [x] Assemble and operate the second soldered prototype.
- [x] Demonstrate local Ethernet CW exchange between integrated nodes.
- [x] Transmit generated CW keying events with sender timing and WPM.
- [ ] Improve timing, recovery, reconnect behavior and device identification; distinguish link, IP and UDP readiness, expose the assigned IP address, and add network diagnostics.
- [ ] Revisit ESP-NOW and Bluetooth audio integration as selectable options.

### ![Phase 3 — Display and Training Interface](docs/assets/headings/phase-3-display-and-training-interface.svg)

- [x] On-device menu navigation and four-button configuration controls.
- [x] CW speed and operating mode configuration via buttons, serial and Connect.
- [x] Persistent configuration and independent RX/TX tones.
- [x] Dedicated character sending and receiving exercises.
- [x] Echo Trainer (single-character prompts).
- [ ] Word/group and callsign exercises.
- [x] Independent RX/TX decoding and visual feedback.
- [ ] Reference charts and training progress indicators.

#### DitNode Academy — firmware-resident training roadmap

Academy is the working name for the integrated CW training subsystem. Its phase numbering is independent of the broader project phases above and below. The firmware owns exercise definitions, prompt generation, session state, answer validation and scoring; persistent progress storage remains planned. DitNode Connect discovers available exercises from the device and acts as a graphical interface, not as the required training engine. Standalone operation using the OLED, CTRL1, physical key and headphones remains a core requirement.

| Academy phase | Scope | Status |
| --- | --- | --- |
| 0 | Firmware memory diagnostics and Connect display | Maintainer validated |
| 0.1 | Initial baseline and sustained keying snapshots | Complete for initial tests; longer/network tests remain |
| 1 | Reusable firmware training engine, session lifecycle and local-only practice mode | Core functionality demonstrated |
| 2 | Character sending: display a prompt, decode physical key input, validate and score | Core functionality demonstrated; Phase 2 LAN isolation passed |
| 3 | Character receiving: generated Morse prompts and answer entry | Functional tests passed; reliability pending |
| 4 | Echo trainer: hear and send back characters | Functional tests passed; three reliability checks pending |
| 5 | Expanded standalone OLED/CTRL1 practice selection and controls | Basic TX/RX/Echo controls implemented; next development phase |
| 6 | Dedicated Connect Practice tab and expanded session controls | Basic Academy panel and discovery implemented; dedicated tab planned |
| 7 | Persistent scores, progress tracking and adaptive learning | Planned |
| 8 | Callsign recognition and simulated QSOs | Planned |

Additional training goals include configurable session lengths, character sets, hint/repeat options, word and character-group practice, Koch-style progressive introduction and Farnsworth spacing. Exercise playback should use synthesized Morse rather than prerecorded audio. Practice keying and generated prompts must remain local and must not be transmitted as live Ethernet or future radio traffic. Normal operating mode and existing keyer settings should remain available when practice ends.

The Phase 4 preview reuses `Academy.h` for session state and scoring and `MorsePlayback.h` for sample-count playback. Echo associates decoded characters with a per-question answer-window token captured at the first mark. Playback, replay and stop close the window; it reopens after playback, a guard interval and keyer idle. Only matching open-window answers are accepted. Generated prompts and practice keying remain local by design. Two-node verification remains pending for this build.

### ![Phase 4 — Networked CW Communication](docs/assets/headings/phase-4-networked-cw-communication.svg)

- [x] Wired Ethernet transport.
- [ ] Direct cable connection without DHCP infrastructure: link-local addressing with conflict handling, and physical cable compatibility testing.
- [ ] Wi-Fi transport, automatic Ethernet/Wi-Fi selection and browser-assisted provisioning.
- Internet-based communication through a server or relay.
- Virtual CW channels or bands with multiple operators and on-device channel selection.
- Potential interoperability with compatible CW communication services.

Internet-based channels would exchange Morse keying information rather than transmit actual RF signals.

### ![Phase 5 — Hardware Expansion](docs/assets/headings/phase-5-hardware-expansion.svg)

- Dedicated DitNode PCB design and published schematics, Gerbers and fabrication files.
- [x] Modular CTRL1 controls and physical key connections.
- [ ] Portable and battery-powered configurations.
- 3D-printable enclosures and accessories; Rev 0.1B mounting tray prototyped, final enclosure fit and W5500 carrier still in development.
- [ ] Optional STORAGE1 microSD expansion for additional lesson packs, word lists, profiles, training history and logs. Proposed shared SPI bus with independent chip select; GPIO16 is a candidate, subject to pin and bus-compatibility testing.
- [ ] Evaluate larger flash and PSRAM-capable ESP32 variants for future graphical interfaces and demanding features; no controller upgrade is currently required.
- DIY kits and preassembled hardware options.

Built-in exercises should remain usable without a memory card. MicroSD would expand file storage, not internal SRAM or the firmware application partition. Use internal flash for the engine and basic lessons, RAM for active sessions and real-time processing, and optional storage for expanded content. Preserve the existing module interfaces wherever practical.

### ![Future Possibilities](docs/assets/headings/future-possibilities.svg)

External amateur radio transceiver keying interfaces, receive/transmit audio integration, additional wireless methods, multi-node networks, and integrated CW transceiver hardware remain exploratory concepts. Future RF-transmitting hardware would require appropriate circuit design, safety considerations and regulatory compliance.

## ![Development Requirements](docs/assets/headings/development-requirements.svg)

### ![Hardware and Environment](docs/assets/headings/hardware-and-environment.svg)

- Original ESP32 (ESP32-WROOM-32 family); ESP32-D0WD-V3 with 4 MB flash tested.
- Arduino IDE 2.x, board selection **ESP32 Dev Module**.
- Tested board package: `esp32 by Espressif Systems`, version `3.3.12`.
- Rev 0.1 peripherals as described in the hardware section.

Earlier Bluetooth Classic A2DP firmware requires the original ESP32's Bluetooth Classic capabilities. ESP32-S3 and ESP32-C3 are not supported by those sketches. The current wired baseline does not require Bluetooth Classic, but other ESP32 families have not been validated and are not currently supported targets.

### ![Software Dependencies](docs/assets/headings/software-dependencies.svg)

| Package / Library | Purpose | Required for |
| --- | --- | --- |
| [Arduino ESP32 Core](https://github.com/espressif/arduino-esp32) | Board support, native ETH, NetworkUDP, I2S, SPI, Wire, ESP-NOW | All applicable sketches |
| Adafruit TLV320 I2S | TLV320DAC3100 configuration | Rev 0.1 wired audio |
| Adafruit BusIO | I2C/SPI library dependency | Rev 0.1 |
| Adafruit SSD1306 | OLED driver | Rev 0.1 |
| Adafruit GFX Library | Display graphics | Rev 0.1 |
| [ESP32-A2DP](https://github.com/pschatzmann/ESP32-A2DP) | Bluetooth Classic audio | Earlier wireless sketches |
| [Arduino Audio Tools](https://github.com/pschatzmann/arduino-audio-tools) | Optional audio development utilities | Earlier wireless experiments |

Adafruit TLV320 I2S 1.0.0 and Adafruit BusIO 1.17.4 were used during development. Exact versions of the remaining third-party libraries have not been recorded. ESP-NOW and the native Ethernet and I2S interfaces are provided by the ESP32 core.

## ![Building and Uploading the Firmware](docs/assets/headings/building-and-uploading-the-firmware.svg)

1. Install [Arduino IDE](https://www.arduino.cc/en/software) 2.x.
2. In Boards Manager, install `esp32 by Espressif Systems` version `3.3.12`.
3. Install the libraries applicable to the desired sketch using Library Manager, or the library's documented installation procedure.
4. For Rev 0.1, consult the archived wiring documentation, verify all connections with power disconnected, and check power rail voltages before installing peripherals.
5. Connect the ESP32 by USB, select **ESP32 Dev Module** and the correct serial port.
6. Open `DitNode_Academy_Phase4/DitNode_Academy_Phase4.ino` with both headers alongside it, compile and upload. Set `constexpr bool CTRL1_ENABLED=false;` on boards without CTRL1 pull-ups before compiling. Alpha Six and Seven share the Ethernet packet format. Preserve older sketches for rollback.
7. Open Serial Monitor at **115200 baud**. Confirm DAC configuration, OLED initialization and input task startup; connect Ethernet to a DHCP-enabled LAN and verify the IP address and UDP listener.
8. Test local keying, TX decoding and headphone sidetone at a safe volume.
9. Connect both devices to the same LAN and send E, T, S, O and CQ in each direction. Check RX OLED and remote headphones.
10. Close Serial Monitor and connect using [DitNode Connect v0.3.0-alpha Academy Phase 4 preview](https://github.com/kj6gcs/ditnode-connect). Enable audio and verify independent RX/TX text, volume and frequency controls. Test the physical buttons, menu, tone previews and settings retention after reboot. Test different configured speeds and disconnect recovery before relying on the setup.

Serial commands (115200 baud, newline-terminated): `a`, `b`, `straight`, `wpm 13` (5–40), `clear`, `txtone 700`, `rxtone 500`, `testtone 550`. Tone commands accept 300–1,000 Hz. Test tones are local only. Settings persist after an idle save. The current Academy preview additionally accepts `system info` and reports `[SYSINFO]`; compatible Connect preview builds provide the System diagnostics panel. Record the compile-time program storage and dynamic memory summary when evaluating new features.

### Academy operation and validation

Set keyer mode, WPM and RX/TX tones before starting a session. On the OLED, MENU opens settings; choose **Practice: Char TX**, **Practice: Char RX** or **Practice: Echo**. On Connect, select the firmware-discovered exercise in the DitNode Academy section.

| Exercise | Operation |
| --- | --- |
| Character sending (`char_tx`) | Send the displayed letter using the physical key. The existing decoder evaluates completed characters automatically. OK toggles the hint; MENU exits. |
| Character receiving (`char_rx`) | Listen to automatic Morse prompts through the DAC or browser. In Connect, type A–Z and submit after playback; use Replay or Show hint as needed. Standalone: UP/DOWN select letters (hold to scroll); OK submits; short MENU replays; hold MENU about 800 ms to exit. At completion, short MENU exits. |
| Echo trainer (`char_echo`) | Listen to the hidden prompt, wait for Send CW, then echo it using the physical key. Short MENU replays, hold MENU about 800 ms exits, OK toggles the hint; UP/DOWN unused. At completion, short MENU exits. No typed answers. |

All three exercises have ten randomized A–Z questions. Exit explicitly before starting another session or changing keyer settings. Practice remains local after completion until exit. Browser audio must be enabled before playback; replay if reconnecting mid-prompt. The displayed standalone RX letter is the selected answer, not the hidden target.

| USB command (115200 baud) | Purpose |
| --- | --- |
| `practice list` | Discover exercises |
| `practice start char_tx` / `practice start char_rx` / `practice start char_echo` | Start exercise |
| `practice status` | Request session state |
| `practice hint` | Toggle hint |
| `practice repeat` | Replay RX or Echo prompt |
| `practice answer 1 K` | Submit K for current RX question 1, after playback |
| `practice stop` | Return to operate |
| `system info` | Memory snapshot |

Host tests are distributed in the Phase 4 package. With g++ and Node.js installed, run these from the extracted package root (the Connect test expects `connect/index.html` alongside the tests directory):

```bash
g++ -std=c++11 tests/academy_test.cpp -o academy_test
./academy_test
g++ -std=c++11 tests/playback_test.cpp -o playback_test
./playback_test
node tests/connect_test.cjs
```

Use `.exe` output names on Windows. Host tests do not replace ESP32 or hardware testing. Phase 4 host tests passed and the maintainer reports 25 of 28 hardware checks passed. Two-node isolation, Ethernet recovery and repeated memory measurements remain pending.

Earlier sketches have different hardware requirements and may use different pin assignments or serial settings. Consult the selected sketch before connecting hardware.

**Important:** DitNode is experimental electronics hardware. ESP32 GPIO pins are not generally 5 V tolerant. Perform continuity and resistance tests only with power disconnected; use DC voltage mode for powered measurements.

## ![Communication Architecture](docs/assets/headings/communication-architecture.svg)

DitNode is being developed around the idea that Morse keying, audio output, and communications transport should remain logically separate.

The current wired implementation exchanges generated CW keying states, sender timestamps and configured WPM using `DITNODE2` UDP broadcasts on port 7373. RX decoding is independent of TX decoding. USB telemetry carries both paths to DitNode Connect, which recreates audio using Web Audio. Alpha Seven adds `[TONES] TX RX` telemetry without changing existing messages or the Ethernet packet format. Local settings and headphone pitch do not alter CW timing. The following broader modular architecture remains the design goal:

**Input and User Interface**

Physical Morse keys, buttons, display controls, and configuration.

**CW Processing**

Key event handling, timing, sidetone generation, practice logic, and optional decoding. The Academy subsystem separates local practice sessions from live transport and exposes exercise/session information to Connect through USB serial. `MorsePlayback.h` generates bounded sample-count plans for headphone and browser playback; no additional audio task is required.

**Communication Transport**

Selectable communication methods, potentially including:

- Local-only operation.
- Wired Ethernet / UDP communication.
- ESP-NOW peer-to-peer communication.
- Wi-Fi and internet communication.
- External radio interfaces.

This architecture is a design goal and has not yet been fully implemented as an interchangeable transport system.

The objective is to allow future communication methods to be added without redesigning the entire CW processing system.

## ![Amateur Radio and RF Considerations](docs/assets/headings/amateur-radio-and-rf-considerations.svg)

Earlier DitNode ESP-NOW prototypes use the ESP32's 2.4 GHz wireless capabilities. The current integrated Rev 0.1 baseline uses wired Ethernet and local audio.

The existing prototype does not transmit Morse code directly over amateur HF or VHF radio frequencies.

Future internet-connected CW channels would be virtual communications environments rather than licensed RF operating frequencies.

Any future hardware intended to interface with amateur radio transceivers or transmit RF signals must be designed and operated in accordance with applicable regulations.

Users are responsible for complying with laws, licensing requirements, and operating rules applicable to their equipment and location.

## ![Contributing](docs/assets/headings/contributing.svg)

DitNode is intended to grow through experimentation, shared knowledge, and community involvement.

Contributions and feedback are welcome, particularly in areas such as:

- ESP32 firmware development.
- Bluetooth audio reliability.
- Ethernet / UDP transport and ESP-NOW communications.
- CW timing and keyer functionality.
- Morse code training methods.
- Electronics and PCB design.
- User interface and accessibility improvements.
- Testing, debugging, and documentation.

As the project matures, additional contribution guidelines and development documentation may be published.

Before submitting code or design contributions, review the applicable licensing terms. Contributors should submit only material they have the rights to contribute.

Contributions do not automatically transfer their copyrights to the project maintainer.

## ![Licensing](docs/assets/headings/licensing.svg)

DitNode separates firmware licensing from hardware design licensing.

### ![Firmware — GNU GPLv3](docs/assets/headings/firmware-gnu-gplv3.svg)

Original DitNode firmware designated under the **GNU General Public License version 3 (GPLv3)** may be used, modified, redistributed, and commercially distributed under that license's terms.

GPLv3 generally requires distributors of covered derivative firmware to make corresponding source code available under applicable conditions.

Commercial use of GPL-licensed firmware is permitted.

See the repository's [`LICENSE`](LICENSE) file for the complete firmware license.

### ![Hardware — DitNode Community Hardware License](docs/assets/headings/hardware-ditnode-community-hardware-license.svg)

Original DitNode hardware design materials expressly designated under the **DitNode Community Hardware License (DCHL) v1.0** are available for personal, educational, experimental, and permitted community use.

The license is intended to allow individuals and amateur radio groups to:

- Build their own DitNode devices.
- Manufacture PCBs using published Gerber files.
- Modify and share hardware designs.
- Build devices for friends and fellow hobbyists.
- Organize community builds and recover reasonable actual fabrication and material costs.

Commercial manufacturing and resale using the covered design materials outside these permissions require separate written authorization from Robby Wideman (KJ6GCS).

**The DCHL is a custom source-available hardware license, not an officially recognized open-source hardware license.**

See [`LICENSE-HARDWARE.md`](LICENSE-HARDWARE.md) for complete terms.

### ![Third-Party Licenses](docs/assets/headings/third-party-licenses.svg)

DitNode incorporates or depends upon software and technologies developed by third parties.

These components remain subject to their respective licenses, copyright notices, and distribution requirements.

The GPLv3 designation for original DitNode firmware does not replace or override applicable third-party licensing obligations.

Developers and distributors are responsible for complying with the licenses of all software components and other materials they use.

### ![Copyright](docs/assets/headings/copyright.svg)

**Development credits:** Robby Wideman (KJ6GCS) — project creator, maintainer, hardware assembly and testing; N0VA (ChatGPT by OpenAI) — AI-assisted software development and documentation.

Copyright © 2026 Robby Wideman (KJ6GCS).

All rights reserved except as expressly granted under the applicable licenses.

## ![Project Links](docs/assets/headings/project-links.svg)

- **DitNode Connect (MIT):** https://github.com/kj6gcs/ditnode-connect
- **DitNode Hardware (DCHL):** https://github.com/kj6gcs/ditnode-hardware
- **DitNode project page:** https://kj6gcs.com/ditnode
- **Development playlist:** https://www.youtube.com/playlist?list=PLRx7VALJ_Tkg
- **Website:** https://kj6gcs.com
- **YouTube:** https://www.youtube.com/@kj6gcs
- **QRZ:** https://www.qrz.com/db/KJ6GCS

Project updates, demonstrations, hardware development, and firmware progress may be shared through these channels.

## ![Project Status and Disclaimer](docs/assets/headings/project-status-and-disclaimer.svg)

DitNode is an independent amateur radio and electronics development project.

The firmware, hardware, and documentation are provided for experimentation and educational purposes.

Development versions may contain bugs, incomplete features, incompatible changes, or hardware configuration issues.

No warranty or guarantee of suitability for a particular purpose is provided. Refer to the applicable license files for full warranty and liability terms.

---

![DitNode — Build | Experiment | Transmit | Share](docs/assets/tagline-footer.svg)

**73 de KJ6GCS**

> ##### Last updated December 4, 2026
