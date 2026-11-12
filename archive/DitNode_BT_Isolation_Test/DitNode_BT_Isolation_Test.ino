
/*
 * DitNode - AirPods Bluetooth Diagnostic Test
 *
 * Station: COM8 (Left-Handed Station)
 * Hardware: ESP32-D0WD-V3
 * Arduino Core: 3.3.12
 * ESP32-A2DP Library: 1.8.12
 *
 * PURPOSE:
 * Diagnose why AirPods 4 ANC connect briefly
 * but do not play audio from the ESP32.
 *
 * NO Wi-Fi.
 * NO ESP-NOW.
 *
 * Debug features:
 * - Discover Bluetooth devices
 * - Print Bluetooth MAC addresses
 * - Match AirPods including "- Find My"
 * - Monitor Bluetooth connection states
 * - Monitor A2DP audio states
 * - Count audio callbacks
 * - Generate continuous 700 Hz test tone
 * - Monitor GPIO 27 key input
 */

#include <Arduino.h>
#include <BluetoothA2DPSource.h>
#include <math.h>
#include <string.h>

// ============================================
// CONFIGURATION
// ============================================

const int KEY_PIN = 27;

const float TONE_HZ = 700.0f;
const float SAMPLE_RATE = 44100.0f;
const float AMPLITUDE = 9000.0f;

const uint32_t STATUS_INTERVAL_MS = 2000;

// true = continuous 700 Hz test tone
// false = tone only when key is pressed
const bool CONTINUOUS_TONE_TEST = true;

// ============================================
// GLOBAL VARIABLES
// ============================================

BluetoothA2DPSource a2dp;

volatile bool keyDown = false;
volatile uint32_t audioCallbackCount = 0;

int previousConnectionState = -1;
int previousAudioState = -1;

// ============================================
// BLUETOOTH DEVICE DISCOVERY
// ============================================

bool deviceFound(
  const char* name,
  esp_bd_addr_t address,
  int rssi
) {

  Serial.println();
  Serial.println("======== BT DISCOVERY ========");

  Serial.printf(
    "DEVICE NAME: %s\n",
    name ? name : "(unnamed)"
  );

  Serial.printf(
    "DEVICE MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
    address[0],
    address[1],
    address[2],
    address[3],
    address[4],
    address[5]
  );

  Serial.printf(
    "RSSI: %d dBm\n",
    rssi
  );

  if (name == nullptr) {
    Serial.println("DEVICE REJECTED: No name");
    Serial.println("==============================");
    return false;
  }

  bool isAirPods =
    strstr(name, "AirPods") != nullptr ||
    strstr(name, "Air Pods") != nullptr;

  if (isAirPods) {

    Serial.println("AIRPODS NAME MATCH!");

    // Accept AirPods even when name includes
    // "- Find My" or is truncated to "- Fi".
    //
    // This tests whether the discovered device
    // can establish a usable A2DP connection.

    Serial.println(
      "SELECTING DEVICE FOR A2DP CONNECTION"
    );

    Serial.println("==============================");
    return true;
  }

  Serial.println("DEVICE REJECTED: Not AirPods");
  Serial.println("==============================");

  return false;
}

// ============================================
// AUDIO GENERATION
// ============================================

int32_t audioCallback(
  Frame* frames,
  int32_t count
) {

  static float phase = 0.0f;
  static float envelope = 0.0f;

  const float phaseStep =
    2.0f * PI * TONE_HZ / SAMPLE_RATE;

  bool toneEnabled =
    CONTINUOUS_TONE_TEST || keyDown;

  audioCallbackCount++;

  for (int32_t i = 0; i < count; i++) {

    // Smooth attack/release
    envelope +=
      ((toneEnabled ? 1.0f : 0.0f) - envelope)
      * 0.008f;

    float sample =
      AMPLITUDE *
      envelope *
      sinf(phase);

    int16_t pcm = (int16_t)sample;

    frames[i].channel1 = pcm;
    frames[i].channel2 = pcm;

    phase += phaseStep;

    if (phase >= 2.0f * PI) {
      phase -= 2.0f * PI;
    }
  }

  return count;
}

// ============================================
// BLUETOOTH STATE MONITORING
// ============================================

void checkBluetoothStates() {

  int connectionState =
    (int)a2dp.get_connection_state();

  int audioState =
    (int)a2dp.get_audio_state();

  if (connectionState != previousConnectionState) {

    Serial.println();
    Serial.println("***** CONNECTION CHANGE *****");

    Serial.printf(
      "Previous: %d\n",
      previousConnectionState
    );

    Serial.printf(
      "Current: %d\n",
      connectionState
    );

    switch (connectionState) {

      case 0:
        Serial.println("DISCONNECTED");
        break;

      case 1:
        Serial.println("CONNECTING");
        break;

      case 2:
        Serial.println("CONNECTED");
        break;

      case 3:
        Serial.println("DISCONNECTING");
        break;

      default:
        Serial.println("UNKNOWN CONNECTION STATE");
        break;
    }

    Serial.println("*****************************");

    previousConnectionState = connectionState;
  }

  if (audioState != previousAudioState) {

    Serial.println();
    Serial.println("******* AUDIO CHANGE ********");

    Serial.printf(
      "Previous: %d\n",
      previousAudioState
    );

    Serial.printf(
      "Current: %d\n",
      audioState
    );

    if (audioState == (int)ESP_A2D_AUDIO_STATE_STARTED) {
      Serial.println("A2DP STREAM STARTED");
    } else {
      Serial.println(
        "A2DP STREAM NOT STARTED"
      );
    }

    Serial.println("*****************************");

    previousAudioState = audioState;
  }
}

// ============================================
// SETUP
// ============================================

void setup() {

  Serial.begin(115200);
  delay(1000);

  pinMode(KEY_PIN, INPUT_PULLUP);

  Serial.println();
  Serial.println("================================");
  Serial.println(" DitNode - AIRPODS DEBUG TEST");
  Serial.println("================================");

  Serial.println("Station: COM8");
  Serial.println("Headphones: AirPods 4 ANC");
  Serial.println("Wi-Fi: DISABLED");
  Serial.println("ESP-NOW: DISABLED");

  Serial.printf(
    "Test tone: %0.0f Hz\n",
    TONE_HZ
  );

  Serial.printf(
    "Continuous tone: %s\n",
    CONTINUOUS_TONE_TEST ? "ON" : "OFF"
  );

  Serial.println();
  Serial.println("Starting Bluetooth A2DP...");

  a2dp.set_data_callback_in_frames(
    audioCallback
  );

  a2dp.set_ssid_callback(
    deviceFound
  );

  a2dp.set_volume(70);

  a2dp.start();

  Serial.println("Bluetooth discovery started.");
  Serial.println("Diagnostics active.");
}

// ============================================
// MAIN LOOP
// ============================================

void loop() {

  static bool previousKey = false;
  static uint32_t lastStatusTime = 0;
  static uint32_t lastCallbackCount = 0;

  // ----------------------------------------
  // Read GPIO 27
  // ----------------------------------------

  bool pressed =
    digitalRead(KEY_PIN) == LOW;

  keyDown = pressed;

  if (pressed != previousKey) {

    previousKey = pressed;

    Serial.println(
      pressed ? "KEY DOWN" : "KEY UP"
    );
  }

  // ----------------------------------------
  // Check Bluetooth state changes
  // ----------------------------------------

  checkBluetoothStates();

  // ----------------------------------------
  // Periodic diagnostic report
  // ----------------------------------------

  uint32_t now = millis();

  if (now - lastStatusTime >= STATUS_INTERVAL_MS) {

    lastStatusTime = now;

    int connectionState =
      (int)a2dp.get_connection_state();

    int audioState =
      (int)a2dp.get_audio_state();

    uint32_t callbackCount =
      audioCallbackCount;

    uint32_t newCallbacks =
      callbackCount - lastCallbackCount;

    lastCallbackCount = callbackCount;

    Serial.println();
    Serial.println("========== BT STATUS ==========");

    Serial.printf(
      "UPTIME: %lu ms\n",
      (unsigned long)now
    );

    Serial.printf(
      "CONNECTION STATE: %d\n",
      connectionState
    );

    Serial.printf(
      "AUDIO STATE: %d\n",
      audioState
    );

    Serial.printf(
      "TOTAL AUDIO CALLBACKS: %lu\n",
      (unsigned long)callbackCount
    );

    Serial.printf(
      "NEW AUDIO CALLBACKS: %lu\n",
      (unsigned long)newCallbacks
    );

    Serial.printf(
      "KEY: %s\n",
      pressed ? "DOWN" : "UP"
    );

    Serial.printf(
      "CONTINUOUS TONE: %s\n",
      CONTINUOUS_TONE_TEST ? "ON" : "OFF"
    );

    Serial.println("================================");
  }

  delay(10);
}
