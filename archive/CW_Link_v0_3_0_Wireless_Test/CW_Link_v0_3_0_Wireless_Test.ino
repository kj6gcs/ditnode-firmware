
/*
 * CW Link - ESP-NOW Wireless Test
 * Version: 0.3.0-alpha (development)
 *
 * Copyright (c) 2026. All rights reserved.
 *
 * Same sketch runs on both ESP32 boards.
 *
 * Hardware:
 *   Original ESP32 (ESP32-D0WD family)
 *   Momentary key: GPIO 27 to GND
 *
 * ESP32 Arduino Core: 3.3.12
 *
 * Test scope:
 *   Two-way keypress transmission
 *   Local / remote serial diagnostics
 *   Wireless timeout protection
 *
 * Bluetooth audio intentionally disabled.
 */

#include <Arduino.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include <esp_now.h>
#include <string.h>

const int KEY_PIN = 27;
const uint8_t CHANNEL = 1;

const uint32_t MAGIC = 0x43574C31; // "CWL1"
const uint32_t HELD_REPEAT_MS = 40;
const uint32_t IDLE_REPEAT_MS = 250;
const uint32_t REMOTE_TIMEOUT_MS = 500;

const uint8_t BROADCAST_ADDR[6] = {
  0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF
};

struct __attribute__((packed)) CWPacket {
  uint32_t magic;
  uint32_t stationID;
  uint32_t sequence;
  uint8_t keyDown;
};

uint32_t myStationID;
uint32_t txSequence = 0;

bool localKeyDown = false;

// Shared with the Wi-Fi receive callback.
// Keep this callback very short.
volatile bool remoteKeyDown = false;
volatile bool remoteSeen = false;
volatile uint32_t lastRemoteMs = 0;
volatile uint32_t remotePackets = 0;

void onReceive(
    const esp_now_recv_info_t *info,
    const uint8_t *data,
    int length) {

  if (length != sizeof(CWPacket)) return;

  CWPacket packet;
  memcpy(&packet, data, sizeof(packet));

  if (packet.magic != MAGIC) return;
  if (packet.stationID == myStationID) return;

  remoteKeyDown = (packet.keyDown != 0);
  lastRemoteMs = millis();
  remoteSeen = true;
  remotePackets++;
}

void sendKey(bool pressed) {
  CWPacket packet = {};

  packet.magic = MAGIC;
  packet.stationID = myStationID;
  packet.sequence = ++txSequence;
  packet.keyDown = pressed ? 1 : 0;

  esp_err_t result = esp_now_send(
    BROADCAST_ADDR,
    (const uint8_t *)&packet,
    sizeof(packet)
  );

  if (result != ESP_OK) {
    Serial.printf(
      "Transmit error: %d\n",
      (int)result
    );
  }
}

void setup() {
  Serial.begin(115200);
  delay(800);

  pinMode(KEY_PIN, INPUT_PULLUP);

  myStationID = (uint32_t)ESP.getEfuseMac();

  Serial.println();
  Serial.println("==========================");
  Serial.println(" CW LINK v0.3.0-alpha");
  Serial.println(" ESP-NOW Wireless Test");
  Serial.println("==========================");

  Serial.printf(
    "Station ID: %08lX\n",
    (unsigned long)myStationID
  );

  WiFi.mode(WIFI_STA);
  WiFi.disconnect();

  esp_err_t channelStatus =
      esp_wifi_set_channel(
        CHANNEL,
        WIFI_SECOND_CHAN_NONE
      );

  if (channelStatus != ESP_OK) {
    Serial.println("Channel setup FAILED");
    return;
  }

  if (esp_now_init() != ESP_OK) {
    Serial.println("ESP-NOW FAILED");
    return;
  }

  esp_now_register_recv_cb(onReceive);

  esp_now_peer_info_t peer = {};
  memcpy(
    peer.peer_addr,
    BROADCAST_ADDR,
    sizeof(BROADCAST_ADDR)
  );

  peer.channel = CHANNEL;
  peer.ifidx = WIFI_IF_STA;
  peer.encrypt = false;

  if (esp_now_add_peer(&peer) != ESP_OK) {
    Serial.println("Peer setup FAILED");
    return;
  }

  Serial.println("ESP-NOW READY");
  Serial.println("Waiting for second station...");
}

void loop() {
  static bool lastReading = HIGH;
  static bool stableReading = HIGH;
  static uint32_t changedAt = 0;
  static uint32_t lastSentAt = 0;

  static bool lastRemoteDisplayed = false;
  static bool discoveryDisplayed = false;

  uint32_t now = millis();

  // ------------------------------
  // Read and debounce physical key
  // ------------------------------

  bool reading = digitalRead(KEY_PIN);

  if (reading != lastReading) {
    lastReading = reading;
    changedAt = now;
  }

  if (now - changedAt >= 5 &&
      reading != stableReading) {

    stableReading = reading;
    localKeyDown = (stableReading == LOW);

    Serial.println(
      localKeyDown ?
      "LOCAL: KEY DOWN" :
      "LOCAL: KEY UP"
    );

    sendKey(localKeyDown);
    lastSentAt = now;
  }

  // ------------------------------
  // Repeat status periodically
  // ------------------------------

  uint32_t interval = localKeyDown ?
      HELD_REPEAT_MS : IDLE_REPEAT_MS;

  if (now - lastSentAt >= interval) {
    sendKey(localKeyDown);
    lastSentAt = now;
  }

  // ------------------------------
  // Check receiving station
  // ------------------------------

  if (remoteSeen && !discoveryDisplayed) {
    discoveryDisplayed = true;
    Serial.println("REMOTE STATION DETECTED!");
  }

  if (remoteKeyDown &&
      now - lastRemoteMs > REMOTE_TIMEOUT_MS) {
    remoteKeyDown = false;
    Serial.println("REMOTE: SIGNAL TIMEOUT");
  }

  bool remoteState = remoteKeyDown;

  if (remoteState != lastRemoteDisplayed) {
    lastRemoteDisplayed = remoteState;

    Serial.println(
      remoteState ?
      "REMOTE: KEY DOWN" :
      "REMOTE: KEY UP"
    );
  }

  delay(1);
}
