
/*
 * DitNode Integrated Hardware Test
 * Development milestone: v0.5.0-alpha
 * Hardware revision: 0.1
 * Diagnostic revision: 2
 *
 * Copyright: Robby Wideman (KJ6GCS)
 *
 * Hardware:
 * ESP32-WROOM-32
 * HW-243 W5500 Ethernet
 * Adafruit TLV320DAC3100
 * ELEGOO SSD1306 128x64 OLED
 * TRS CW key input
 */

#include <Arduino.h>
#include <Wire.h>
#include <SPI.h>
#include <ETH.h>
#include <NetworkUdp.h>
#include <ESP_I2S.h>
#include <Adafruit_TLV320DAC3100.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <atomic>
#include <math.h>

// =====================================
// HARDWARE PIN ASSIGNMENTS
// =====================================

// CW input
#define DIT_PIN 13
#define DAH_PIN 14

// Shared I2C
#define I2C_SDA 21
#define I2C_SCL 22

// Audio DAC
#define DAC_RST 4
#define I2S_BCLK 26
#define I2S_WS 25
#define I2S_DOUT 27

// W5500 Ethernet
#define ETH_CS 5
#define ETH_SCLK 18
#define ETH_MISO 19
#define ETH_MOSI 23
#define ETH_RST 32
#define ETH_IRQ 33

// OLED
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDRESS 0x3C

// =====================================
// AUDIO SETTINGS
// =====================================

const uint32_t SAMPLE_RATE = 44100;
const float TONE_FREQ = 600.0;
const float AMPLITUDE = 4000.0;
const float DAC_VOLUME = -6.0;

const int BLOCK_FRAMES = 64;

int16_t audioBuffer[BLOCK_FRAMES * 2];

float phase = 0.0;
float envelope = 0.0;

const float phaseStep =
  2.0 * PI * TONE_FREQ / SAMPLE_RATE;

// =====================================
// INPUT SETTINGS
// =====================================

const uint32_t DEBOUNCE_MS = 5;

struct KeyInput {
  uint8_t pin;
  bool rawState;
  bool stableState;
  uint32_t lastChange;
};

KeyInput ditInput = {
  DIT_PIN, false, false, 0
};

KeyInput dahInput = {
  DAH_PIN, false, false, 0
};

// =====================================
// NETWORK SETTINGS
// =====================================

const uint16_t UDP_PORT = 7373;
const uint32_t HEARTBEAT_MS = 250;
const uint32_t PEER_TIMEOUT_MS = 1500;

NetworkUDP udp;

uint64_t nodeID = 0;
uint32_t sequenceNumber = 0;

bool ethernetStarted = false;
bool udpReady = false;

IPAddress boundIP(0, 0, 0, 0);

uint32_t lastBroadcast = 0;

uint64_t peerID = 0;
uint32_t peerSequence = 0;
uint32_t lastPeerSeen = 0;

bool peerPresent = false;

// =====================================
// HARDWARE OBJECTS
// =====================================

Adafruit_TLV320DAC3100 codec;
I2SClass i2s;

Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  -1
);

// =====================================
// SHARED SYSTEM STATE
// =====================================

std::atomic<bool> ditPressed(false);
std::atomic<bool> dahPressed(false);

std::atomic<bool> localKeyDown(false);
std::atomic<bool> remoteKeyDown(false);

bool dacDetected = false;
bool dacReady = false;
bool oledReady = false;

bool lastTransmittedState = false;
bool lastLoggedDit = false;
bool lastLoggedDah = false;

uint32_t lastDisplayUpdate = 0;

// =====================================
// DIAGNOSTIC HELPER
// =====================================

bool checkResult(
  bool result,
  const char* operation
) {

  Serial.printf(
    "[%s] %s\n",
    result ? "OK" : "FAIL",
    operation
  );

  return result;
}

// =====================================
// I2C DEVICE DETECTION
// =====================================

bool detectDevice(uint8_t address) {

  Wire.beginTransmission(address);

  return Wire.endTransmission() == 0;
}

void scanI2C() {

  Serial.println("[I2C] Scanning bus");

  for (uint8_t address = 1;
       address < 127;
       address++) {

    if (detectDevice(address)) {

      Serial.printf(
        "[I2C] Device found: 0x%02X\n",
        address
      );
    }
  }
}

// =====================================
// DAC HARDWARE RESET
// =====================================

void resetDAC() {

  Serial.println("[DAC] Hardware reset");

  pinMode(DAC_RST, OUTPUT);

  digitalWrite(DAC_RST, LOW);
  delay(100);

  digitalWrite(DAC_RST, HIGH);
  delay(100);
}

// =====================================
// DAC INITIALIZATION
// =====================================

bool initializeDAC() {

  Serial.println("[DAC] Starting configuration");

  dacDetected = detectDevice(0x18);

  if (!checkResult(
        dacDetected,
        "DAC I2C address 0x18")) {

    return false;
  }

  if (!checkResult(
        codec.begin(),
        "codec.begin")) {

    return false;
  }

  Serial.println("[DAC] Software reset");

  codec.reset();
  delay(100);

  if (!checkResult(
        detectDevice(0x18),
        "DAC responds after reset")) {

    return false;
  }

  // Initialize I2S audio interface
  i2s.setPins(
    I2S_BCLK,
    I2S_WS,
    I2S_DOUT
  );

  if (!checkResult(
        i2s.begin(
          I2S_MODE_STD,
          SAMPLE_RATE,
          I2S_DATA_BIT_WIDTH_16BIT,
          I2S_SLOT_MODE_STEREO
        ),
        "I2S initialization")) {

    return false;
  }

  // Allow audio clocks to stabilize
  delay(100);

  // ===================================
  // CODEC INTERFACE
  // ===================================

  if (!checkResult(
        codec.setCodecInterface(
          TLV320DAC3100_FORMAT_I2S,
          TLV320DAC3100_DATA_LEN_16
        ),
        "setCodecInterface")) {

    return false;
  }

  // ===================================
  // CLOCK INPUT CONFIGURATION
  // ===================================

  if (!checkResult(
        codec.setCodecClockInput(
          TLV320DAC3100_CODEC_CLKIN_PLL
        ),
        "setCodecClockInput")) {

    return false;
  }

  if (!checkResult(
        codec.setPLLClockInput(
          TLV320DAC3100_PLL_CLKIN_BCLK
        ),
        "setPLLClockInput")) {

    return false;
  }

  // ===================================
  // PLL CONFIGURATION
  // ===================================

  Serial.println("[DAC] Configuring PLL");

  if (!checkResult(
        codec.setPLLValues(1, 2, 32, 0),
        "setPLLValues")) {

    return false;
  }

  if (!checkResult(
        codec.setNDAC(true, 16),
        "setNDAC")) {

    return false;
  }

  if (!checkResult(
        codec.setMDAC(true, 8),
        "setMDAC")) {

    return false;
  }

  if (!checkResult(
        codec.setDOSR(128),
        "setDOSR")) {

    return false;
  }

  if (!checkResult(
        codec.powerPLL(true),
        "powerPLL")) {

    return false;
  }

  delay(100);

  // ===================================
  // DAC SIGNAL ROUTING
  // ===================================

  if (!checkResult(
        codec.setDACDataPath(
          true,
          true,
          TLV320_DAC_PATH_NORMAL,
          TLV320_DAC_PATH_NORMAL,
          TLV320_VOLUME_STEP_1SAMPLE
        ),
        "setDACDataPath")) {

    return false;
  }

  if (!checkResult(
        codec.configureAnalogInputs(
          TLV320_DAC_ROUTE_MIXER,
          TLV320_DAC_ROUTE_MIXER,
          false,
          false,
          false,
          false
        ),
        "configureAnalogInputs")) {

    return false;
  }

  // ===================================
  // CHANNEL VOLUME
  // ===================================

  if (!checkResult(
        codec.setChannelVolume(
          false,
          DAC_VOLUME
        ),
        "Left channel volume")) {

    return false;
  }

  if (!checkResult(
        codec.setChannelVolume(
          true,
          DAC_VOLUME
        ),
        "Right channel volume")) {

    return false;
  }

  // ===================================
  // HEADPHONE OUTPUT
  // ===================================

  if (!checkResult(
        codec.enableSpeaker(false),
        "Speaker disabled")) {

    return false;
  }

  if (!checkResult(
        codec.configureHeadphoneDriver(
          true,
          true,
          TLV320_HP_COMMON_1_35V,
          false
        ),
        "Headphone driver")) {

    return false;
  }

  if (!checkResult(
        codec.setHPLVolume(true, 0),
        "Left headphone volume")) {

    return false;
  }

  if (!checkResult(
        codec.setHPRVolume(true, 0),
        "Right headphone volume")) {

    return false;
  }

  if (!checkResult(
        codec.configureHPL_PGA(0, true),
        "Left headphone PGA")) {

    return false;
  }

  if (!checkResult(
        codec.configureHPR_PGA(0, true),
        "Right headphone PGA")) {

    return false;
  }

  // Unmute DAC
  if (!checkResult(
        codec.setDACVolumeControl(
          false,
          false,
          TLV320_VOL_INDEPENDENT
        ),
        "DAC volume control")) {

    return false;
  }

  Serial.println("[DAC] Configuration complete");
  Serial.println("[AUDIO] 600 Hz sidetone ready");

  return true;
}

// =====================================
// KEY INPUT DEBOUNCE
// =====================================

bool readDebouncedKey(KeyInput &key) {

  bool current =
    digitalRead(key.pin) == LOW;

  uint32_t now = millis();

  if (current != key.rawState) {

    key.rawState = current;
    key.lastChange = now;
  }

  if (now - key.lastChange >= DEBOUNCE_MS) {

    key.stableState = key.rawState;
  }

  return key.stableState;
}

// =====================================
// DEDICATED KEY INPUT TASK
// =====================================

void keyInputTask(void *parameter) {

  while (true) {

    bool dit = readDebouncedKey(ditInput);
    bool dah = readDebouncedKey(dahInput);

    ditPressed.store(dit);
    dahPressed.store(dah);

    localKeyDown.store(dit || dah);

    vTaskDelay(1);
  }
}

// =====================================
// DEDICATED AUDIO TASK
// =====================================

void audioTask(void *parameter) {

  while (true) {

    bool keyDown =
      localKeyDown.load() ||
      remoteKeyDown.load();

    float target = keyDown ? 1.0 : 0.0;

    for (int i = 0; i < BLOCK_FRAMES; i++) {

      // Smooth attack and release
      envelope +=
        (target - envelope) * 0.01;

      int16_t sample = (int16_t)(
        sinf(phase) *
        AMPLITUDE *
        envelope
      );

      // Identical left and right channels
      audioBuffer[i * 2] = sample;
      audioBuffer[i * 2 + 1] = sample;

      phase += phaseStep;

      if (phase >= 2.0 * PI) {

        phase -= 2.0 * PI;
      }
    }

    size_t written = i2s.write(
      (uint8_t*)audioBuffer,
      sizeof(audioBuffer)
    );

    if (written != sizeof(audioBuffer)) {

      vTaskDelay(1);
    }
  }
}

// =====================================
// ETHERNET INITIALIZATION
// =====================================

void initializeEthernet() {

  Serial.println("[ETH] Initializing W5500");

  SPI.begin(
    ETH_SCLK,
    ETH_MISO,
    ETH_MOSI,
    ETH_CS
  );

  ethernetStarted = ETH.begin(
    ETH_PHY_W5500,
    1,
    ETH_CS,
    ETH_IRQ,
    ETH_RST,
    SPI,
    10
  );

  if (!ethernetStarted) {

    Serial.println(
      "[ERROR] Ethernet initialization"
    );

  } else {

    Serial.println(
      "[ETH] Waiting for DHCP"
    );
  }
}

// =====================================
// NETWORK BROADCAST ADDRESS
// =====================================

IPAddress getBroadcastAddress() {

  IPAddress ip = ETH.localIP();
  IPAddress mask = ETH.subnetMask();

  IPAddress broadcast;

  for (int i = 0; i < 4; i++) {

    broadcast[i] =
      ip[i] | ((~mask[i]) & 0xFF);
  }

  return broadcast;
}

// =====================================
// TRANSMIT KEY STATE
// =====================================

void broadcastKeyState(bool state) {

  if (!udpReady) {
    return;
  }

  char packet[96];

  snprintf(
    packet,
    sizeof(packet),
    "DITNODE1,%012llX,%lu,%u",
    (unsigned long long)nodeID,
    (unsigned long)++sequenceNumber,
    state ? 1 : 0
  );

  if (udp.beginPacket(
        getBroadcastAddress(),
        UDP_PORT)) {

    udp.print(packet);
    udp.endPacket();
  }

  lastBroadcast = millis();
}

// =====================================
// RECEIVE NETWORK PACKETS
// =====================================

void receivePackets() {

  for (int count = 0; count < 8; count++) {

    int packetSize = udp.parsePacket();

    if (packetSize <= 0) {
      break;
    }

    char packet[128];

    int length = udp.read(
      packet,
      sizeof(packet) - 1
    );

    if (length <= 0) {
      continue;
    }

    packet[length] = '\0';

    unsigned long long sender = 0;
    unsigned long incomingSequence = 0;
    unsigned int state = 0;

    int fields = sscanf(
      packet,
      "DITNODE1,%llX,%lu,%u",
      &sender,
      &incomingSequence,
      &state
    );

    if (fields != 3 || state > 1) {
      continue;
    }

    // Ignore our own broadcasts
    if (sender == nodeID) {
      continue;
    }

    // Support one peer during testing
    if (peerPresent && sender != peerID) {
      continue;
    }

    uint32_t incoming =
      (uint32_t)incomingSequence;

    if (!peerPresent) {

      peerPresent = true;
      peerID = sender;
      peerSequence = incoming;

      Serial.printf(
        "[NET] Peer discovered: %012llX\n",
        sender
      );

    } else {

      if ((int32_t)(
            incoming - peerSequence) <= 0) {

        continue;
      }

      peerSequence = incoming;
    }

    lastPeerSeen = millis();

    bool newState = state == 1;

    if (remoteKeyDown.load() != newState) {

      Serial.println(
        newState ?
        "[RX] KEY_DOWN" :
        "[RX] KEY_UP"
      );
    }

    remoteKeyDown.store(newState);
  }
}

// =====================================
// NETWORK SERVICE
// =====================================

void serviceNetwork() {

  bool connected =
    ethernetStarted &&
    ETH.linkUp() &&
    ETH.localIP() != IPAddress(0, 0, 0, 0);

  if (!connected) {

    if (udpReady) {

      udp.stop();
      udpReady = false;

      Serial.println("[ETH] Disconnected");
    }

    peerPresent = false;
    remoteKeyDown.store(false);

    return;
  }

  IPAddress currentIP = ETH.localIP();

  if (udpReady && currentIP != boundIP) {

    udp.stop();
    udpReady = false;

    peerPresent = false;
    remoteKeyDown.store(false);
  }

  if (!udpReady) {

    udpReady = udp.begin(UDP_PORT);

    if (!udpReady) {
      return;
    }

    boundIP = currentIP;

    Serial.print("[ETH] IP: ");
    Serial.println(currentIP);

    Serial.println("[UDP] Listening on 7373");

    broadcastKeyState(localKeyDown.load());
  }

  receivePackets();

  uint32_t now = millis();

  // Prevent a stuck remote sidetone
  if (peerPresent &&
      now - lastPeerSeen > PEER_TIMEOUT_MS) {

    peerPresent = false;
    remoteKeyDown.store(false);

    Serial.println("[NET] Peer timed out");
  }

  bool local = localKeyDown.load();

  if (local != lastTransmittedState ||
      now - lastBroadcast >= HEARTBEAT_MS) {

    broadcastKeyState(local);

    lastTransmittedState = local;
  }
}

// =====================================
// LOCAL INPUT DIAGNOSTICS
// =====================================

void logKeyChanges() {

  bool dit = ditPressed.load();
  bool dah = dahPressed.load();

  if (dit != lastLoggedDit) {

    Serial.printf(
      "[KEY] DIT: %s\n",
      dit ? "DOWN" : "UP"
    );

    lastLoggedDit = dit;
  }

  if (dah != lastLoggedDah) {

    Serial.printf(
      "[KEY] DAH: %s\n",
      dah ? "DOWN" : "UP"
    );

    lastLoggedDah = dah;
  }
}

// =====================================
// OLED DISPLAY
// =====================================

void updateDisplay() {

  if (!oledReady) {
    return;
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  // Yellow header
  display.setTextSize(2);
  display.setCursor(0, 0);
  display.println("DitNode");

  // Blue information area
  display.setTextSize(1);

  display.setCursor(0, 19);
  display.println("v0.5.0-alpha");

  display.print("ETH: ");

  if (udpReady) {

    display.println("CONNECTED");

  } else {

    display.println("OFFLINE");
  }

  if (udpReady) {

    display.println(ETH.localIP());

  } else {

    display.println("Standalone mode");
  }

  display.print("DAC:");

  if (dacReady) {

    display.print("OK ");

  } else if (dacDetected) {

    display.print("ERR ");

  } else {

    display.print("MISS ");
  }

  display.print("PEERS:");
  display.println(peerPresent ? 1 : 0);

  display.setCursor(0, 54);

  display.print("D:");
  display.print(
    ditPressed.load() ? "1" : "0"
  );

  display.print(" H:");
  display.print(
    dahPressed.load() ? "1" : "0"
  );

  display.print(" TX:");
  display.print(
    localKeyDown.load() ? "1" : "0"
  );

  display.print(" RX:");
  display.print(
    remoteKeyDown.load() ? "1" : "0"
  );

  display.display();
}

// =====================================
// SETUP
// =====================================

void setup() {

  Serial.begin(115200);
  delay(1000);

  Serial.println();
  Serial.println("==============================");
  Serial.println(" DitNode Integrated Test");
  Serial.println(" v0.5.0-alpha");
  Serial.println(" Hardware Rev 0.1");
  Serial.println(" Diagnostic Revision 2");
  Serial.println(" KJ6GCS");
  Serial.println("==============================");

  nodeID = ESP.getEfuseMac();

  Serial.printf(
    "[SYSTEM] Node ID: %012llX\n",
    (unsigned long long)nodeID
  );

  // Initial key input configuration
  pinMode(DIT_PIN, INPUT_PULLUP);
  pinMode(DAH_PIN, INPUT_PULLUP);

  // Start shared I2C bus
  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(100000);

  // Reset DAC before scanning
  resetDAC();

  scanI2C();

  // Initialize audio
  dacReady = initializeDAC();

  if (!dacReady) {

    Serial.println(
      "[ERROR] Audio unavailable"
    );
  }

  // Initialize OLED
  oledReady = display.begin(
    SSD1306_SWITCHCAPVCC,
    OLED_ADDRESS,
    false,
    false
  );

  Serial.println(
    oledReady ?
    "[OLED] Ready" :
    "[ERROR] OLED initialization"
  );

  // Initialize Ethernet
  initializeEthernet();

  // Reassert key GPIO configuration
  pinMode(DIT_PIN, INPUT_PULLUP);
  pinMode(DAH_PIN, INPUT_PULLUP);

  delay(20);

  Serial.printf(
    "[KEY] GPIO 13 raw: %s\n",
    digitalRead(DIT_PIN) == HIGH ?
    "HIGH" : "LOW"
  );

  Serial.printf(
    "[KEY] GPIO 14 raw: %s\n",
    digitalRead(DAH_PIN) == HIGH ?
    "HIGH" : "LOW"
  );

  // Start dedicated key input task
  BaseType_t keyTaskResult =
    xTaskCreatePinnedToCore(
      keyInputTask,
      "DitNodeKeys",
      2048,
      nullptr,
      4,
      nullptr,
      1
    );

  if (keyTaskResult == pdPASS) {

    Serial.println("[KEY] Input task ready");

  } else {

    Serial.println(
      "[ERROR] Key task creation failed"
    );
  }

  // Start dedicated audio task
  if (dacReady) {

    BaseType_t audioTaskResult =
      xTaskCreatePinnedToCore(
        audioTask,
        "DitNodeAudio",
        4096,
        nullptr,
        3,
        nullptr,
        1
      );

    if (audioTaskResult != pdPASS) {

      dacReady = false;

      Serial.println(
        "[ERROR] Audio task creation failed"
      );

    } else {

      Serial.println("[AUDIO] Task ready");
    }
  }

  updateDisplay();

  Serial.println("[SYSTEM] Ready");
}

// =====================================
// MAIN LOOP
// =====================================

void loop() {

  serviceNetwork();

  logKeyChanges();

  // Refresh OLED at 10 FPS
  if (millis() - lastDisplayUpdate >= 100) {

    lastDisplayUpdate = millis();

    updateDisplay();
  }

  delay(1);
}
