## Development Requirements

DitNode firmware is currently being developed using the Arduino framework and Espressif ESP32 microcontrollers.

Developers wishing to compile, modify, or contribute to the firmware must install the appropriate ESP32 board support package and supporting libraries.

### Hardware Requirements

- **Microcontroller:** Original ESP32 (ESP32-WROOM-32 family)
- **Tested chip:** ESP32-D0WD-V3
- **Flash:** 4 MB
- **Bluetooth:** Bluetooth Classic with A2DP support
- **Wireless communication:** ESP-NOW over 2.4 GHz Wi-Fi
- **Development environment:** Arduino IDE 2.x

ESP32-S3 and ESP32-C3 devices are not currently supported because the firmware requires Bluetooth Classic A2DP for headphone audio.

### Software Dependencies

| Package / Library                                                         | Developer         | Purpose                                                       |
| ------------------------------------------------------------------------- | ----------------- | ------------------------------------------------------------- |
| [Arduino ESP32 Core](https://github.com/espressif/arduino-esp32)          | Espressif Systems | ESP32 board support, Wi-Fi, Bluetooth, and ESP-NOW            |
| [ESP32-A2DP](https://github.com/pschatzmann/ESP32-A2DP)                   | Phil Schatzmann   | Bluetooth A2DP audio transmission                             |
| [Arduino Audio Tools](https://github.com/pschatzmann/arduino-audio-tools) | Phil Schatzmann   | Additional digital audio capabilities and supporting examples |

**Tested ESP32 board package:** `esp32 by Espressif Systems`, version `3.3.12`.

The exact versions of the third-party audio libraries used during testing have not yet been recorded.

ESP-NOW is included in the Espressif ESP32 core and does not require a separate library installation.

Arduino Audio Tools is installed in the current development environment and is recommended for future audio development. The current firmware's direct A2DP audio callback does not independently require it.

### Installation

1. Install Arduino IDE.
2. Open **Tools → Board → Boards Manager**.
3. Search for `esp32` and install **esp32 by Espressif Systems**.
4. Download the ESP32-A2DP and Arduino Audio Tools libraries from the repositories linked above.
5. Install the libraries through **Sketch → Include Library → Add .ZIP Library**.
6. Select **ESP32 Dev Module** and the correct serial port.
7. Open the DitNode firmware sketch and compile/upload it.

### Third-Party Licenses

DitNode incorporates or depends on software developed by third parties. These components remain subject to their respective licenses and copyright notices.

The proprietary licensing of original DitNode firmware does not supersede the licenses of Espressif, Phil Schatzmann, or other third-party software.

Developers and distributors are responsible for complying with applicable third-party license obligations.

### Development Status

DitNode is an experimental project. Bluetooth audio generation and physical Morse key input have been demonstrated on the ESP32-D0WD-V3. Two-way ESP-NOW communication and simultaneous wireless/Bluetooth reliability testing remain under development.

Hardware specifications, dependencies, and firmware interfaces may change before the first stable release.

## License

**Copyright © 2026. All rights reserved.**

DitNode firmware is currently under proprietary development. All original source code, software components, and associated documentation are the intellectual property of their respective copyright holders.

No permission is granted to copy, modify, redistribute, sublicense, or commercially exploit the original firmware without prior written authorization from the copyright holder, except as otherwise permitted by applicable law or third-party licenses.

**Future Open-Source Release**

The project intends to release its original firmware under an open-source license once development has reached a suitable level of stability and maturity.

The specific open-source license has not yet been selected. Until an official license is published, the original firmware remains all rights reserved.

**Hardware Licensing**

DitNode hardware, including proprietary PCB schematics, layouts, manufacturing files, and mechanical designs, is licensed separately. Any future open-source firmware license will not automatically apply to these hardware designs.
