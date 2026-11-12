# DitNode

**An Open-Source CW Communications and Training Platform**

**Developed by Robby Wideman (KJ6GCS)**

**Build | Experiment | Transmit | Share**

---

## About DitNode

**DitNode** is an experimental, open-source Morse code (CW) communications and training platform built around the Espressif ESP32 microcontroller.

Originally developed under the working name **CW Link**, DitNode began as a project to create two wireless Morse code practice stations. The initial goal was simple: allow two people to practice sending and receiving Morse code together without needing an amateur radio transceiver.

As development progressed, the project evolved into a broader vision: a modular CW platform capable of supporting standalone practice, direct device-to-device communication, internet-connected CW channels, and potentially integration with amateur radio transceivers.

DitNode is intended to be accessible to beginners, useful to experienced CW operators, and approachable for electronics enthusiasts who enjoy building and modifying their own equipment.

The long-term goal is to offer DitNode as both a DIY hardware kit and a fully assembled device, while maintaining publicly available firmware and community-accessible hardware designs.

**DitNode is currently in early alpha development.** Features, hardware requirements, and implementation details are subject to change.

## Project Goals

DitNode is being designed around several core principles:

- **Accessibility:** Make Morse code practice approachable for new operators.
- **Modularity:** Support interchangeable Morse keys, audio devices, and hardware configurations.
- **Flexibility:** Operate independently, directly with another DitNode, or through future networked communication services.
- **Experimentation:** Encourage hardware modifications, firmware development, and community collaboration.
- **Affordability:** Use readily available components and reproducible hardware designs whenever practical.
- **Openness:** Maintain open-source firmware and make hardware designs available for personal and community construction.

The intention is to build a platform that can evolve without requiring users to replace their entire system whenever new functionality becomes available.

## Current Hardware Prototype

The current development hardware consists of readily available ESP32 development boards, breadboard connections, and physical Morse code keys.

The initial prototypes use:

| Component              | Description                                      |
| ---------------------- | ------------------------------------------------ |
| Microcontroller        | Original ESP32 family                            |
| Tested chip            | ESP32-D0WD-V3                                    |
| Flash                  | 4 MB                                             |
| Wireless communication | ESP-NOW over 2.4 GHz Wi-Fi                       |
| Audio                  | Bluetooth Classic A2DP                           |
| Morse input            | Physical straight key or compatible switch input |
| Prototyping            | Breadboard and jumper wires                      |
| Planned display        | 0.96-inch SSD1306 OLED, 128 × 64 pixels          |

The current hardware is a development prototype rather than a finalized PCB design.

Future hardware revisions may include dedicated circuit boards, onboard power management, battery operation, modular key connections, displays, audio interfaces, and other features identified during testing.

## Firmware Development Status

DitNode firmware is under active development using the Arduino framework and Espressif's ESP32 board support package.

### Development Milestones

| Version      | Milestone                                            | Status       |
| ------------ | ---------------------------------------------------- | ------------ |
| v0.2.0-alpha | Initial Bluetooth CW audio testing                   | Demonstrated |
| v0.3.0-alpha | ESP-NOW peer discovery and key event exchange        | Demonstrated |
| v0.4.0-alpha | Combined ESP-NOW and Bluetooth audio experimentation | Experimental |
| Future       | Integrated standalone trainer                        | Planned      |
| Future       | OLED interface and controls                          | Planned      |
| Future       | Internet-connected CW channels                       | Concept      |
| Future       | External transceiver integration                     | Concept      |

Version numbers describe development snapshots, not stable releases.

### Features Demonstrated

The following capabilities have been demonstrated during prototype development:

- Detection of physical Morse key input.
- Generation of audible Morse code using Bluetooth audio.
- ESP-NOW peer discovery between two ESP32 devices.
- Exchange of local and remote key-down/key-up events.
- Serial debugging for key events and device communication.
- Early integration of wireless communication and Bluetooth audio components.

### Known Limitations

The current firmware remains experimental.

Known development areas include:

- Bluetooth headset compatibility and connection reliability.
- Audio latency and sidetone timing.
- Reliable simultaneous operation of ESP-NOW and Bluetooth audio.
- Error handling, reconnection, and communication timeouts.
- Keying behavior and timing accuracy.
- Configuration management and user interface implementation.

Although individual capabilities have been demonstrated, the complete end-to-end communication and training experience has not yet reached a stable, production-ready state.

## Planned Features and Roadmap

The following features represent development goals rather than guaranteed functionality or release commitments.

### Phase 1 — Core CW Functionality

- Reliable straight-key input.
- Support for iambic paddles.
- Configurable CW speed and timing.
- Adjustable sidetone frequency and volume where supported.
- Standalone Morse practice.
- Local audio feedback.
- Improved Bluetooth audio reliability.

### Phase 2 — Direct Wireless Communication

- Stable ESP-NOW device-to-device communication.
- Automatic peer discovery.
- Local and remote key event synchronization.
- Improved error handling and reconnection.
- Configurable device identifiers.
- User-selectable operating modes.

### Phase 3 — Display and Training Interface

- SSD1306 OLED display integration.
- On-device menu navigation.
- CW speed and operating mode configuration.
- Character, word, and callsign practice.
- Optional Morse decoding and visual feedback.
- Training exercises and progress indicators.

### Phase 4 — Networked CW Communication

- Wi-Fi network connectivity.
- Internet-based communication through a server or relay.
- Virtual CW channels or bands.
- Multiple operators sharing a virtual channel.
- Channel selection directly from DitNode.
- Potential interoperability with compatible CW communication services.

Internet-based channels would exchange Morse keying information rather than transmit actual RF signals.

### Phase 5 — Hardware Expansion

- Dedicated DitNode PCB design.
- Published schematics, Gerbers, and fabrication files.
- Modular Morse key connections.
- Portable and battery-powered configurations.
- 3D-printable enclosures and accessories.
- DIY kits and preassembled hardware options.

### Future Possibilities

Additional ideas being considered include:

- External amateur radio transceiver keying interfaces.
- Receive and transmit audio integration.
- Additional wireless communication methods.
- Multi-node communication networks.
- Integrated CW transceiver hardware.

These are exploratory concepts. Future RF-transmitting hardware would require appropriate circuit design, safety considerations, and compliance with applicable regulations.

## Development Requirements

DitNode firmware is currently developed using the Arduino framework and original Espressif ESP32 microcontrollers.

Developers wishing to compile, modify, or contribute to the firmware should install the appropriate ESP32 board support package and required libraries.

### Hardware Requirements

- **Microcontroller:** Original ESP32 (ESP32-WROOM-32 family)
- **Tested chip:** ESP32-D0WD-V3
- **Flash:** 4 MB
- **Bluetooth:** Bluetooth Classic with A2DP support
- **Wireless:** ESP-NOW over 2.4 GHz Wi-Fi
- **Development environment:** Arduino IDE 2.x
- **Input:** Compatible physical Morse key or momentary switch

ESP32-S3 and ESP32-C3 devices are not currently supported because the existing Bluetooth audio implementation requires Bluetooth Classic A2DP, which those chips do not provide.

Future firmware versions may support additional hardware configurations.

### Software Dependencies

| Package / Library                                                         | Developer         | Purpose                                      |
| ------------------------------------------------------------------------- | ----------------- | -------------------------------------------- |
| [Arduino ESP32 Core](https://github.com/espressif/arduino-esp32)          | Espressif Systems | ESP32 support, Wi-Fi, Bluetooth, and ESP-NOW |
| [ESP32-A2DP](https://github.com/pschatzmann/ESP32-A2DP)                   | Phil Schatzmann   | Bluetooth A2DP audio                         |
| [Arduino Audio Tools](https://github.com/pschatzmann/arduino-audio-tools) | Phil Schatzmann   | Optional audio development utilities         |

**Tested board package:** `esp32 by Espressif Systems`, version `3.3.12`.

The exact versions of the third-party audio libraries used during early testing have not yet been recorded.

ESP-NOW is provided by the Espressif ESP32 core and does not require a separate installation.

Arduino Audio Tools is installed in the development environment but is not independently required by the firmware's current direct A2DP callback implementation.

## Building and Uploading the Firmware

### 1. Install Arduino IDE

Download and install [Arduino IDE](https://www.arduino.cc/en/software).

Arduino IDE 2.x is recommended.

### 2. Install ESP32 Board Support

1. Open Arduino IDE.
2. Navigate to **Tools → Board → Boards Manager**.
3. Search for `esp32`.
4. Install **esp32 by Espressif Systems**.

The currently tested version is `3.3.12`.

### 3. Install Required Libraries

Download the applicable libraries from their repositories:

- [ESP32-A2DP](https://github.com/pschatzmann/ESP32-A2DP)
- [Arduino Audio Tools](https://github.com/pschatzmann/arduino-audio-tools) (optional for the current implementation)

Install downloaded ZIP libraries using:

**Sketch → Include Library → Add .ZIP Library**

Additional dependencies may be required depending on the firmware version and selected audio configuration.

### 4. Configure the Development Board

Connect an ESP32 development board using a suitable USB data cable.

In Arduino IDE:

1. Select **ESP32 Dev Module**.
2. Select the appropriate serial port.
3. Confirm the board configuration matches the hardware.
4. Open the desired DitNode firmware sketch.
5. Compile and upload the firmware.

### 5. Monitor Serial Output

Open Arduino IDE's Serial Monitor and select the baud rate configured in the sketch.

Depending on the firmware version, debugging output may include:

- Local key-down/key-up events.
- Remote key-down/key-up events.
- ESP-NOW peer discovery.
- Wireless communication status.
- Bluetooth connection events.
- Diagnostic messages and error conditions.

Pin assignments, audio device configuration, and serial baud rates may differ between development versions. Consult the selected sketch before connecting hardware.

**Important:** DitNode is experimental electronics hardware. Verify wiring and voltage requirements before powering the circuit. ESP32 GPIO pins are not generally 5 V tolerant.

## Communication Architecture

DitNode is being developed around the idea that Morse keying, audio output, and communications transport should remain logically separate.

The intended architecture includes:

**Input and User Interface**

Physical Morse keys, buttons, display controls, and configuration.

**CW Processing**

Key event handling, timing, sidetone generation, practice logic, and optional decoding.

**Communication Transport**

Selectable communication methods, potentially including:

- Local-only operation.
- ESP-NOW peer-to-peer communication.
- Wi-Fi and internet communication.
- External radio interfaces.

This architecture is a design goal and has not yet been fully implemented as an interchangeable transport system.

The objective is to allow future communication methods to be added without redesigning the entire CW processing system.

## Amateur Radio and RF Considerations

DitNode's current ESP-NOW communication uses the ESP32's 2.4 GHz wireless capabilities.

The existing prototype does not transmit Morse code directly over amateur HF or VHF radio frequencies.

Future internet-connected CW channels would be virtual communications environments rather than licensed RF operating frequencies.

Any future hardware intended to interface with amateur radio transceivers or transmit RF signals must be designed and operated in accordance with applicable regulations.

Users are responsible for complying with laws, licensing requirements, and operating rules applicable to their equipment and location.

## Contributing

DitNode is intended to grow through experimentation, shared knowledge, and community involvement.

Contributions and feedback are welcome, particularly in areas such as:

- ESP32 firmware development.
- Bluetooth audio reliability.
- ESP-NOW communications.
- CW timing and keyer functionality.
- Morse code training methods.
- Electronics and PCB design.
- User interface and accessibility improvements.
- Testing, debugging, and documentation.

As the project matures, additional contribution guidelines and development documentation may be published.

Before submitting code or design contributions, review the applicable licensing terms. Contributors should submit only material they have the rights to contribute.

Contributions do not automatically transfer their copyrights to the project maintainer.

## Licensing

DitNode separates firmware licensing from hardware design licensing.

### Firmware — GNU GPLv3

Original DitNode firmware designated under the **GNU General Public License version 3 (GPLv3)** may be used, modified, redistributed, and commercially distributed under that license's terms.

GPLv3 generally requires distributors of covered derivative firmware to make corresponding source code available under applicable conditions.

Commercial use of GPL-licensed firmware is permitted.

See the repository's [`LICENSE`](LICENSE) file for the complete firmware license.

### Hardware — DitNode Community Hardware License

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

### Third-Party Licenses

DitNode incorporates or depends upon software and technologies developed by third parties.

These components remain subject to their respective licenses, copyright notices, and distribution requirements.

The GPLv3 designation for original DitNode firmware does not replace or override applicable third-party licensing obligations.

Developers and distributors are responsible for complying with the licenses of all software components and other materials they use.

### Copyright

Copyright © 2026 Robby Wideman (KJ6GCS).

All rights reserved except as expressly granted under the applicable licenses.

## Project Links

- **Website:** https://kj6gcs.com
- **YouTube:** https://www.youtube.com/@kj6gcs
- **QRZ:** https://www.qrz.com/db/KJ6GCS

Project updates, demonstrations, hardware development, and firmware progress may be shared through these channels.

## Project Status and Disclaimer

DitNode is an independent amateur radio and electronics development project.

The firmware, hardware, and documentation are provided for experimentation and educational purposes.

Development versions may contain bugs, incomplete features, incompatible changes, or hardware configuration issues.

No warranty or guarantee of suitability for a particular purpose is provided. Refer to the applicable license files for full warranty and liability terms.

---

**DitNode — Build | Experiment | Transmit | Share**

**73 de KJ6GCS**

> ##### Last Update November 11th, 2026
