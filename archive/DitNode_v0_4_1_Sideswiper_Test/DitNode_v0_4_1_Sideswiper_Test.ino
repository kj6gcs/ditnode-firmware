
/*
  DitNode v0.4.1-alpha
  Local Sideswiper + Pushbutton Bluetooth Audio Test

  Hardware: Original ESP32 (ESP32-D0WD)
  Arduino ESP32 Core: 3.3.12
  ESP32-A2DP library: 1.8.12

  Left contact:   GPIO25 -> GND when closed
  Right contact:  GPIO26 -> GND when closed
  Optional button:GPIO27 -> GND when pressed
  Moving common:  GND

  Both sides of the cootie key generate the same
  manually timed 700 Hz audio tone.

  ESP-NOW intentionally disabled in this test.
*/

#include <Arduino.h>
#include <BluetoothA2DPSource.h>
#include <math.h>
#include <string.h>

// -----------------------------
// Configuration
// -----------------------------

constexpr int PIN_LEFT = 25;
constexpr int PIN_RIGHT = 26;
constexpr int PIN_BUTTON = 27;

constexpr float TONE_FREQUENCY = 700.0f;
constexpr float SAMPLE_RATE = 44100.0f;
constexpr float TWO_PI_F = 6.28318530718f;

constexpr int16_t TONE_AMPLITUDE = 10000;

// Small fade to reduce clicks at key-down/up.
constexpr float ENVELOPE_MS = 4.0f;

// Contact debounce, in milliseconds.
constexpr uint32_t DEBOUNCE_MS = 3;

// A2DP volume range: 0-127.
constexpr uint8_t BT_VOLUME = 70;

// -----------------------------
// Globals
// -----------------------------

BluetoothA2DPSource a2dp;

// Updated by loop(), read by audio task.
volatile bool toneRequested = false;

// Tracks the three physical inputs.
bool leftPressed = false;
bool rightPressed = false;
bool buttonPressed = false;

// -----------------------------
// Bluetooth device discovery
// -----------------------------

bool deviceFound(
    const char* name,
    esp_bd_addr_t address,
    int rssi
) {
  if (name == nullptr) {
    return false;
  }

  Serial.print("Bluetooth device found: ");
  Serial.println(name);

  // Support the device names used in
  // our previous OneOdio experiments.
  if (strstr(name, "KJ6GCS Headphones") ||
      strstr(name, "OneOdio") ||
      strstr(name, "A70")) {

    Serial.println("MATCH: OneOdio headphones");
    return true;
  }

  return false;
}

// -----------------------------
// Bluetooth audio callback
// -----------------------------

int32_t generateAudio(Frame* frames, int32_t count) {

  // The library calls this from its audio task.
  // Never print to Serial or delay here.

  static float phase = 0.0f;
  static float envelope = 0.0f;

  const float phaseStep =
      TWO_PI_F * TONE_FREQUENCY / SAMPLE_RATE;

  const float envelopeStep =
      1.0f / (SAMPLE_RATE * ENVELOPE_MS / 1000.0f);

  for (int32_t i = 0; i < count; i++) {

    const bool active = toneRequested;

    if (active) {
      envelope += envelopeStep;
      if (envelope > 1.0f) envelope = 1.0f;
    } else {
      envelope -= envelopeStep;
      if (envelope < 0.0f) envelope = 0.0f;
    }

    int16_t sample = (int16_t)(
        sinf(phase) * TONE_AMPLITUDE * envelope
    );

    frames[i].channel1 = sample;
    frames[i].channel2 = sample;

    phase += phaseStep;

    if (phase >= TWO_PI_F) {
      phase -= TWO_PI_F;
    }
  }

  // Always provide PCM audio frames, including
  // silence, so the Bluetooth stream stays alive.
  return count;
}

// -----------------------------
// Read physical key contacts
// -----------------------------

void updateKeys() {

  static bool lastRaw = false;
  static bool stableState = false;
  static uint32_t lastChangeMs = 0;

  leftPressed =
      (digitalRead(PIN_LEFT) == LOW);

  rightPressed =
      (digitalRead(PIN_RIGHT) == LOW);

  buttonPressed =
      (digitalRead(PIN_BUTTON) == LOW);

  // Both sides act as a single manual CW key.
  const bool rawActive =
      leftPressed ||
      rightPressed ||
      buttonPressed;

  uint32_t now = millis();

  if (rawActive != lastRaw) {
    lastRaw = rawActive;
    lastChangeMs = now;
  }

  if ((now - lastChangeMs) >= DEBOUNCE_MS &&
      stableState != rawActive) {

    stableState = rawActive;
    toneRequested = stableState;

    if (stableState) {
      Serial.print("KEY DOWN: ");

      if (leftPressed) Serial.print("LEFT ");
      if (rightPressed) Serial.print("RIGHT ");
      if (buttonPressed) Serial.print("BUTTON ");

      Serial.println();
    } else {
      Serial.println("KEY UP");
    }
  }
}

// -----------------------------
// Arduino setup
// -----------------------------

void setup() {

  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("==========================");
  Serial.println(" DitNode v0.4.1-alpha");
  Serial.println(" SIDESWIPER AUDIO TEST");
  Serial.println("==========================");

  pinMode(PIN_LEFT, INPUT_PULLUP);
  pinMode(PIN_RIGHT, INPUT_PULLUP);
  pinMode(PIN_BUTTON, INPUT_PULLUP);

  toneRequested = false;

  Serial.println("GPIO25: LEFT contact");
  Serial.println("GPIO26: RIGHT contact");
  Serial.println("GPIO27: OPTIONAL button");
  Serial.println("All switches close to GND");

  Serial.println();
  Serial.println("Starting Bluetooth A2DP...");
  Serial.println("Turn on your OneOdio A70.");
  Serial.println("Waiting for headphone connection...");

  a2dp.set_data_callback_in_frames(generateAudio);
  a2dp.set_ssid_callback(deviceFound);
  a2dp.set_volume(BT_VOLUME);

  a2dp.start();

  Serial.println("Bluetooth source initialized.");
}

// -----------------------------
// Arduino loop
// -----------------------------

void loop() {

  updateKeys();

  // Periodic Bluetooth status for debugging.
  static uint32_t lastReport = 0;

  if (millis() - lastReport >= 5000) {
    lastReport = millis();

    Serial.print("Bluetooth connection state: ");
    Serial.print((int)a2dp.get_connection_state());

    Serial.print(" | Audio state: ");
    Serial.println((int)a2dp.get_audio_state());
  }

  delay(1);
}
