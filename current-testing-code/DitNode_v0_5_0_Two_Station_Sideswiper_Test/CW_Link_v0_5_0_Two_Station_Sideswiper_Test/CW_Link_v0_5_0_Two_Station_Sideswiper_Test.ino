
/*
  =========================================================
  DitNode v0.5.0-alpha
  Two-Station Sideswiper + ESP-NOW + Bluetooth A2DP
  =========================================================

  Hardware:
    Original ESP32-D0WD / ESP32 Dev Module
    Arduino-ESP32 core 3.3.12
    ESP32-A2DP library 1.8.12

  Inputs:
    GPIO25 = Sideswiper LEFT  -> GND when closed
    GPIO26 = Sideswiper RIGHT -> GND when closed
    GPIO27 = Optional button  -> GND when pressed
    Common moving lever      -> GND

  A traditional cootie/sideswiper manually creates both
  dots and dashes. LEFT and RIGHT produce identical keying.

  Audio:
    Local sidetone: 700 Hz
    Remote sidetone: 850 Hz

  Wireless:
    Bluetooth Classic A2DP -> assigned OneOdio A70
    ESP-NOW -> other ESP32, Wi-Fi channel 1

  Setup:
    1. Choose STATION_ID = 1 or 2.
    2. Run once with unconfigured headset addresses.
    3. Record each A70's Bluetooth MAC address.
    4. Enter both addresses below.
    5. Upload each station with its correct STATION_ID.

  Important:
    Concurrent A2DP and ESP-NOW is experimental.
    We initialize Bluetooth first, then ESP-NOW,
    matching our previously successful prototype.
*/

#include <Arduino.h>
#include <BluetoothA2DPSource.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <math.h>
#include <string.h>

// =========================================================
// 1. STATION CONFIGURATION
// =========================================================

// Change to 2 when programming the second ESP32.
constexpr uint32_t STATION_ID = 2;

// Replace these zeroes with actual headset addresses.
// Both arrays must be identical in both firmware copies.
//
// Example FORMAT ONLY:
// {0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF}

const uint8_t HEADSET_1[6] = {
  0xF1, 0x6F, 0x35,
  0xC9, 0x1D, 0x9B
};

const uint8_t HEADSET_2[6] = {
  0xC6, 0xD0, 0x17,
  0x0C, 0xB1, 0xB4
};

// =========================================================
// 2. KEY CONFIGURATION
// =========================================================

constexpr uint8_t PIN_LEFT   = 25;
constexpr uint8_t PIN_RIGHT  = 26;
constexpr uint8_t PIN_BUTTON = 27;

constexpr uint32_t DEBOUNCE_MS = 1;

// =========================================================
// 3. AUDIO CONFIGURATION
// =========================================================

constexpr float SAMPLE_RATE = 44100.0f;
constexpr float TWO_PI_F = 6.28318530718f;

constexpr float LOCAL_HZ  = 700.0f;
constexpr float REMOTE_HZ = 850.0f;

constexpr float ENVELOPE_MS = 1.0f;

constexpr int16_t AUDIO_AMPLITUDE = 8500;
constexpr uint8_t BT_VOLUME = 70;

// =========================================================
// 4. ESP-NOW CONFIGURATION
// =========================================================

constexpr uint8_t WIFI_CHANNEL = 1;

constexpr uint32_t PACKET_MAGIC = 0x43574C31;

constexpr uint32_t TX_HELD_MS = 20;
constexpr uint32_t TX_IDLE_MS = 15;

constexpr uint32_t REMOTE_TIMEOUT_MS = 150;

const uint8_t BROADCAST_MAC[6] = {
  0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF
};

// Compatible with our earlier DitNode packet layout.
struct __attribute__((packed)) CWPacket {
  uint32_t magic;
  uint32_t stationID;
  uint32_t sequence;
  uint8_t keyDown;
};

// =========================================================
// 5. GLOBALS
// =========================================================

BluetoothA2DPSource a2dp;

// Shared with the Bluetooth audio task.
volatile bool localTone = false;
volatile bool remoteTone = false;

bool localKeyDown = false;

bool leftPressed = false;
bool rightPressed = false;
bool buttonPressed = false;

bool bluetoothConnected = false;
bool espNowReady = false;

uint32_t txSequence = 0;
uint32_t lastTxMs = 0;
bool lastTxState = false;
bool firstTx = true;

// ESP-NOW receive callback runs in another task.
// Keep shared receive state under a critical section.

portMUX_TYPE rxMux = portMUX_INITIALIZER_UNLOCKED;

bool rxSeen = false;
bool rxKeyDown = false;
uint32_t rxSequence = 0;
uint32_t rxTimestamp = 0;

bool remoteOnline = false;
bool lastRemoteOutput = false;

// =========================================================
// 6. BLUETOOTH ADDRESS HELPERS
// =========================================================

const uint8_t* assignedHeadset() {
  return (STATION_ID == 1)
    ? HEADSET_1
    : HEADSET_2;
}

bool isMacConfigured(const uint8_t* mac) {

  // An all-zero address means discovery-only mode.
  for (int i = 0; i < 6; i++) {
    if (mac[i] != 0) {
      return true;
    }
  }

  return false;
}

void printMac(const uint8_t* mac) {
  Serial.printf(
    "%02X:%02X:%02X:%02X:%02X:%02X",
    mac[0], mac[1], mac[2],
    mac[3], mac[4], mac[5]
  );
}

// =========================================================
// 7. BLUETOOTH DISCOVERY
// =========================================================

bool deviceFound(
  const char* name,
  esp_bd_addr_t address,
  int rssi
) {

  const char* safeName =
    (name != nullptr) ? name : "(unnamed)";

  Serial.print("BT DEVICE: ");
  Serial.print(safeName);

  Serial.print(" | MAC: ");
  printMac(address);

  Serial.print(" | RSSI: ");
  Serial.println(rssi);

  const uint8_t* target = assignedHeadset();

  // Discovery-only until the headset is configured.
  if (!isMacConfigured(target)) {
    return false;
  }

  if (memcmp(address, target, 6) == 0) {
    Serial.println("MATCH: Assigned A70 headset");
    return true;
  }

  return false;
}

// =========================================================
// 8. BLUETOOTH AUDIO CALLBACK
// =========================================================

int32_t generateAudio(Frame* frames, int32_t count) {

  static float phaseLocal = 0.0f;
  static float phaseRemote = 0.0f;

  static float envLocal = 0.0f;
  static float envRemote = 0.0f;

  const float localStep =
    TWO_PI_F * LOCAL_HZ / SAMPLE_RATE;

  const float remoteStep =
    TWO_PI_F * REMOTE_HZ / SAMPLE_RATE;

  const float fadeStep =
    1.0f / (SAMPLE_RATE * ENVELOPE_MS / 1000.0f);

  for (int32_t i = 0; i < count; i++) {

    bool localActive = localTone;
    bool remoteActive = remoteTone;

    // Local envelope
    if (localActive) {
      envLocal += fadeStep;
      if (envLocal > 1.0f) envLocal = 1.0f;
    } else {
      envLocal -= fadeStep;
      if (envLocal < 0.0f) envLocal = 0.0f;
    }

    // Remote envelope
    if (remoteActive) {
      envRemote += fadeStep;
      if (envRemote > 1.0f) envRemote = 1.0f;
    } else {
      envRemote -= fadeStep;
      if (envRemote < 0.0f) envRemote = 0.0f;
    }

    float localSample =
      sinf(phaseLocal) *
      AUDIO_AMPLITUDE *
      envLocal;

    float remoteSample =
      sinf(phaseRemote) *
      AUDIO_AMPLITUDE *
      envRemote;

    // Both CW signals are mixed together.
    // Peak sum stays within signed 16-bit range.
    int16_t sample = (int16_t)(
      localSample + remoteSample
    );

    frames[i].channel1 = sample;
    frames[i].channel2 = sample;

    phaseLocal += localStep;
    phaseRemote += remoteStep;

    if (phaseLocal >= TWO_PI_F) {
      phaseLocal -= TWO_PI_F;
    }

    if (phaseRemote >= TWO_PI_F) {
      phaseRemote -= TWO_PI_F;
    }
  }

  // Always stream frames, even during silence.
  return count;
}

// =========================================================
// 9. ESP-NOW RECEIVE CALLBACK
// =========================================================

void onDataReceived(
  const esp_now_recv_info_t* info,
  const uint8_t* data,
  int len
) {

  if (data == nullptr || len != sizeof(CWPacket)) {
    return;
  }

  CWPacket packet;
  memcpy(&packet, data, sizeof(packet));

  if (packet.magic != PACKET_MAGIC) {
    return;
  }

  // Ignore our own station ID.
  uint32_t expectedStation =
    (STATION_ID == 1) ? 2 : 1;

  if (packet.stationID != expectedStation) {
    return;
  }

  uint32_t now = millis();

  portENTER_CRITICAL(&rxMux);

  // Accept first packet, newer sequences,
  // or a fresh sequence after a link timeout
  // (for example, when the peer reboots).
  bool expired =
    !rxSeen ||
    ((uint32_t)(now - rxTimestamp)
      > REMOTE_TIMEOUT_MS);

  bool newer =
    !rxSeen ||
    ((int32_t)(
      packet.sequence - rxSequence
    ) > 0);

  if (expired || newer) {
    rxSeen = true;
    rxKeyDown = packet.keyDown != 0;
    rxSequence = packet.sequence;
    rxTimestamp = now;
  }

  portEXIT_CRITICAL(&rxMux);
}

// =========================================================
// 10. INITIALIZE ESP-NOW
// =========================================================

void initializeEspNow() {

  if (espNowReady) return;

  Serial.println();
  Serial.println("Initializing ESP-NOW...");

  // Bluetooth should already be connected.
  // Wi-Fi is enabled only after that point.
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();

  esp_err_t err = esp_wifi_set_channel(
    WIFI_CHANNEL,
    WIFI_SECOND_CHAN_NONE
  );

  if (err != ESP_OK) {
    Serial.printf(
      "ERROR: Wi-Fi channel (%d)\n",
      (int)err
    );
    return;
  }

  err = esp_now_init();

  if (err != ESP_OK) {
    Serial.printf(
      "ERROR: ESP-NOW init (%d)\n",
      (int)err
    );
    return;
  }

  err = esp_now_register_recv_cb(onDataReceived);

  if (err != ESP_OK) {
    Serial.printf(
      "ERROR: ESP-NOW callback (%d)\n",
      (int)err
    );
    esp_now_deinit();
    return;
  }

  esp_now_peer_info_t peer = {};

  memcpy(
    peer.peer_addr,
    BROADCAST_MAC,
    sizeof(BROADCAST_MAC)
  );

  peer.channel = WIFI_CHANNEL;
  peer.ifidx = WIFI_IF_STA;
  peer.encrypt = false;

  err = esp_now_add_peer(&peer);

  if (err != ESP_OK) {
    Serial.printf(
      "ERROR: ESP-NOW peer (%d)\n",
      (int)err
    );
    esp_now_deinit();
    return;
  }

  espNowReady = true;
  firstTx = true;

  Serial.println("ESP-NOW READY");

  Serial.print("Station: ");
  Serial.println(STATION_ID);

  Serial.print("Wi-Fi MAC: ");
  Serial.println(WiFi.macAddress());
}

// =========================================================
// 11. TRANSMIT KEY STATE
// =========================================================

void sendKeyState(bool force = false) {

  if (!espNowReady) return;

  uint32_t now = millis();

  bool changed = (localKeyDown != lastTxState);

  uint32_t interval =
    localKeyDown ? TX_HELD_MS : TX_IDLE_MS;

  if (!force &&
      !firstTx &&
      !changed &&
      (now - lastTxMs < interval)) {
    return;
  }

  CWPacket packet = {};

  packet.magic = PACKET_MAGIC;
  packet.stationID = STATION_ID;
  packet.sequence = ++txSequence;
  packet.keyDown = localKeyDown ? 1 : 0;

  esp_err_t result = esp_now_send(
    BROADCAST_MAC,
    (const uint8_t*)&packet,
    sizeof(packet)
  );

  if (result == ESP_OK) {
    lastTxState = localKeyDown;
    lastTxMs = now;
    firstTx = false;
  } else {
    Serial.printf(
      "ESP-NOW TX ERROR: %d\n",
      (int)result
    );
  }
}

// =========================================================
// 12. READ SIDESWIPER AND BUTTON
// =========================================================

void updateKeys() {

  static bool lastRaw = false;
  static bool stableState = false;
  static uint32_t lastChangeMs = 0;

  leftPressed =
    digitalRead(PIN_LEFT) == LOW;

  rightPressed =
    digitalRead(PIN_RIGHT) == LOW;

  buttonPressed =
    digitalRead(PIN_BUTTON) == LOW;

  // Traditional sideswiper:
  // Either side closes the same logical CW key.
  bool rawActive =
    leftPressed ||
    rightPressed ||
    buttonPressed;

  uint32_t now = millis();

  if (rawActive != lastRaw) {
    lastRaw = rawActive;
    lastChangeMs = now;
  }

  if ((uint32_t)(now - lastChangeMs)
      >= DEBOUNCE_MS &&
      stableState != rawActive) {

    stableState = rawActive;

    localKeyDown = stableState;
    localTone = stableState;

    if (stableState) {

      Serial.print("LOCAL KEY DOWN: ");

      if (leftPressed) {
        Serial.print("LEFT ");
      }

      if (rightPressed) {
        Serial.print("RIGHT ");
      }

      if (buttonPressed) {
        Serial.print("BUTTON ");
      }

      Serial.println();

    } else {
      Serial.println("LOCAL KEY UP");
    }

    // Send transitions immediately.
    sendKeyState(true);
  }
}

// =========================================================
// 13. PROCESS REMOTE KEY
// =========================================================

void processRemoteKey() {

  bool seen;
  bool down;
  uint32_t receivedAt;

  portENTER_CRITICAL(&rxMux);

  seen = rxSeen;
  down = rxKeyDown;
  receivedAt = rxTimestamp;

  portEXIT_CRITICAL(&rxMux);

  uint32_t now = millis();

  bool online =
    seen &&
    ((uint32_t)(now - receivedAt)
      <= REMOTE_TIMEOUT_MS);

  if (online != remoteOnline) {
    remoteOnline = online;

    Serial.println(
      online
      ? "REMOTE STATION DETECTED!"
      : "REMOTE STATION TIMEOUT"
    );
  }

  bool playRemote = online && down;

  remoteTone = playRemote;

  if (playRemote != lastRemoteOutput) {

    lastRemoteOutput = playRemote;

    Serial.println(
      playRemote
      ? "REMOTE KEY DOWN"
      : "REMOTE KEY UP"
    );
  }
}

// =========================================================
// 14. SETUP
// =========================================================

void setup() {

  Serial.begin(115200);
  delay(1000);

  pinMode(PIN_LEFT, INPUT_PULLUP);
  pinMode(PIN_RIGHT, INPUT_PULLUP);
  pinMode(PIN_BUTTON, INPUT_PULLUP);

  localTone = false;
  remoteTone = false;

  Serial.println();
  Serial.println("================================");
  Serial.println(" DitNode v0.5.0-alpha");
  Serial.println(" TWO-STATION SIDESWIPER");
  Serial.println("================================");

  Serial.print("Station ID: ");
  Serial.println(STATION_ID);

  if (STATION_ID != 1 && STATION_ID != 2) {
    Serial.println("ERROR: STATION_ID must be 1 or 2");
    while (true) delay(1000);
  }

  Serial.println("GPIO25: LEFT");
  Serial.println("GPIO26: RIGHT");
  Serial.println("GPIO27: OPTIONAL BUTTON");
  Serial.println("Common: GND");

  const uint8_t* target = assignedHeadset();

  if (!isMacConfigured(target)) {
    Serial.println();
    Serial.println("*** HEADSET DISCOVERY MODE ***");
    Serial.println("No Bluetooth MAC configured.");
    Serial.println("Power on one A70 in pairing mode.");
    Serial.println("Record the discovered MAC address.");
    Serial.println("No headset will connect yet.");
  } else {
    Serial.print("Assigned headset MAC: ");
    printMac(target);
    Serial.println();
  }

  // Configure Bluetooth audio.
  a2dp.set_data_callback_in_frames(generateAudio);
  a2dp.set_ssid_callback(deviceFound);
  a2dp.set_volume(BT_VOLUME);

  // Avoid connecting to a previously remembered
  // headset that belongs to the other station.
  a2dp.set_auto_reconnect(false);

  Serial.println();
  Serial.println("Starting Bluetooth A2DP...");
  a2dp.start();

  // ESP-NOW is deliberately NOT started here.
  // It starts after the A2DP connection succeeds.
}

// =========================================================
// 15. MAIN LOOP
// =========================================================

void loop() {

  updateKeys();

  bool connected =
    (int)a2dp.get_connection_state() == 2;

  if (connected && !bluetoothConnected) {
    bluetoothConnected = true;
    Serial.println("BLUETOOTH CONNECTED");
  }

  if (!connected && bluetoothConnected) {
    bluetoothConnected = false;
    Serial.println("BLUETOOTH DISCONNECTED");

    // Do not tear down Wi-Fi here.
    // Continue looking for Bluetooth reconnection.
  }


  // TEMPORARY TEST:
  // Disable ESP-NOW while checking local sidetone latency.
  //
  // if (bluetoothConnected && !espNowReady) {
  //   initializeEspNow();
  // }

  if (espNowReady) {
    sendKeyState();
    processRemoteKey();
  }


  // Periodic status.
  static uint32_t lastStatusMs = 0;

  if (millis() - lastStatusMs >= 5000) {

    lastStatusMs = millis();

    Serial.println();
    Serial.print("STATION ");
    Serial.print(STATION_ID);

    Serial.print(" | BT: ");
    Serial.print((int)a2dp.get_connection_state());

    Serial.print(" | AUDIO: ");
    Serial.print((int)a2dp.get_audio_state());

    Serial.print(" | ESP-NOW: ");
    Serial.print(espNowReady ? "READY" : "WAITING");

    Serial.print(" | REMOTE: ");
    Serial.println(
      remoteOnline ? "ONLINE" : "OFFLINE"
    );
  }

  delay(1);
}
