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

**v0.5.0-alpha — Hardware Rev 0.1 | November 25, 2026**

DitNode has successfully completed its first integrated soldered hardware test. The ESP32, wired audio DAC, OLED display, physical CW inputs, and W5500 Ethernet interface are operating together on one prototype.

| Area | Status |
| --- | --- |
| Local hardware integration | Passed |
| Wired headphone sidetone | Passed — clean tone, configured for 600 Hz |
| Straight key and dual-paddle input detection | Passed |
| OLED status display | Passed |
| Ethernet link and DHCP | Passed |
| UDP listener | Initialized on port 7373 |
| Automatic iambic keying | Planned |
| Integrated two-node CW exchange | Pending validation |
| Public internet CW channels | Planned |

The known-working firmware baseline is **Diagnostic Revision 2**. This is a hardware validation milestone, not a production-ready CW trainer.

- [View the v0.5.0-alpha prerelease](../../releases/tag/v0.5.0-alpha)
- Hardware assembly notes, wiring diagrams, and the validation history are archived with Hardware Rev 0.1 in the repository's previous-model documentation.

Earlier Bluetooth and ESP-NOW experiments remain part of the project's development history.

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

The current prototype is a soldered, socketed assembly on an ElectroCookie prototyping board. It replaces the earlier solderless breadboard arrangement for the integrated wired test.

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

For exact soldering coordinates, harness colors, and continuity checks, consult the archived Rev 0.1 wiring documentation rather than treating this summary as a complete assembly guide.


### ![Current Wiring and Assembly Layout](docs/assets/headings/current-wiring-and-assembly-layout.svg)

The following layout documents the validated Hardware Rev 0.1 assembly, including the corrected DAC reset and I2S connections. Optional expansion headers shown in the layout are proposed, not validated.

[![DitNode Rev 0.1 wiring and assembly layout](docs/assets/wiring-layout.png)](docs/assets/wiring-layout.png)

[Full-resolution PNG](docs/assets/wiring-layout.png) · [Scalable SVG](docs/assets/wiring-layout.svg)

The prototype is not a finalized PCB design. Future revisions may incorporate dedicated boards, power management, battery operation, controls, and enclosures. Earlier wireless prototypes used Bluetooth Classic A2DP and ESP-NOW; those transports are not enabled in the current integrated wired sketch.

## ![Firmware Development Status](docs/assets/headings/firmware-development-status.svg)

DitNode firmware uses the Arduino framework and Espressif's ESP32 board support package.

### ![Development Milestones](docs/assets/headings/development-milestones.svg)

| Version | Milestone | Status |
| --- | --- | --- |
| v0.2.0-alpha | Initial Bluetooth CW audio testing | Demonstrated |
| v0.3.0-alpha | ESP-NOW peer discovery and key event exchange | Demonstrated |
| v0.4.0-alpha | Combined ESP-NOW and Bluetooth audio experimentation | Experimental |
| v0.5.0-alpha | Rev 0.1 soldered wired hardware integration, Diagnostic Revision 2 | Local hardware validated |
| Future | Timed iambic keyer and configurable operating modes | Planned |
| Future | Integrated two-node Ethernet CW communication | Pending validation |
| Future | On-device menus and training interface | Planned |
| Future | Internet-connected CW channels and external transceiver integration | Concept |

Version numbers describe development snapshots, not stable releases.

### ![Features Demonstrated](docs/assets/headings/features-demonstrated.svg)

- Straight key and independent or simultaneous dual-paddle input detection.
- Clean wired headphone sidetone with a programmed 600 Hz tone and 44.1 kHz, 16-bit stereo audio configuration.
- Shared I2C communication with the display and audio DAC, and I2S audio output.
- OLED display of device, audio, network and keying status.
- Ethernet link, DHCP address assignment and UDP listener startup on the integrated prototype.
- Bidirectional UDP communication in earlier standalone Ethernet tests.
- Bluetooth audio and ESP-NOW key event exchange in earlier wireless prototypes.
- Serial diagnostics for hardware initialization and key events.

### ![Known Limitations](docs/assets/headings/known-limitations.svg)

- In Diagnostic Revision 2, either paddle produces a continuous tone while held; automatic dit/dah timing and Iambic A/B are not implemented.
- Integrated LAN peer discovery and key-state exchange are implemented experimentally but have not yet been validated between two integrated nodes.
- UDP key-state transport may miss short events or distort timing; reliable event delivery and recovery remain development goals.
- Long-duration idle stability, audio latency, and measured timing accuracy have not yet been fully characterized.
- Bluetooth and ESP-NOW are not integrated into the current wired baseline; compatibility and reliability remain development areas.
- On-device menus, configurable CW settings, and public internet services are not yet implemented.

The complete end-to-end communication and training experience has not reached a stable, production-ready state.

## ![Planned Features and Roadmap](docs/assets/headings/planned-features-and-roadmap.svg)

These are development goals rather than guaranteed functionality or release commitments. The order may change as testing progresses.

### ![Phase 1 — Core Hardware and CW Functionality](docs/assets/headings/phase-1-core-hardware-and-cw-functionality.svg)

- [x] Integrated wired audio, physical key inputs, OLED and Ethernet on Rev 0.1.
- [ ] Automatic iambic keyer with A/B modes and selectable straight key mode.
- [ ] Configurable CW speed (initial target: 15 WPM), element spacing and paddle reversal.
- [ ] Adjustable sidetone frequency and volume where supported.
- [ ] Standalone Morse practice and timing validation.

### ![Phase 2 — Direct Device-to-Device Communication](docs/assets/headings/phase-2-direct-device-to-device-communication.svg)

- Assemble and validate the second soldered prototype.
- Validate automatic peer discovery and bidirectional Ethernet CW exchange.
- Transmit generated CW keying events rather than raw paddle states.
- Improve timing, recovery, reconnect behavior and device identification.
- Revisit ESP-NOW and Bluetooth audio integration as selectable options.

### ![Phase 3 — Display and Training Interface](docs/assets/headings/phase-3-display-and-training-interface.svg)

- On-device menu navigation and configuration controls; OLED status display is already operational.
- CW speed and operating mode configuration.
- Character, word, and callsign practice.
- Optional Morse decoding, visual feedback, exercises and progress indicators.

### ![Phase 4 — Networked CW Communication](docs/assets/headings/phase-4-networked-cw-communication.svg)

- Wi-Fi and Ethernet transport options.
- Internet-based communication through a server or relay.
- Virtual CW channels or bands with multiple operators and on-device channel selection.
- Potential interoperability with compatible CW communication services.

Internet-based channels would exchange Morse keying information rather than transmit actual RF signals.

### ![Phase 5 — Hardware Expansion](docs/assets/headings/phase-5-hardware-expansion.svg)

- Dedicated DitNode PCB design and published schematics, Gerbers and fabrication files.
- Modular controls and key connections, portable and battery-powered configurations.
- 3D-printable enclosures and accessories.
- DIY kits and preassembled hardware options.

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
6. Open the archived `DitNode_Integrated_Hardware_Test` sketch (Diagnostic Revision 2) for the validated wired baseline, compile and upload.
7. Open Serial Monitor at **115200 baud**. Confirm DAC configuration, OLED initialization and input task startup; connect Ethernet to a DHCP-enabled LAN and verify the IP address and UDP listener.
8. Test the key inputs and headphone sidetone at a safe volume.

Earlier sketches have different hardware requirements and may use different pin assignments or serial settings. Consult the selected sketch before connecting hardware.

**Important:** DitNode is experimental electronics hardware. ESP32 GPIO pins are not generally 5 V tolerant. Perform continuity and resistance tests only with power disconnected; use DC voltage mode for powered measurements.

## ![Communication Architecture](docs/assets/headings/communication-architecture.svg)

DitNode is being developed around the idea that Morse keying, audio output, and communications transport should remain logically separate.

The intended architecture includes:

**Input and User Interface**

Physical Morse keys, buttons, display controls, and configuration.

**CW Processing**

Key event handling, timing, sidetone generation, practice logic, and optional decoding.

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

Copyright © 2026 Robby Wideman (KJ6GCS).

All rights reserved except as expressly granted under the applicable licenses.

## ![Project Links](docs/assets/headings/project-links.svg)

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

> ##### Last updated November 25, 2026
