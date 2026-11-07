
/*
 * CW Link v0.4.0-alpha
 * Bluetooth-First ESP-NOW + A2DP Integration Test
 *
 * Copyright (c) 2026. All rights reserved.
 *
 * Hardware: ESP32-D0WD-V3
 * Arduino ESP32 Core: 3.3.12
 * Bluetooth library: ESP32-A2DP 1.8.12
 *
 * Test:
 * COM8 = v0.3.0-alpha (ESP-NOW only)
 * COM9 = v0.4.0-alpha (ESP-NOW + Bluetooth)
 *
 * EXPERIMENTAL:
 * Simultaneous Wi-Fi and Bluetooth A2DP
 * operation has not been validated.
 */

#include <Arduino.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include <esp_now.h>
#include <BluetoothA2DPSource.h>
#include <math.h>
#include <string.h>

// ============================================
// CONFIGURATION
// ============================================

const int KEY_PIN = 27;

const char* HEADPHONES = "AirPods";

const uint8_t WIFI_CHANNEL = 1;

const float SAMPLE_RATE = 44100.0f;
const float LOCAL_HZ = 700.0f;
const float REMOTE_HZ = 850.0f;
const float AMPLITUDE = 10000.0f;

const uint32_t MAGIC = 0x43574C31;
const uint32_t HELD_REPEAT_MS = 40;
const uint32_t IDLE_REPEAT_MS = 250;
const uint32_t REMOTE_TIMEOUT_MS = 500;

const uint32_t BT_CONNECT_TIMEOUT_MS = 30000;

const uint8_t BROADCAST_ADDR[6] = {
  0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF
};

// ============================================
// ESP-NOW PACKET FORMAT
// Compatible with v0.3.0-alpha
// ============================================

struct __attribute__((packed)) CWPacket {
  uint32_t magic;
  uint32_t stationID;
  uint32_t sequence;
  uint8_t keyDown;
};

// ============================================
// GLOBAL STATE
// ============================================

BluetoothA2DPSource a2dp;

uint32_t myStationID = 0;
uint32_t txSequence = 0;

volatile bool localKeyDown = false;
volatile bool remoteKeyDown = false;
volatile bool remoteSeen = false;

volatile uint32_t lastRemoteMs = 0;
volatile uint32_t receiveCount = 0;

bool wirelessReady = false;

// ============================================
// BLUETOOTH DISCOVERY CALLBACK
// ============================================

bool deviceFound(
  const char* name,
  esp_bd_addr_t address,
  int rssi
) {
  Serial.printf(
    "BT FOUND: %s | RSSI: %d\n",
    name ? name : "(unnamed)",
    rssi
  );

  if (name == nullptr) {
    return false;
  }

  return strstr(name, "AirPods") != nullptr ||
         strstr(name, "Air Pods") != nullptr;
}

// ============================================
// AUDIO GENERATOR
// Local: 700 Hz
// Remote: 850 Hz
// ============================================

int32_t generateAudio(
  Frame* frames,
  int32_t count
) {
  static float localPhase = 0.0f;
  static float remotePhase = 0.0f;

  static float localEnv = 0.0f;
  static float remoteEnv = 0.0f;

  const float localStep =
    2.0f * PI * LOCAL_HZ / SAMPLE_RATE;

  const float remoteStep =
    2.0f * PI * REMOTE_HZ / SAMPLE_RATE;

  bool local = localKeyDown;
  bool remote = remoteKeyDown;

  for (int32_t i = 0; i < count; i++) {

    // Smooth tone attack/release.
    localEnv +=
      ((local ? 1.0f : 0.0f) - localEnv) *
      0.008f;

    remoteEnv +=
      ((remote ? 1.0f : 0.0f) - remoteEnv) *
      0.008f;

    float sample =
      AMPLITUDE * localEnv * sinf(localPhase) +
      AMPLITUDE * remoteEnv * sinf(remotePhase);

    // Prevent sample clipping.
    if (sample > 30000.0f) {
      sample = 30000.0f;
    }

    if (sample < -30000.0f) {
      sample = -30000.0f;
    }

    int16_t pcm = (int16_t)sample;

    frames[i].channel1 = pcm;
    frames[i].channel2 = pcm;

    localPhase += localStep;
    remotePhase += remoteStep;

    if (localPhase >= 2.0f * PI) {
      localPhase -= 2.0f * PI;
    }

    if (remotePhase >= 2.0f * PI) {
      remotePhase -= 2.0f * PI;
    }
  }

  return count;
}

// ============================================
// ESP-NOW RECEIVE CALLBACK
// ============================================

void onReceive(
  const esp_now_recv_info_t* info,
  const uint8_t* data,
  int length
) {
  if (length != sizeof(CWPacket)) {
    return;
  }

  CWPacket packet;
  memcpy(&packet, data, sizeof(packet));

  if (packet.magic != MAGIC) {
    return;
  }

  // Ignore our own packets.
  if (packet.stationID == myStationID) {
    return;
  }

  remoteKeyDown = (packet.keyDown != 0);
  lastRemoteMs = millis();

  remoteSeen = true;
  receiveCount++;
}

// ============================================
// ESP-NOW TRANSMIT
// ============================================

void sendKeyState(bool pressed) {

  if (!wirelessReady) {
    return;
  }

  CWPacket packet = {};

  packet.magic = MAGIC;
  packet.stationID = myStationID;
  packet.sequence = ++txSequence;
  packet.keyDown = pressed ? 1 : 0;

  esp_err_t result = esp_now_send(
    BROADCAST_ADDR,
    (const uint8_t*)&packet,
    sizeof(packet)
  );

  if (result != ESP_OK) {
    Serial.printf(
      "ESP-NOW TRANSMIT ERROR: %d\n",
      (int)result
    );
  }
}

// ============================================
// BLUETOOTH INITIALIZATION
// ============================================

void initializeBluetooth() {

  Serial.println();
  Serial.println("Starting Bluetooth discovery...");
  Serial.printf(
    "Target headphones: %s\n",
    HEADPHONES
  );

  a2dp.set_data_callback_in_frames(generateAudio);
  a2dp.set_ssid_callback(deviceFound);
  a2dp.set_volume(70);

  a2dp.start();

  Serial.println("Bluetooth start requested");
  Serial.println("Waiting for headphones...");

  uint32_t startTime = millis();

  while (
    a2dp.get_connection_state() !=
      ESP_A2D_CONNECTION_STATE_CONNECTED &&
    millis() - startTime < BT_CONNECT_TIMEOUT_MS
  ) {

    delay(500);

    Serial.printf(
      "Bluetooth connection state: %d\n",
      (int)a2dp.get_connection_state()
    );
  }

  if (
    a2dp.get_connection_state() ==
    ESP_A2D_CONNECTION_STATE_CONNECTED
  ) {
    Serial.println();
    Serial.println("BLUETOOTH CONNECTED!");
    Serial.println(
      "Starting ESP-NOW while Bluetooth is active..."
    );
  } else {
    Serial.println();
    Serial.println("Bluetooth connection timed out.");
    Serial.println(
      "Continuing to ESP-NOW for diagnostics..."
    );
  }
}

// ============================================
// ESP-NOW INITIALIZATION
// ============================================

bool initializeWireless() {

  Serial.println();
  Serial.println("Starting Wi-Fi...");

  if (!WiFi.mode(WIFI_STA)) {
    Serial.println("ERROR: Wi-Fi mode failed");
    return false;
  }

  WiFi.disconnect();

  esp_err_t channelResult =
    esp_wifi_set_channel(
      WIFI_CHANNEL,
      WIFI_SECOND_CHAN_NONE
    );

  if (channelResult != ESP_OK) {
    Serial.printf(
      "ERROR: Channel setup failed: %d\n",
      (int)channelResult
    );
    return false;
  }

  if (esp_now_init() != ESP_OK) {
    Serial.println("ERROR: ESP-NOW init failed");
    return false;
  }

  esp_now_register_recv_cb(onReceive);

  esp_now_peer_info_t peer = {};

  memcpy(
    peer.peer_addr,
    BROADCAST_ADDR,
    sizeof(BROADCAST_ADDR)
  );

  peer.channel = WIFI_CHANNEL;
  peer.ifidx = WIFI_IF_STA;
  peer.encrypt = false;

  if (esp_now_add_peer(&peer) != ESP_OK) {
    Serial.println("ERROR: ESP-NOW peer setup");
    return false;
  }

  Serial.println("ESP-NOW READY");
  return true;
}

// ============================================
// SETUP
// ============================================

void setup() {

  Serial.begin(115200);
  delay(800);

  pinMode(KEY_PIN, INPUT_PULLUP);

  myStationID = (uint32_t)ESP.getEfuseMac();

  Serial.println();
  Serial.println("==============================");
  Serial.println(" CW LINK v0.4.0-alpha");
  Serial.println(" Bluetooth-First Test");
  Serial.println("==============================");

  Serial.printf(
    "Station ID: %08lX\n",
    (unsigned long)myStationID
  );

  // Step 1: Establish Bluetooth first.
  initializeBluetooth();

  // Step 2: Start Wi-Fi / ESP-NOW afterward.
  wirelessReady = initializeWireless();

  Serial.println();

  if (wirelessReady) {
    Serial.println("CW LINK RUNNING");
  } else {
    Serial.println(
      "CW LINK: Wireless initialization failed"
    );
  }
}

// ============================================
// MAIN LOOP
// ============================================

void loop() {

  static bool lastReading = HIGH;
  static bool stableReading = HIGH;

  static uint32_t changedAt = 0;
  static uint32_t lastSentAt = 0;
  static uint32_t lastStatusAt = 0;

  static bool lastRemoteDisplayed = false;
  static bool discoveryDisplayed = false;

  uint32_t now = millis();

  // ----------------------------------------
  // Local key debounce
  // ----------------------------------------

  bool reading = digitalRead(KEY_PIN);

  if (reading != lastReading) {
    lastReading = reading;
    changedAt = now;
  }

  if (
    (now - changedAt >= 5) &&
    (reading != stableReading)
  ) {

    stableReading = reading;
    localKeyDown = (stableReading == LOW);

    Serial.println(
      localKeyDown
        ? "LOCAL: KEY DOWN"
        : "LOCAL: KEY UP"
    );

    sendKeyState(localKeyDown);
    lastSentAt = now;
  }

  // ----------------------------------------
  // Periodic wireless key-state updates
  // ----------------------------------------

  uint32_t interval = localKeyDown
    ? HELD_REPEAT_MS
    : IDLE_REPEAT_MS;

  if (now - lastSentAt >= interval) {
    sendKeyState(localKeyDown);
    lastSentAt = now;
  }

  // ----------------------------------------
  // Remote discovery
  // ----------------------------------------

  if (remoteSeen && !discoveryDisplayed) {

    discoveryDisplayed = true;
    Serial.println("REMOTE STATION DETECTED!");
  }

  // ----------------------------------------
  // Remote signal timeout protection
  // ----------------------------------------

  if (
    remoteKeyDown &&
    (now - lastRemoteMs > REMOTE_TIMEOUT_MS)
  ) {

    remoteKeyDown = false;

    Serial.println("REMOTE: SIGNAL TIMEOUT");
  }

  // ----------------------------------------
  // Remote key display
  // ----------------------------------------

  bool remote = remoteKeyDown;

  if (remote != lastRemoteDisplayed) {

    lastRemoteDisplayed = remote;

    Serial.println(
      remote
        ? "REMOTE: KEY DOWN"
        : "REMOTE: KEY UP"
    );
  }

  // ----------------------------------------
  // Status diagnostics
  // ----------------------------------------

  if (now - lastStatusAt >= 5000) {

    lastStatusAt = now;

    Serial.printf(
      "BLUETOOTH STATE: %d\n",
      (int)a2dp.get_connection_state()
    );

    Serial.printf(
      "STATUS: Received %lu packets, local=%d, remote=%d\n",
      (unsigned long)receiveCount,
      localKeyDown ? 1 : 0,
      remoteKeyDown ? 1 : 0
    );
  }

  delay(1);
}
