/*
 * KJ6GCS DitNode — Standalone Bluetooth CW Key Test
 * Archival version: v0.2.0-alpha
 * Original sketch: KJ6GCS_CW_Link_Key_Test.ino
 *
 * Copyright (c) 2026. All rights reserved.
 *
 * This original project code is currently proprietary; no permission to
 * copy, modify, or redistribute it is granted except as permitted by law.
 * Third-party libraries remain subject to their respective licenses.
 * A future open-source firmware release is planned; no license has yet
 * been selected for that release.
 *
 * Development hardware:
 *   ESP32-D0WD-V3 (4 MB flash), original ESP32 with Classic Bluetooth
 *   Momentary button/straight-key input between GPIO 27 and GND
 *   OneOdio A70 Bluetooth A2DP headphones
 *
 * Development toolchain:
 *   Arduino ESP32 core 3.3.12 (development environment)
 *   ESP32-A2DP library by Phil Schatzmann (exact version not recorded)
 *   Arduino.h and math.h through ESP32 Arduino toolchain
 *
 * Verified behavior:
 *   Physical key -> 700 Hz Bluetooth sidetone
 *   Audio amplitude 12000; A2DP volume 70
 *   5 ms input debounce; serial diagnostics at 115200 baud
 *
 * Limitations:
 *   No ESP-NOW or second-station support in this version
 *   No iambic paddle logic, decoding, or display
 *   Bluetooth audio may have noticeable latency
 *
 * Archival note: Only this documentation header was added.
 * The executable code below is unchanged from the uploaded original.
 */


#include <Arduino.h>
#include <BluetoothA2DPSource.h>
#include <math.h>

BluetoothA2DPSource a2dp;

// Bluetooth headphone name
const char* HEADPHONES = "OneOdio A70";

// Hardware pins
const int KEY_PIN = 27;

// Audio settings
const float SAMPLE_RATE = 44100.0f;
const float TONE_HZ = 700.0f;
const float AMPLITUDE = 12000.0f;

// Shared between key input and Bluetooth audio
volatile bool keyDown = false;

// Generate digital CW audio
int32_t generateAudio(Frame* frames, int32_t count) {
  static float phase = 0.0f;
  static float envelope = 0.0f;

  const float phaseStep =
      2.0f * PI * TONE_HZ / SAMPLE_RATE;

  for (int i = 0; i < count; i++) {
    float target = keyDown ? 1.0f : 0.0f;

    // Smooth tone transitions
    envelope += (target - envelope) * 0.008f;

    int16_t sample = (int16_t)(
        AMPLITUDE * envelope * sinf(phase)
    );

    frames[i].channel1 = sample;
    frames[i].channel2 = sample;

    phase += phaseStep;
    if (phase >= 2.0f * PI) {
      phase -= 2.0f * PI;
    }
  }

  return count;
}

void setup() {
  Serial.begin(115200);
  delay(500);

  pinMode(KEY_PIN, INPUT_PULLUP);

  Serial.println();
  Serial.println("=== KJ6GCS DitNode v0.2 ===");
  Serial.println("Straight Key Test");
  Serial.println("GPIO 27: key to GND");
  Serial.println("Bluetooth audio: 700 Hz");

  a2dp.set_data_callback_in_frames(generateAudio);
  a2dp.set_volume(70);
  a2dp.start(HEADPHONES);
}

void loop() {
  static bool lastReading = HIGH;
  static bool stableReading = HIGH;
  static uint32_t changedAt = 0;

  bool reading = digitalRead(KEY_PIN);

  // Debounce physical button
  if (reading != lastReading) {
    changedAt = millis();
    lastReading = reading;
  }

  if ((millis() - changedAt >= 5) &&
      reading != stableReading) {

    stableReading = reading;
    bool pressed = (stableReading == LOW);

    keyDown = pressed;

    Serial.println(
      pressed ? "KEY DOWN" : "KEY UP"
    );
  }

  delay(1);
}
