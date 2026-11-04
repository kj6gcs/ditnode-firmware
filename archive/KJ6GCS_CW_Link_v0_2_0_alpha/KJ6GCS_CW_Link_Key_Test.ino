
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
  Serial.println("=== KJ6GCS CW LINK v0.2 ===");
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
