/*
 * DitNode Ethernet P2P Test
 * Development milestone: v0.5.0-alpha
 * Copyright: Robby Wideman (KJ6GCS)
 *
 * Hardware:
 * ESP32-WROOM-32
 * HW-243 W5500 Ethernet module
 */

#include <Arduino.h>
#include <ETH.h>
#include <SPI.h>
#include <Network.h>
#include <NetworkUdp.h>

// =====================================
// NODE CONFIGURATION
// Change to 2 for the second DitNode
// =====================================

#define NODE_ID 1

// =====================================
// HARDWARE CONFIGURATION
// =====================================

#define ETH_PHY_TYPE ETH_PHY_W5500
#define ETH_PHY_ADDR 1

#define ETH_CS   5
#define ETH_IRQ  33
#define ETH_RST  32

#define SPI_SCK  18
#define SPI_MISO 19
#define SPI_MOSI 23

#define SPI_FREQ 10

// =====================================
// NETWORK CONFIGURATION
// =====================================

const uint16_t UDP_PORT = 7373;

#if NODE_ID == 1
  IPAddress peerIP(192, 168, 0, 89);
  const char* hostname = "ditnode-1";
#elif NODE_ID == 2
  IPAddress peerIP(192, 168, 0, 170);
  const char* hostname = "ditnode-2";
#else
  #error "NODE_ID must be 1 or 2"
#endif

NetworkUDP udp;

bool udpReady = false;
String serialBuffer;

// =====================================
// ETHERNET EVENTS
// =====================================

void onEvent(arduino_event_id_t event) {

  switch (event) {

    case ARDUINO_EVENT_ETH_START:
      ETH.setHostname(hostname);
      Serial.println("[ETH] Started");
      break;

    case ARDUINO_EVENT_ETH_CONNECTED:
      Serial.println("[ETH] Cable connected");
      break;

    case ARDUINO_EVENT_ETH_GOT_IP:
      Serial.println("[ETH] IP address acquired");
      break;

    case ARDUINO_EVENT_ETH_LOST_IP:
      Serial.println("[ETH] IP address lost");
      break;

    case ARDUINO_EVENT_ETH_DISCONNECTED:
      Serial.println("[ETH] Cable disconnected");
      break;

    case ARDUINO_EVENT_ETH_STOP:
      Serial.println("[ETH] Stopped");
      break;

    default:
      break;
  }
}

// =====================================
// SEND MESSAGE
// =====================================

void sendMessage(String message) {

  if (!udpReady) {
    Serial.println("[ERROR] Network unavailable");
    return;
  }

  String packet = "DitNode ";
  packet += NODE_ID;
  packet += ": ";
  packet += message;

  if (!udp.beginPacket(peerIP, UDP_PORT)) {
    Serial.println("[ERROR] Cannot create packet");
    return;
  }

  udp.print(packet);

  if (udp.endPacket()) {
    Serial.print("[TX] ");
    Serial.println(packet);
  } else {
    Serial.println("[ERROR] Transmission failed");
  }
}

// =====================================
// RECEIVE MESSAGE
// =====================================

void receiveMessage() {

  int packetSize = udp.parsePacket();

  if (packetSize <= 0) {
    return;
  }

  char buffer[256];

  int length = udp.read(
    buffer, sizeof(buffer) - 1
  );

  if (length < 0) {
    return;
  }

  buffer[length] = '\0';

  // Discard any excess packet data
  while (udp.available()) {
    udp.read();
  }

  Serial.print("[RX] From ");
  Serial.print(udp.remoteIP());
  Serial.print(" | ");
  Serial.println(buffer);
}

// =====================================
// SERIAL INPUT
// =====================================

void handleSerial() {

  while (Serial.available()) {

    char character = Serial.read();

    if (character == '\r' ||
        character == '\n') {

      if (serialBuffer.length() > 0) {
        sendMessage(serialBuffer);
        serialBuffer = "";
      }

    } else if (serialBuffer.length() < 220) {
      serialBuffer += character;
    }
  }
}

// =====================================
// SETUP
// =====================================

void setup() {

  Serial.begin(115200);
  delay(1500);

  Serial.println();
  Serial.println("==============================");
  Serial.println(" DitNode Ethernet P2P Test");
  Serial.println(" v0.5.0-alpha development");
  Serial.println(" KJ6GCS");
  Serial.print(" Node ID: ");
  Serial.println(NODE_ID);
  Serial.println("==============================");

  Network.onEvent(onEvent);

  SPI.begin(SPI_SCK, SPI_MISO, SPI_MOSI);

  if (!ETH.begin(
        ETH_PHY_TYPE,
        ETH_PHY_ADDR,
        ETH_CS,
        ETH_IRQ,
        ETH_RST,
        SPI,
        SPI_FREQ)) {

    Serial.println("[ERROR] Ethernet initialization failed");
    return;
  }

  Serial.println("[ETH] Initialization successful");
}

// =====================================
// MAIN LOOP
// =====================================

void loop() {

  bool networkReady =
    ETH.linkUp() &&
    ETH.localIP() != IPAddress(0, 0, 0, 0);

  if (networkReady && !udpReady) {

    if (udp.begin(UDP_PORT)) {

      udpReady = true;

      Serial.println();
      Serial.println("[UDP] Ready");

      Serial.print("Local IP: ");
      Serial.println(ETH.localIP());

      Serial.print("MAC: ");
      Serial.println(ETH.macAddress());

      Serial.print("Peer IP: ");
      Serial.println(peerIP);

      Serial.print("UDP Port: ");
      Serial.println(UDP_PORT);

      Serial.println("Type a message and press Enter.");
    }

  } else if (!networkReady && udpReady) {

    udp.stop();
    udpReady = false;

    Serial.println("[UDP] Network unavailable");
  }

  if (udpReady) {
    receiveMessage();
  }

  handleSerial();

  delay(1);
}