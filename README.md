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

**v0.7.0-alpha — Hardware Rev 0.1 + CTRL1 | November 27, 2026**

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
| Dedicated DitNode Academy exercises | Planned; training engine and character sending next |
| Wi-Fi and public internet CW channels | Planned |

Alpha Seven release baseline sketch: `DitNode_v070/DitNode_v070.ino` (the maintainer also uses a locally renamed `DitNode_v07.1` sketch with the v0.7.0-alpha internal version). The subsequent diagnostics development preview is distributed as `DitNode_Memory_Test/DitNode_Memory_Test.ino`; it retains the Alpha Seven internal version. Verify the actual repository path before building. Use [DitNode Connect](https://github.com/kj6gcs/ditnode-connect) v0.3.0-alpha for adjustable computer and device tones. Alpha Seven retains Alpha Six’s `DITNODE2` Ethernet format and existing USB telemetry; Rev 3 is incompatible with that LAN protocol. Disable `CTRL1_ENABLED` on boards without the external button pull-ups.

- [Previous v0.6.0-alpha prerelease](../../releases/tag/v0.6.0-alpha)
- [Previous v0.5.0-alpha prerelease](../../releases/tag/v0.5.0-alpha)
- [Hardware Rev 0.1 assembly and validation documentation](https://github.com/kj6gcs/ditnode-hardware)

**Development update — December 2, 2026:** The memory diagnostics preview has been tested on the existing ESP32 hardware. The firmware exposes `system info` over USB serial, returning `[SYSINFO]` telemetry; the corresponding Connect preview displays the results under **System diagnostics → Read device memory**. This is a development addition, not a newly announced versioned release.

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
| Next development cycle | DitNode Academy training engine and character sending | Planned |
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
- Scrolling settings menu includes speed, mode, paddle reversal, TX and RX tone (25 Hz menu steps), and exit. Tone edits preview locally for 350 ms when idle; CW activity cancels the preview.
- Preferences/NVS stores WPM, mode, reversal and both tones after approximately 1.5 seconds without changes while idle.
- Memory diagnostics preview: on-demand flash, sketch, heap, largest free block, PSRAM and uptime reporting through USB serial and Connect.
- Earlier Bluetooth audio and ESP-NOW key event exchange experiments.

The maintainer reports the paired software working; individual edge cases and measured timing remain to be characterized.

### ![Known Limitations](docs/assets/headings/known-limitations.svg)

- `DITNODE2` UDP packets are incompatible with Rev 3; update both peers. Current LAN implementation supports one peer and is not a reliable delivery protocol.
- Lost UDP transitions may lose Morse elements; heartbeat/timeout restore tone state, not missing characters. Hardware RX audio follows packet arrival timing without a jitter buffer.
- RX decoding uses sender timestamps and configured WPM, not adaptive straight-key speed estimation.
- RX and TX text buffers retain only 63 characters each. Selectable prosign modes remain unimplemented.
- Exhaustive Iambic A/B squeeze behavior, mixed-speed decoding, packet loss recovery, long-duration stability and measured end-to-end latency remain testing goals.
- Bluetooth and ESP-NOW are not enabled in the current wired baseline. Wi-Fi, browser-originated CW keying and public internet services remain planned.

The complete system remains experimental, not production-ready.

### Memory diagnostics and development baseline

The maintainer recorded the following measurements on the Alpha Seven diagnostics preview, initially at 22 seconds of uptime and again at 627 seconds after extensive CW keying. All listed memory measurements were identical at both snapshots.

| Measurement | Baseline |
| --- | ---: |
| Physical flash | 4,194,304 bytes (4 MiB) |
| Running sketch | 631,840 bytes (617.0 KiB) |
| Reported update space estimate | 1,310,720 bytes (1,280 KiB) |
| Internal heap total | 361,492 bytes |
| Internal heap free | 267,108 bytes (73.9%) |
| Minimum free heap since boot | 266,868 bytes |
| Largest free heap block | 110,580 bytes |
| PSRAM | Not detected |

No net heap loss or reduction in the largest free block was observed across the 605-second interval. These are two snapshots and not a comprehensive leak, fragmentation or network stress test. The update-space estimate is not a verified maximum application partition size; confirm the Arduino compilation summary before changing the partition scheme. Retain diagnostics and repeat measurements after adding training, Wi-Fi and storage features. The initial Academy exercises are intended to run on the current 4 MiB ESP32 without additional hardware.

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
- [ ] Dedicated character, word, and callsign training exercises.
- [x] Independent RX/TX decoding and visual feedback.
- [ ] Reference charts and training progress indicators.

#### DitNode Academy — firmware-resident training roadmap

Academy is the working name for the integrated CW training subsystem. Its phase numbering is independent of the broader project phases above and below. The firmware will own exercise definitions, prompt generation, session state, answer validation, scoring and eventual progress storage. DitNode Connect will discover available exercises from the device and act as a graphical interface, not as the required training engine. Standalone operation using the OLED, CTRL1, physical key and headphones remains a core requirement.

| Academy phase | Scope | Status |
| --- | --- | --- |
| 0 | Firmware memory diagnostics and Connect display | Maintainer validated |
| 0.1 | Initial baseline and sustained keying snapshots | Complete for initial tests; longer/network tests remain |
| 1 | Reusable firmware training engine, session lifecycle and local-only practice mode | Next foundation; not yet implemented |
| 2 | Character sending: display a prompt, decode physical key input, validate and score | Next exercise; depends on Phase 1 |
| 3 | Character receiving: generated Morse prompts and answer entry | Planned |
| 4 | Echo trainer: hear and send back characters or words | Planned |
| 5 | Standalone OLED/CTRL1 practice selection and controls | Planned |
| 6 | Connect Practice tab, device-discovered exercises and session controls | Planned |
| 7 | Persistent scores, progress tracking and adaptive learning | Planned |
| 8 | Callsign recognition and simulated QSOs | Planned |

Additional training goals include configurable session lengths, character sets, hint/repeat options, word and character-group practice, Koch-style progressive introduction and Farnsworth spacing. Exercise playback should use synthesized Morse rather than prerecorded audio. Practice keying and generated prompts must remain local and must not be transmitted as live Ethernet or future radio traffic. Normal operating mode and existing keyer settings should remain available when practice ends.

The first development increment combines the Phase 1 foundation with Phase 2 character sending. Future USB practice commands and telemetry will be documented once implemented; they are not available in the current diagnostics preview.

### ![Phase 4 — Networked CW Communication](docs/assets/headings/phase-4-networked-cw-communication.svg)

- [x] Wired Ethernet transport.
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
6. Open the selected Alpha Seven sketch (the release baseline or the diagnostics preview described above), compile and upload. Set `constexpr bool CTRL1_ENABLED=false;` on boards without CTRL1 pull-ups before compiling. Alpha Six and Seven share the Ethernet packet format. Preserve older sketches for rollback.
7. Open Serial Monitor at **115200 baud**. Confirm DAC configuration, OLED initialization and input task startup; connect Ethernet to a DHCP-enabled LAN and verify the IP address and UDP listener.
8. Test local keying, TX decoding and headphone sidetone at a safe volume.
9. Connect both devices to the same LAN and send E, T, S, O and CQ in each direction. Check RX OLED and remote headphones.
10. Close Serial Monitor and connect using [DitNode Connect v0.3.0-alpha](https://github.com/kj6gcs/ditnode-connect). Enable audio and verify independent RX/TX text, volume and frequency controls. Test the physical buttons, menu, tone previews and settings retention after reboot. Test different configured speeds and disconnect recovery before relying on the setup.

Serial commands (115200 baud, newline-terminated): `a`, `b`, `straight`, `wpm 13` (5–40), `clear`, `txtone 700`, `rxtone 500`, `testtone 550`. Tone commands accept 300–1,000 Hz. Test tones are local only. Settings persist after an idle save. The diagnostics preview additionally accepts `system info` and reports `[SYSINFO]`; compatible Connect preview builds provide the System diagnostics panel. Record the compile-time program storage and dynamic memory summary when evaluating new features.

Earlier sketches have different hardware requirements and may use different pin assignments or serial settings. Consult the selected sketch before connecting hardware.

**Important:** DitNode is experimental electronics hardware. ESP32 GPIO pins are not generally 5 V tolerant. Perform continuity and resistance tests only with power disconnected; use DC voltage mode for powered measurements.

## ![Communication Architecture](docs/assets/headings/communication-architecture.svg)

DitNode is being developed around the idea that Morse keying, audio output, and communications transport should remain logically separate.

The current wired implementation exchanges generated CW keying states, sender timestamps and configured WPM using `DITNODE2` UDP broadcasts on port 7373. RX decoding is independent of TX decoding. USB telemetry carries both paths to DitNode Connect, which recreates audio using Web Audio. Alpha Seven adds `[TONES] TX RX` telemetry without changing existing messages or the Ethernet packet format. Local settings and headphone pitch do not alter CW timing. The following broader modular architecture remains the design goal:

**Input and User Interface**

Physical Morse keys, buttons, display controls, and configuration.

**CW Processing**

Key event handling, timing, sidetone generation, practice logic, and optional decoding. The proposed Academy subsystem will separate local practice sessions from live transport and expose exercise/session information to Connect through USB serial.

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

> ##### Last updated December 2, 2026
